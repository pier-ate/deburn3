"""What every byte of the original default.xbe is in our final link: made by us and in place, made by us but not in place, or still a copy.

  python tools/imagestatus.py --dir build/finallink_NAME [--full build/ltcgfull_NAME/ltcgfull.json] [--out docs/images/imagestatus.json]

tools/progressmap.py draws the "whole file" panel and cards from the JSON (tracked, so that the map can be made in a tree without a link).
Every byte of the file belongs to exactly one part and one state; the states add up to the file size.

  done    our own output, byte-identical, at its place in the final file (game code compiled from src/, start-up functions)
  libdone a library file of the real XDK, linked as it is, byte-identical at its place
  todo    we have it, but not in place: code that is equal except for addresses, code or library objects at another address (EA's SDK, the
          start-up functions), data values that src/ defines while the final link still uses the original's copy
  wrong   ours is different: functions that differ in the final link, data whose value differs
  copied  taken from the original's bytes, with no source of ours: RenderWare, library objects of another version, start-up functions we lack,
          data no object of ours covers
  other   the header with Microsoft's signature, padding between functions and sections

"done" for a function speaks of its code: the final link points its operands at the copy of the original's data (finallink.py --data-at-orig
--data-redirect), so it holds only together with the data, which is why no data byte is ever "done" here while that recipe is used."""
import argparse
import bisect
import csv
import datetime
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = repo_paths.ROOT
OUT = os.path.join(ROOT, "docs", "images", "imagestatus.json")
TEXT_END, INIT = 0x2CC200, (0x257580, 0x2CC200)
GAME_END, EA = 0x1CF05E, (0x210710, 0x2276EA)
THUNKS = (0x36B7C0, 0x36BA10)                   # the import table in front of .rdata, made by the linker
STATES = ("done", "libdone", "todo", "wrong", "copied", "other")
FROM_ORIGINAL = ("$$XTIMAGE", "$$XSIMAGE")      # title pictures, taken out of the original for imagebld


class Marks:
    """One state and one part per byte of a section."""

    def __init__(self, va, size):
        self.va, self.state, self.part = va, bytearray(size), [None] * 0
        self.spans = []                 # (start, end, part): later ones win

    def set(self, a, b, part, state, only_free=False):
        a, b = max(a - self.va, 0), min(b - self.va, len(self.state))
        if a >= b:
            return
        s = STATES.index(state) + 1
        if only_free:
            for i in range(a, b):
                if not self.state[i]:
                    self.state[i] = s
        else:
            self.state[a:b] = bytes([s]) * (b - a)
        if part:
            self.spans.append((a, b, part))

    def count(self, default_part, default_state, into):
        part = [default_part] * len(self.state)
        for a, b, p in self.spans:
            part[a:b] = [p] * (b - a)
        for p, s in zip(part, self.state):
            d = into.setdefault(p, {})
            k = STATES[s - 1] if s else default_state
            d[k] = d.get(k, 0) + 1


def same(o, m, a, b):
    """Equal bytes of the original and our image in [a, b), as a bytes of 0/1."""
    x, y = read(o, a, b - a), read(m, a, b - a)
    return bytes(p == q for p, q in zip(x, y)) + bytes(b - a - min(len(x), len(y)))


def read(x, va, n):
    try:
        return x.read_va(va, n)
    except ValueError:
        return b""


def compare(marks, o, m, a, b, part):
    """Library code: equal bytes are done; a stretch that is mostly unequal stands at another address and counts as todo as a whole."""
    e = same(o, m, a, b)
    if not e or sum(e) < 0.5 * len(e):
        marks.set(a, b, part, "todo")
        return
    marks.set(a, b, part, "libdone")
    for i, ok in enumerate(e):
        if not ok:                      # the whole operand, not only its unequal bytes
            marks.state[max(a - marks.va + i // 4 * 4, 0)] = marks.state[a - marks.va + i] = STATES.index("todo") + 1


def text_part(kind, lib):
    lib = lib.lower()
    if kind == "rw":
        return "RenderWare"
    if kind == "init":
        return "Start-up functions"
    if "libc" in lib:
        return "C runtime"
    if "xvoice" in lib or "xhv" in lib:
        return "Voice library"
    return "Other Xbox libraries"


def qfe_ranges(summary):
    out = []
    for v in summary.get("qfe_blobs", {}).values():
        for s in v:
            a, b = re.search(r"(0x[0-9a-f]+)-(0x[0-9a-f]+)", s).groups()
            out.append((int(a, 16), int(b, 16)))
    return out


def text(o, m, d, qfe):
    import hdrlink
    s = o.section(".text")
    k = Marks(s["va"], s["rsize"])
    rows = json.load(open(os.path.join(d, "finaldiff.json")))["rows"]
    for r in rows:
        st = {"identical": "done", "masked-equal": "todo"}.get(r["state"], "wrong")
        k.set(int(r["va"], 16), int(r["end"], 16), "Game code", st)
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "text_regions.csv"), encoding="utf-8")):
        a, b = int(r["start_va"], 16), int(r["end_va"], 16)
        if r["kind"] in ("game", "init") or a < GAME_END or EA[0] <= a < EA[1]:
            continue
        p = text_part(r["kind"], r["library"])
        if r["object"] == "padding":
            k.set(a, b, None, "other")
        elif r["kind"] in ("rw", "unknown") or p == "RenderWare":
            k.set(a, b, p, "copied")
        else:
            compare(k, o, m, a, b, p)
    k.set(EA[0], EA[1], "EA online SDK", "todo")
    for a, b in qfe:
        k.set(a, b, "Other Xbox libraries" if not (0x227700 <= a < 0x257580) else "Voice library", "copied")
    # start-up functions: an entry of the game's table with an equal function of ours, and the bytes at its place equal, is done
    pairs = {int(r["game"], 16) for r in csv.DictReader(open(os.path.join(d, "startup_pairs.csv")))}
    import hdrconsts
    tab = sorted({v for v in hdrconsts.Game().tab if INIT[0] <= v < INIT[1]})
    k.set(INIT[0], INIT[1], "Start-up functions", "other")
    for i, v in enumerate(tab):
        end = tab[i + 1] if i + 1 < len(tab) else INIT[1]
        n = min(hdrlink.startup_size(o, v), end - v)
        n = min((n + 15) // 16 * 16, end - v)
        k.set(v, v + n, None, "copied" if v not in pairs else "done" if all(same(o, m, v, v + n)) else "todo")
    return k


def in_image(v, secs):
    return any(a <= v < b for a, b in secs)


def data(o, d, name):
    """.rdata / .data: which bytes an object of ours covers with the original's value (from data_redirects.csv: our address, the original's)."""
    import hdrlink
    s = o.section(name)
    k = Marks(s["va"], s["rsize"])
    img = hdrlink.image_of(d)
    osecs = [(q["va"], q["va"] + q["vsize"]) for q in o.sections]
    msecs = [(a, a + len(c)) for _n, a, c in img.secs]
    todo, wrong = STATES.index("todo") + 1, STATES.index("wrong") + 1
    rows = []
    for r in csv.DictReader(open(os.path.join(d, "data_redirects.csv"))):
        if r["orig"] and r["size"]:
            rows.append((int(r["orig"], 16), int(r["ours"], 16), int(r["size"]), r["kind"] == "static"))
    rows.sort(key=lambda r: -r[2])      # small objects last: the exact ones win over the inferred stretches
    for a, mine, n, inferred in rows:
        lo, hi = max(a, s["va"]), min(a + n, s["va"] + s["rsize"])
        if lo >= hi:
            continue
        x, y = o.read_va(lo, hi - lo), img.rd(mine + lo - a, hi - lo)
        i = 0
        while i < hi - lo:
            w = 4 if (lo + i) % 4 == 0 and i + 4 <= hi - lo else 1
            p, q = x[i:i + w], y[i:i + w]
            ok = p == q
            if not ok and w == 4:       # a pointer: another address is expected as long as ours is not in place
                ok = in_image(struct.unpack("<I", p)[0], osecs) and in_image(struct.unpack("<I", q)[0], msecs)
            j = lo - s["va"] + i
            for z in range(j, j + w):
                if ok:
                    k.state[z] = todo
                elif not k.state[z] and not inferred:       # a `static` row's size is the way to the next name: no verdict from it
                    k.state[z] = wrong
            i += w
    k.spans.append((0, len(k.state), "Game data"))
    whose, raw, i = owners(o), o.section_bytes(name), 0
    while i < len(raw):                 # stretches no object of ours covers: whose code uses them, and is there anything in them
        if k.state[i]:
            i += 1
            continue
        j = i
        while j < len(raw) and not k.state[j]:
            j += 1
        cuts = [i] + [t - s["va"] for t in whose[0][bisect.bisect_right(whose[0], s["va"] + i):bisect.bisect_left(whose[0], s["va"] + j)]] + [j]
        for a, b in zip(cuts, cuts[1:]):
            q = bisect.bisect_right(whose[0], s["va"] + a) - 1
            own = whose[1][q] if q >= 0 else "game"
            if name == ".rdata" and s["va"] + a < THUNKS[1]:
                k.set(s["va"] + a, s["va"] + min(b, THUNKS[1] - s["va"]), "Library data", "libdone")
                a = THUNKS[1] - s["va"]
            if a < b:
                k.set(s["va"] + a, s["va"] + b, "Library data" if own != "game" else "Game data", "copied" if any(raw[a:b]) else "other")
        i = j
    return k


def owners(o):
    """(addresses, owners) of every data address the original's relocations name: who refers to it, "game" (also EA and the start-up code), "rw" or
    "lib"; library objects are linked in front of or behind the game's, so a stretch belongs to whoever names its beginning."""
    if owners.cache:
        return owners.cache
    regions = [(0x11000, GAME_END, "game"), (EA[0], EA[1], "game"), (INIT[0], INIT[1], "game")]
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "text_regions.csv"), encoding="utf-8")):
        a, b = int(r["start_va"], 16), int(r["end_va"], 16)
        if a >= GAME_END and not EA[0] <= a < EA[1] and r["kind"] != "init":
            regions.append((a, b, "rw" if r["kind"] == "rw" else "lib"))
    regions.sort()
    starts, ref = [r[0] for r in regions], {}
    for r in csv.DictReader(open(repo_paths.build_map("relocs.csv"))):
        t, v = int(r["target_va"], 16), int(r["site_va"], 16)
        if t < THUNKS[0] or r["type"] != "DIR32":
            continue
        if v < TEXT_END:
            q = regions[max(bisect.bisect_right(starts, v) - 1, 0)]
            own = q[2] if v < q[1] else "lib"
        elif v < THUNKS[0]:
            own = "lib"                 # the libraries' own sections, XMV .. XPP
        else:
            continue                    # data that points at data says nothing by itself
        c = ref.setdefault(t, {})
        c[own] = c.get(own, 0) + 1
    t = sorted(ref)
    owners.cache = (t, [max(ref[x], key=ref[x].get) for x in t])
    return owners.cache


owners.cache = None


def sections(o, m, qfe, into):
    names = dict(XMV="Video and sound libraries", DSOUND="Video and sound libraries", WMADEC="Video and sound libraries",
                 DOLBY="Video and sound libraries", XONLINE="Network libraries", XNET="Network libraries", XON_RD="Network libraries",
                 D3D="Graphics libraries", XGRPH="Graphics libraries")
    for s in o.sections:
        if s["name"] in (".text", ".rdata", ".data"):
            continue
        k = Marks(s["va"], s["rsize"])
        p = names.get(s["name"], "Other Xbox libraries")
        if s["name"] in FROM_ORIGINAL:
            k.set(s["va"], s["va"] + s["rsize"], "Title pictures", "copied")
        else:
            try:
                there = m.section(s["name"])
            except StopIteration:
                there = None
            if there is None:
                k.set(s["va"], s["va"] + s["rsize"], p, "todo")
            else:                       # the sections behind .data stand elsewhere in our image: compare them by offset
                x, y = o.section_bytes(s["name"]), m.section_bytes(s["name"])
                eq = [q == r for q, r in zip(x, y)] + [False] * (len(x) - min(len(x), len(y)))
                good = sum(eq) >= 0.5 * len(eq)
                k.set(s["va"], s["va"] + s["rsize"], p, "libdone" if good else "todo")
                for i, e in enumerate(eq):
                    if good and not e:
                        k.state[i] = STATES.index("todo") + 1
            for a, b in qfe:
                k.set(a, b, None, "copied")
        k.count(p, "other", into)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--dir", required=True, help="finished finallink.py output (after finaldiff.py)")
    ap.add_argument("--full", help="ltcgfull.json of the whole-program link the final link was made from")
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args()
    d = os.path.abspath(a.dir)
    o, m = Xbe(repo_paths.orig("default.xbe")), Xbe(os.path.join(d, "default.xbe"))
    summary = json.load(open(os.path.join(d, "summary.json")))
    diff = json.load(open(os.path.join(d, "finaldiff.json")))
    qfe = qfe_ranges(summary)
    parts = {}
    text(o, m, d, qfe).count("Padding and headers", "other", parts)
    for n in (".rdata", ".data"):
        data(o, d, n).count("Data", "copied", parts)
    sections(o, m, qfe, parts)
    size = os.path.getsize(repo_paths.orig("default.xbe"))
    used = sum(sum(c.values()) for c in parts.values())
    pad = parts.setdefault("Padding and headers", {})
    pad["other"] = pad.get("other", 0) + size - used
    total = {s: sum(c.get(s, 0) for c in parts.values()) for s in STATES}
    assert sum(total.values()) == size, (total, size)
    full = json.load(open(a.full)) if a.full else {}
    ct = diff["crosstab"].get("MATCH", {})
    res = dict(date=datetime.date.today().isoformat(), link=os.path.basename(d), size=size, sha1_equal=diff["sha1"]["orig"] == diff["sha1"]["ours"],
               full_matched=full.get("matched"), full_total=full.get("total"),
               final=dict(total=len(diff["rows"]), **{k.replace("-", "_"): v for k, v in ct.items()}), at_address=diff["same_addr"],
               states=total, parts=parts)
    json.dump(res, open(a.out, "w", newline="\n"), indent=1, sort_keys=True)
    print("%-28s %s" % ("part", " ".join("%9s" % s for s in STATES)))
    for p, c in sorted(parts.items(), key=lambda t: -sum(t[1].values())) + [("WHOLE FILE", total)]:
        print("%-28s %s" % (p, " ".join("%9d" % c.get(s, 0) for s in STATES)))
    print("wrote", os.path.relpath(a.out, ROOT))


if __name__ == "__main__":
    main()

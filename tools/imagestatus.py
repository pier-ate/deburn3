"""What every byte of the original default.xbe is in our final link: made by us and in place, made by us but not in place, or still a copy.

  python tools/imagestatus.py --dir build/finallink_NAME [--full build/ltcgfull_NAME/ltcgfull.json] [--out docs/images/imagestatus.json]
                              [--covered docs/research/final-link.md]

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

"done" for a function speaks of its code: with finallink.py --data-at-orig --data-redirect the operands point at the copy of the original's data, so it
holds only together with the data, and no data byte is ever "done" with that recipe.
(q26x) With finallink.py --own-data the data is our own. tools/placerun.py moves the objects to their addresses and writes down whose each byte is
(data_places.csv): an object of ours is "done" (`placed_by_tool` in the JSON: how many of these bytes the tool had to move; the linker alone would have
put them elsewhere), library data "libdone", what was cut out of the original "copied". No byte counts that is not equal in the finished file, and an
operand the tool sent to another address of the same constant (equal_constants.tsv) is "todo"."""
import argparse
import bisect
import csv
import datetime
import hashlib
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

    originals = []                      # (q38x) (first, end, part) of every byte `copied` or `wrong`, for --covered

    def count(self, default_part, default_state, into):
        part = [default_part] * len(self.state)
        for a, b, p in self.spans:
            part[a:b] = [p] * (b - a)
        for i, s in enumerate(self.state):
            if (STATES[s - 1] if s else default_state) in ("copied", "wrong"):
                last = self.originals[-1] if self.originals else None
                if last and last[1] == self.va + i and last[2] == part[i]:
                    last[1] += 1
                else:
                    self.originals.append([self.va + i, self.va + i + 1, part[i]])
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


def compare(marks, o, m, a, b, part, state="libdone"):
    """Library code: equal bytes are done; a stretch that is mostly unequal stands at another address and counts as todo as a whole."""
    e = same(o, m, a, b)
    if not e or sum(e) < 0.5 * len(e):
        marks.set(a, b, part, "todo")
        return
    marks.set(a, b, part, state)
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


def redirected(d):
    """(q26x) the operands placerun.py sent to another address of the same constant"""
    p = os.path.join(d, "equal_constants.tsv")
    return [int(l.split("\t")[0], 16) for l in open(p) if l.startswith("0x")] if os.path.exists(p) else []


def text(o, m, d, qfe, own_ea=False, rw=()):
    """own_ea (q26x): the EA SDK's code comes from src/eaonline and its operands point at our own data, so equal bytes are done; rw (rwl): the same for
    the files of src/renderware in a link with --own-rw, [section, first, end, file] of summary.json"""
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
    if own_ea:
        compare(k, o, m, EA[0], EA[1], "EA online SDK", "done")
    else:
        k.set(EA[0], EA[1], "EA online SDK", "todo")
    for section, a, b, _file in rw:
        if section == ".text":
            compare(k, o, m, a, b, "RenderWare", "done")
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
    for v in redirected(d):
        if k.va <= v < k.va + len(k.state):
            k.set(v, v + 4, None, "todo")
    return k


def in_image(v, secs):
    return any(a <= v < b for a, b in secs)


def known_addresses(o):
    """every data address the game names: a target of a relocation of its code, or a row of config/symbols.csv"""
    out = set(owners(o)[0])
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8", errors="replace")):
        try:
            out.add(int(r["address"], 16))
        except (TypeError, ValueError):
            pass
    return sorted(out)


def verdict_end(named, kind, a, end):
    """(q26x, q27x's rule) How far a row of data_redirects.csv can say "another value". The size of a `static` row, and of a `global` row without a
    known type, is the way to the next name in OUR map; data of the game's next file can lie in between (8,234 "wrong" bytes in q25g, 284 with this
    rule, none of them a wrong value in our source). So: not at all for a static, for a global up to the next address the game itself names."""
    if kind == "static":
        return a
    if kind == "global":
        i = bisect.bisect_right(named, a)
        return min(end, named[i]) if i < len(named) else end
    return end


def data(o, d, name):
    """.rdata / .data: which bytes an object of ours covers with the original's value (from data_redirects.csv: our address, the original's)."""
    import hdrlink
    s = o.section(name)
    k = Marks(s["va"], s["rsize"])
    img = hdrlink.image_of(d)
    osecs = [(q["va"], q["va"] + q["vsize"]) for q in o.sections]
    msecs = [(a, a + len(c)) for _n, a, c in img.secs]
    todo, wrong = STATES.index("todo") + 1, STATES.index("wrong") + 1
    rows, named = [], known_addresses(o)
    for r in csv.DictReader(open(os.path.join(d, "data_redirects.csv"))):
        if r["orig"] and r["size"]:
            rows.append((int(r["orig"], 16), int(r["ours"], 16), int(r["size"]), r["kind"]))
    rows.sort(key=lambda r: -r[2])      # small objects last: the exact ones win over the inferred stretches
    for a, mine, n, kind in rows:
        lo, hi = max(a, s["va"]), min(a + n, s["va"] + s["rsize"])
        if lo >= hi:
            continue
        sure = verdict_end(named, kind, a, a + n)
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
                elif not k.state[z] and s["va"] + z < sure:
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


OWN_DATA = [(0x3830E0, 0x3B2354), (0x3B2390, 0x3BFDA8), (0x3C7DC0, 0x41A7AC)]     # the game's own share of .rdata and .data; around it the libraries'


FONTS = (0x3C84D8, 0x3E7B98)            # artwork: tools/fontart.py writes it out of the user's original for src/render/viewsetup.cpp


def read_places(d):
    """(q26x) [(first, end, state)] of tools/placerun.py, None for a link without that step"""
    p = os.path.join(d, "data_places.csv")
    if not os.path.exists(p):
        return None
    return [(int(r["first"], 16), int(r["end"], 16), r["state"]) for r in csv.DictReader(open(p))]


def placed(o, m, places, name, rw=()):
    """(q26x) .rdata / .data / XON_RD of a link with our own data -> (marks, bytes moved by the tool). A byte placerun.py says nothing about is a copy.
    rw (rwl): as in text()"""
    s, moved = o.section(name), 0
    k = Marks(s["va"], s["rsize"])
    end = s["va"] + s["rsize"]
    eq = same(o, m, s["va"], end)
    k.set(s["va"], end, "Library data", "copied")
    for a, b in OWN_DATA:
        k.set(a, b, "Game data", "copied")
    for a, b, state in places:
        a, b = max(a, s["va"]), min(b, end)
        if a >= b:
            continue
        if state in ("linker", "tool"):         # also where it stands among the libraries' (the EA SDK's texts)
            k.set(a, b, "RenderWare" if any(q[1] <= a < q[2] for q in rw) else "Game data", "done")
            moved += b - a if state == "tool" else 0
        else:
            k.set(a, b, "Library data" if state == "library" else None, {"library": "libdone", "zero": "other", "wrong": "wrong"}.get(state, "copied"))
        for i in range(a - s["va"], b - s["va"]):
            if not eq[i] and k.state[i] != STATES.index("copied") + 1:
                k.state[i] = STATES.index("wrong") + 1
                moved -= state == "tool"
    a, b = max(FONTS[0], s["va"]), min(FONTS[1], end)
    if a < b and any(p[0] < b and p[1] > a and p[2] in ("linker", "tool") for p in places):
        moved -= sum(min(b, p[1]) - max(a, p[0]) for p in places if p[2] == "tool" and p[0] < b and p[1] > a)
        k.set(a, b, "Game data", "copied")          # (pa1) the linker lays them down, but the build reads them from the original
    return k, moved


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


def sections(o, m, qfe, into, places=None):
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
            for a, b, state in places or ():    # (q26x) XON_RD: what placerun.py took from the original
                if state in ("copied", "wrong"):
                    k.set(a, b, None, state)
        k.count(p, "other", into)


def function_states(crosstab):
    """(q29x) finaldiff.py's {harness status: {state in the final file: count}} -> {state: count}. All of them, not only the harness MATCHes: with
    B3_SRC_ROOT set finaldiff.py finds no progress.json and calls every function "not decompiled", and the map then showed 0 equal functions"""
    out = {}
    for c in crosstab.values():
        for k, v in c.items():
            out[k] = out.get(k, 0) + v
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--dir", required=True, help="finished finallink.py output (after finaldiff.py)")
    ap.add_argument("--full", help="ltcgfull.json of the whole-program link the final link was made from")
    ap.add_argument("--out", default=OUT)
    ap.add_argument("--covered", metavar="FILE", help="(q38x) also write what in the file is not made from our source by the linker, as tables between the two "
                                                      "marks of FILE (docs/research/final-link.md); a link made with --own-data only (tools/coverstatus.py)")
    a = ap.parse_args()
    d = os.path.abspath(a.dir)
    o, m = Xbe(repo_paths.orig("default.xbe")), Xbe(os.path.join(d, "default.xbe"))
    summary = json.load(open(os.path.join(d, "summary.json")))
    diff = json.load(open(os.path.join(d, "finaldiff.json")))
    qfe = qfe_ranges(summary)
    parts, places, moved = {}, read_places(d), 0
    rw = summary.get("own_rw", {}).get("ranges", [])            # (rwl) finallink.py --own-rw
    text(o, m, d, qfe, places is not None and summary.get("ea_objects", 0) > 0, rw).count("Padding and headers", "other", parts)
    for n in (".rdata", ".data"):
        if places is None:
            data(o, d, n).count("Data", "copied", parts)
        else:                           # (q26x)
            k, by_tool = placed(o, m, places, n, rw)
            k.count("Library data", "copied", parts)
            moved += by_tool
    sections(o, m, qfe, parts, places)
    size = os.path.getsize(repo_paths.orig("default.xbe"))
    used = sum(sum(c.values()) for c in parts.values())
    pad = parts.setdefault("Padding and headers", {})
    pad["other"] = pad.get("other", 0) + size - used
    total = {s: sum(c.get(s, 0) for c in parts.values()) for s in STATES}
    assert sum(total.values()) == size, (total, size)
    full = json.load(open(a.full)) if a.full else {}
    ct = function_states(diff["crosstab"])
    # finaldiff compares the file before xbe_finalize.py copies the header fields that cannot be made (default.retail.xbe); the finished one is default.final.xbe
    done = os.path.join(d, "default.final.xbe")
    sha = hashlib.sha1(open(done, "rb").read()).hexdigest() if os.path.exists(done) else diff["sha1"]["ours"]
    if not full and diff["sha1"]["orig"] == sha:        # every function is the game's then, no comparison needed (tools/fullbuild.py makes none)
        full = dict(matched=len(diff["rows"]), total=len(diff["rows"]))
    res = dict(date=datetime.date.today().isoformat(), link=os.path.basename(d), size=size, sha1_equal=diff["sha1"]["orig"] == sha,
               full_matched=full.get("matched"), full_total=full.get("total"),
               final=dict(total=len(diff["rows"]), **{k.replace("-", "_"): v for k, v in ct.items()}), at_address=diff["same_addr"],
               states=total, parts=parts)
    if places is not None:
        res["placed_by_tool"], res["redirected_operands"] = moved, len(redirected(d))
    json.dump(res, open(a.out, "w", newline="\n"), indent=1, sort_keys=True)
    print("%-28s %s" % ("part", " ".join("%9s" % s for s in STATES)))
    for p, c in sorted(parts.items(), key=lambda t: -sum(t[1].values())) + [("WHOLE FILE", total)]:
        print("%-28s %s" % (p, " ".join("%9d" % c.get(s, 0) for s in STATES)))
    if places is not None:
        print("of the done data %d bytes were put in place by tools/placerun.py, not by the linker; %d operands sent to another address of the same constant "
              "(todo)" % (moved, res["redirected_operands"]))
    print("wrote", os.path.relpath(a.out, ROOT))
    if a.covered:
        import coverstatus
        import placerun
        spans = [r for r in Marks.originals if not any(p <= r[0] < q for p, q in placerun.AREAS.values())]
        coverstatus.write(a.covered, coverstatus.report(d, o, spans, total["copied"] + total["wrong"]))
        print("wrote the table of what the SHA-1 covers into", a.covered)


if __name__ == "__main__":
    main()

"""(t6) Load-only globals: data the game's compiled (/GL, LTCG-region) code only LOADS.

g_progressionData 0x4D1FE8 (t5, g19) is a pointer the compiled code reads 24 times and never stores or takes the address
of: it is written by native (non-/GL) code. A /GL data stand-in for it hides nothing from LTCG, a NATIVE definition
(config/data_native.csv) does, and 0x1E5C0 then matches in the whole-program link. This tool lists the other
globals of that shape.

Which globals: every data stand-in ltcgfull generated (STANDINS dir, `// 0x<va>` comment on each definition line,
const/initialised ones skipped), i.e. the globals the whole-program link has to invent a definition for.
Extent of an object: the scalar type size escapeaudit's address_book knows, else the distance to the next known
data address (cap 0x2000).

References come from escapeaudit.Refs.scan (capstone over every function + dword scan of the data sections):
  load      direct / indexed memory operand, not written
  store     direct-st / indexed-st (written or read-modify-write)
  addr      imm / lea (address taken)
  data      a dword in a data section points into the object (table, vtable)
split into COMPILED (site inside harness.LTCG_REGIONS) and NATIVE (RenderWare, CRT, XDK).
Class:
  LOADONLY   compiled: loads > 0, no store, no addr, no data pointer          <- candidates
  LOADONLY+  the same, but the native code takes the address (it may store through it)
  FIELD      would be LOADONLY, but the global lies inside a larger object (escapeaudit.enclosing_objects evidence)
             that has an address taken: the game writes it through the base register (g_frameTime 0x60EA1C is
             g_raceClock+0x1C): not a candidate
  other classes (RW, STORE, ADDR, DATA, NOREF) are only counted.
Readers: the compiled functions that load it. With --json (default: the finished ltcgfull dir's ltcgfull.json) each
reader is marked LOSER when build/progress.json says MATCH and the whole-program link says otherwise (the functions a
native definition could win back), MATCH-FULL when both match.

Usage:
    python tools/loadonly.py [--standins build/ltcgfull_NAME/standins] [--json build/ltcgfull_NAME/ltcgfull.json]
                             [--all] [--min-loser 1]
Output: build/reports/loadonly.tsv (every global, one row; candidates first) and a candidate table on stdout.
Read only: no compile, ~15 s. The standins dir and json are only read (never write into another agent's ltcgfull dir).
"""
import argparse
import bisect
import csv
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import escapeaudit  # noqa: E402
import harness  # noqa: E402

DEF_RE = re.compile(r"(\w+)\s*(?:\[[^\]]*\]\s*)*;\s*//\s*0x([0-9A-Fa-f]{5,8})\b")


def standin_globals(d):
    """[(name, addr)] from the generated stand-in files (definition lines carry `// 0x<va>`)."""
    out = {}
    for f in sorted(glob.glob(os.path.join(d, "*.cpp"))):
        for line in open(f, encoding="utf-8", errors="replace"):
            line = line.strip()
            if line.startswith(("#", "//")):
                continue
            # a line may hold `extern T x[]; T x[..];  // 0x...`: the comment belongs to the last declarator
            if re.search(r"\bconst\b", line) or "=" in line.split("//")[0]:
                continue
            m = DEF_RE.search(line)
            if m:
                out[m.group(1)] = int(m.group(2), 16)
    return sorted(out.items(), key=lambda kv: kv[1])


def default_standins():
    """The standins dir of the newest finished ltcgfull run of this checkout, or None (a fresh worktree has none)."""
    runs = [d for d in glob.glob(os.path.join(ROOT, "build", "ltcgfull*"))
            if os.path.exists(os.path.join(d, "ltcgfull.json")) and glob.glob(os.path.join(d, "standins", "*.cpp"))]
    if not runs:
        return None
    return os.path.join(max(runs, key=lambda d: os.path.getmtime(os.path.join(d, "ltcgfull.json"))), "standins")


def native_names():
    p = os.path.join(ROOT, "config", "data_native.csv")
    if not os.path.exists(p):
        return set()
    return {r["name"] for r in csv.DictReader(open(p, encoding="utf-8"))}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--standins", help="stand-in sources of a finished ltcgfull run (default: the newest "
                    "build/ltcgfull*/ of this checkout that has both a standins dir and an ltcgfull.json)")
    ap.add_argument("--json", help="that run's ltcgfull.json (default: next to the standins dir)")
    ap.add_argument("--all", action="store_true", help="print every class, not only LOADONLY")
    ap.add_argument("--min-loser", type=int, default=0, help="only candidates with at least N loser readers")
    a = ap.parse_args()
    a.standins = a.standins or default_standins()
    if not a.standins:
        sys.exit("loadonly: no finished whole-program link (build/ltcgfull*/ with standins/ and ltcgfull.json) in %s; "
                 "give one with --standins DIR" % ROOT)
    a.json = a.json or os.path.join(os.path.dirname(os.path.abspath(a.standins)), "ltcgfull.json")

    globs = standin_globals(a.standins)
    if not globs:
        sys.exit("loadonly: no stand-in globals (`T name;  // 0x<va>` lines) in %s" % a.standins)
    print("stand-ins: %s (%d globals)" % (a.standins, len(globs)))
    names = [n for n, _ in globs]
    book, known = escapeaudit.address_book(names)
    known = sorted(set(known) | {v for _, v in globs})
    ranges = []
    info = {}
    for n, va in globs:
        sz = (book.get(n) or (None, None))[1]
        if not sz:
            i = bisect.bisect_right(known, va)
            sz = min((known[i] - va) if i < len(known) else 4, 0x2000)
        ranges.append((va, va + sz, n))
        info[n] = (va, sz)
    ranges.sort()
    # overlapping ranges would hide each other in Refs.scan (bisect on lo): clip to the next start
    for i in range(len(ranges) - 1):
        if ranges[i][1] > ranges[i + 1][0]:
            ranges[i] = (ranges[i][0], ranges[i + 1][0], ranges[i][2])
    refs = escapeaudit.Refs()
    res = refs.scan(ranges)
    # every address the code or data takes (any kind of reference that is not a plain load/store) and the objects
    # with evidence-based extents (escapeaudit.enclosing_objects): a global inside an object whose address is taken
    # (`mov reg, BASE` then [reg+d]) is a field the game writes through the base: FIELD, not a candidate
    allh = refs.scan([(0x36B7C0, 0x780000, 0)])[0]
    taken = set()
    for kind, site, txt in allh:
        if kind in ("imm", "lea", "data", "code?"):
            for tok in re.findall(r"0x[0-9a-f]+", txt):
                v = int(tok, 16)
                if 0x36B7C0 <= v < 0x780000:
                    taken.add(v)
    taken = sorted(taken)
    encl = escapeaudit.enclosing_objects(refs, [s for k, s, t in allh if k in ("imm", "lea")])

    def enclosing(ad, size):
        best = None
        for lo, hi, n, how in encl:
            if lo > ad:
                break
            if not (lo <= ad < hi) or (lo == ad and hi <= ad + size):
                continue
            i = bisect.bisect_left(taken, lo)
            tk = None
            while i < len(taken) and taken[i] < hi:
                if not (ad <= taken[i] < ad + size):
                    tk = taken[i]
                    break
                i += 1
            if tk is None:
                continue
            if best is None or hi - lo < best[0]:
                best = (hi - lo, n, lo, how, tk)
        return "" if not best else "%s@0x%06X(%s) taken 0x%06X" % (best[1], best[2], best[3], best[4])

    harn = {}
    pj = os.path.join(ROOT, "build", "progress.json")
    if not os.path.exists(pj):
        print("note: no build/progress.json here: readers cannot be marked LOSER (run tools/progress.py)")
    prog = json.load(open(pj)) if os.path.exists(pj) else {"files": {}}
    for r in prog["files"].values():
        for v, s in (r.get("results") or {}).items():
            harn[int(v, 16)] = s
    full = {}
    if os.path.exists(a.json):
        for f, r in json.load(open(a.json))["files"].items():
            for v, s in r.items():
                full[int(v, 16)] = s
    nat = native_names()
    regions = harness.LTCG_REGIONS

    def compiled(site):
        return any(lo <= site < hi for lo, hi in regions)

    rows = []
    for n, va in globs:
        lo, hi, _ = next(r for r in ranges if r[2] == n)
        c = {"load": [], "store": [], "addr": [], "data": []}
        nv = {"load": 0, "store": 0, "addr": 0, "data": 0}
        for kind, site, text in res[n]:
            k = ("store" if kind.endswith("-st") else "load" if kind in ("direct", "indexed")
                 else "data" if kind == "data" else "addr" if kind in ("imm", "lea") else None)
            if k is None:
                continue
            if kind == "data" or compiled(site):
                c[k].append((site, text))
            else:
                nv[k] += 1
        # data words inside code regions that no instruction owns are counted as data above; native ones as NATIVE
        cls = "NOREF"
        if c["load"] or c["store"] or c["addr"] or c["data"]:
            if c["store"]:
                cls = "STORE"
            elif c["addr"]:
                cls = "ADDR"
            elif c["data"]:
                cls = "DATA"
            else:
                cls = "LOADONLY+" if nv["addr"] or nv["store"] else "LOADONLY"
        elif nv["load"] or nv["store"] or nv["addr"]:
            cls = "RW"
        enc = enclosing(va, hi - lo)
        if enc and cls.startswith("LOADONLY"):
            cls = "FIELD"
        readers = {}
        for site, _ in c["load"]:
            f = refs.func_at(site)
            if f:
                readers[f[0]] = 1
        rs = []
        nl = 0
        for f in sorted(readers):
            h, g = harn.get(f), full.get(f)
            tag = ("LOSER" if h == "MATCH" and g not in (None, "MATCH") else
                   "MATCH-FULL" if h == "MATCH" and g == "MATCH" else "NM" if h else "-")
            nl += tag == "LOSER"
            rs.append("0x%X:%s" % (f, tag))
        rows.append(dict(name=n, addr="0x%X" % va, size=hi - lo, cls=cls, loads=len(c["load"]), stores=len(c["store"]),
                         addrs=len(c["addr"]), data=len(c["data"]), nat_load=nv["load"], nat_store=nv["store"],
                         nat_addr=nv["addr"], losers=nl, done=int(n in nat), enclosing=enc,
                         readers=" ".join(rs)))
    order = {"LOADONLY": 0, "LOADONLY+": 1}
    rows.sort(key=lambda r: (order.get(r["cls"], 9), -r["losers"], r["addr"]))
    os.makedirs(os.path.join(ROOT, "build", "reports"), exist_ok=True)
    cols = list(rows[0])
    with open(os.path.join(ROOT, "build", "reports", "loadonly.tsv"), "w", newline="") as fh:
        w = csv.DictWriter(fh, cols, delimiter="\t")
        w.writeheader()
        w.writerows(rows)
    from collections import Counter
    print("globals %d; classes %s" % (len(rows), dict(Counter(r["cls"] for r in rows))))
    for r in rows:
        if (r["cls"].startswith("LOADONLY") or a.all) and r["losers"] >= a.min_loser:
            print("%-28s %s sz=%-5d %-9s ld=%-3d natst=%-2d nataddr=%-2d losers=%d  %s" % (
                r["name"], r["addr"], r["size"], r["cls"], r["loads"], r["nat_store"], r["nat_addr"], r["losers"],
                " ".join(x.split(":")[0] for x in r["readers"].split() if x.endswith("LOSER"))))


if __name__ == "__main__":
    main()

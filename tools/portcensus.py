"""PC-port census: what the game reaches outside its own code.

usage: python tools/portcensus.py [--calls-only]   (--calls-only: direct-call edges only, a lower bound)

Reads the Ghidra export in build/map/ (functions.csv, calls.csv, datarefs.csv, relocs.csv, strings.csv,
libhits.csv) plus config/symbols.csv. No compile, ~2 s.

1. RenderWare reachability: every game function (0x11000-0x1CF05E) is a root. Edges are direct calls, plus
   address-taken functions: a reached function reads a data object, and a DIR32 reloc inside that object
   points at a function (driver function tables, plugin callbacks). A data object runs from a referenced
   address to the next referenced address. RenderWare functions reached this way need port source; the
   rest of the 1,156 can stay out of the port.
   Each RenderWare function is attributed to a source file through the .rdata it reads: every file's
   constants sit right after its rcsid string (0x36C390-0x36DBB0, 0x374CE5..), so the nearest rcsid at or
   below the function's most-read rcsid-region address names the file. Functions with no such read take
   their neighbours' file when both neighbours agree (code is in link order), else "?".
2. Library surface: every function outside the game and RenderWare that the game or reached RenderWare
   calls directly (D3D, XGRPH, DSOUND, XMV, XNET, XONLINE, XPP, CRT, xgraphics in .text), with caller counts.
   D3D functions the game inlines (d3d8ltcg) are not calls; their D3D-section data reads are listed too.

Writes build/reports/portcensus_rw.tsv, portcensus_rwfiles.tsv, portcensus_libs.tsv, portcensus_libdata.tsv
and prints a summary.
"""
import bisect
import collections
import csv
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAP = os.path.join(ROOT, "build", "map")
OUT = os.path.join(ROOT, "build", "reports")

GAME = (0x11000, 0x1CF05E)
RW = [(0x1D7030, 0x20F9AE), (0x24D5A0, 0x24DAD2)]
RW_AUDIO = (0x209FF0, 0x20D0AB)  # DirectSound layer inside the RenderWare block (text-regions.md)
RCSID_RE = re.compile(r"//RenderWare/RW36Active/rwsdk/(\S+?)#\d+")


def h(s):
    return int(s, 16)


def in_game(va):
    return GAME[0] <= va < GAME[1]


def in_rw(va):
    return any(a <= va < b for a, b in RW)


def read_csv(name):
    with open(os.path.join(MAP, name), newline="", encoding="utf-8", errors="replace") as f:
        return list(csv.DictReader(f))


def main():
    funcs = {}
    for r in read_csv("functions.csv"):
        try:
            funcs[h(r["va"])] = r
        except ValueError:
            continue
    starts = sorted(funcs)

    names = {va: r["name"] for va, r in funcs.items()}
    for r in read_csv("libhits.csv"):
        try:
            names[h(r["address"])] = r["symbol"]
        except ValueError:
            pass
    with open(os.path.join(ROOT, "config", "symbols.csv"), newline="", encoding="utf-8") as f:
        symdata = {}
        for r in csv.DictReader(f):
            try:
                va = h(r["address"])
            except (ValueError, TypeError):
                continue
            if r["kind"] == "func":
                names[va] = r["name"]
            else:
                symdata[va] = r["name"]

    calls = collections.defaultdict(set)
    for r in read_csv("calls.csv"):
        calls[h(r["caller_va"])].add(h(r["callee_va"]))

    drefs = collections.defaultdict(list)
    all_targets = set()
    for r in read_csv("datarefs.csv"):
        t = h(r["target_va"])
        drefs[h(r["func_va"])].append((t, r["target_section"]))
        all_targets.add(t)

    # DIR32 relocs inside data: site -> target function
    data_relocs = []
    for r in read_csv("relocs.csv"):
        if r["kind"] == "data" and r["type"] == "DIR32":
            t = h(r["target_va"])
            if t in funcs:
                data_relocs.append((h(r["site_va"]), t))
    data_relocs.sort()
    reloc_sites = [s for s, _ in data_relocs]
    obj_starts = sorted(all_targets)
    calls_only = "--calls-only" in sys.argv

    def object_targets(addr):
        """Functions whose address sits in the data object starting at addr."""
        i = bisect.bisect_right(obj_starts, addr)
        end = obj_starts[i] if i < len(obj_starts) else addr + 4
        end = min(end, addr + 0x800)
        lo = bisect.bisect_left(reloc_sites, addr)
        hi = bisect.bisect_left(reloc_sites, end)
        return [data_relocs[k][1] for k in range(lo, hi)]

    # closure from every game function
    reached = {}  # va -> (depth, via kind, from va)
    frontier = [va for va in starts if in_game(va)]
    for va in frontier:
        reached[va] = (0, "root", 0)
    depth = 0
    while frontier:
        depth += 1
        nxt = []
        for f in frontier:
            outs = [(c, "call") for c in calls.get(f, ())]
            for t, _sec in ([] if calls_only else drefs.get(f, ())):
                if t in funcs:
                    outs.append((t, "addr"))
                else:
                    outs.extend((c, "table") for c in object_targets(t))
            for c, kind in outs:
                if c in reached or c not in funcs:
                    continue
                reached[c] = (depth, kind, f)
                if in_rw(c) or in_game(c):
                    nxt.append(c)  # library internals are not followed
        frontier = nxt

    # rcsid file attribution
    rcsids = []
    for r in read_csv("strings.csv"):
        m = RCSID_RE.search(r["text"])
        if m:
            rcsids.append((h(r["va"]), m.group(1)))
    rcsids.sort()
    rc_addrs = [a for a, _ in rcsids]
    rc_lo, rc_hi = rcsids[0][0], 0x36DBB0

    def rc_file(addr):
        if rc_lo <= addr < rc_hi or 0x374CE5 <= addr < 0x375400:
            i = bisect.bisect_right(rc_addrs, addr) - 1
            if i >= 0:
                return rcsids[i][1]
        return None

    rw_funcs = [va for va in starts if in_rw(va)]
    attr = {}
    for va in rw_funcs:
        votes = collections.Counter(f for t, _ in drefs.get(va, ()) for f in [rc_file(t)] if f)
        if votes:
            attr[va] = votes.most_common(1)[0][0]
    for i, va in enumerate(rw_funcs):
        if va in attr:
            continue
        if RW_AUDIO[0] <= va < RW_AUDIO[1]:
            attr[va] = "(audio layer 0x209FF0-0x20D0AB)"
            continue
        prev = next((attr.get(rw_funcs[j]) for j in range(i - 1, -1, -1) if rw_funcs[j] in attr), None)
        nxt_ = next((attr.get(rw_funcs[j]) for j in range(i + 1, len(rw_funcs)) if rw_funcs[j] in attr), None)
        attr[va] = (prev + " (by position)") if prev and prev == nxt_ else "?"

    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, "portcensus_rw.tsv"), "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        w.writerow(["va", "size", "name", "file", "reached", "depth", "via", "from"])
        for va in rw_funcs:
            d = reached.get(va)
            w.writerow([f"0x{va:06X}", funcs[va]["size"], names.get(va, ""), attr[va],
                        "yes" if d else "no", d[0] if d else "", d[1] if d else "",
                        f"0x{d[2]:06X}" if d else ""])

    per_file = collections.defaultdict(lambda: [0, 0, 0, 0])  # total n, total bytes, reached n, reached bytes
    for va in rw_funcs:
        key = attr[va].replace(" (by position)", "")
        sz = int(funcs[va]["size"])
        e = per_file[key]
        e[0] += 1
        e[1] += sz
        if va in reached:
            e[2] += 1
            e[3] += sz
    with open(os.path.join(OUT, "portcensus_rwfiles.tsv"), "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        w.writerow(["file", "funcs", "bytes", "reached_funcs", "reached_bytes"])
        for k, e in sorted(per_file.items(), key=lambda kv: -kv[1][3]):
            w.writerow([k] + e)

    # library surface
    users = [va for va in reached if in_game(va) or in_rw(va)]
    lib_callers = collections.defaultdict(lambda: [set(), set()])
    for f in users:
        for c in calls.get(f, ()):
            if c in funcs and not in_game(c) and not in_rw(c):
                lib_callers[c][0 if in_game(f) else 1].add(f)
    with open(os.path.join(OUT, "portcensus_libs.tsv"), "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        w.writerow(["va", "section", "name", "game_callers", "rw_callers"])
        for c, (g, r) in sorted(lib_callers.items(), key=lambda kv: (funcs[kv[0]]["section"], -len(kv[1][0]) - len(kv[1][1]))):
            w.writerow([f"0x{c:06X}", funcs[c]["section"], names.get(c, ""), len(g), len(r)])

    libdata = collections.defaultdict(set)
    for f in users:
        for t, sec in drefs.get(f, ()):
            if sec in ("D3D", "XGRPH", "DSOUND") and t not in funcs:
                libdata[(t, sec)].add(f)
    with open(os.path.join(OUT, "portcensus_libdata.tsv"), "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        w.writerow(["va", "section", "name", "funcs"])
        for (t, sec), fs in sorted(libdata.items(), key=lambda kv: -len(kv[1])):
            w.writerow([f"0x{t:06X}", sec, symdata.get(t, ""), len(fs)])

    # summary
    n_rw = len(rw_funcs)
    b_rw = sum(int(funcs[v]["size"]) for v in rw_funcs)
    r_rw = [v for v in rw_funcs if v in reached]
    b_r = sum(int(funcs[v]["size"]) for v in r_rw)
    via = collections.Counter(reached[v][1] for v in r_rw)
    direct = sum(1 for v in r_rw if reached[v][0] == 1)
    print(f"RenderWare: {len(r_rw)} of {n_rw} functions reached ({b_r} of {b_rw} bytes); "
          f"{direct} called or referenced straight from game code; via {dict(via)}")
    print("by file (reached funcs / bytes, of total):")
    for k, e in sorted(per_file.items(), key=lambda kv: -kv[1][3])[:40]:
        print(f"  {e[2]:4d}/{e[0]:<4d} {e[3]:7d}/{e[1]:<7d} {k}")
    sec = collections.Counter(funcs[c]["section"] for c in lib_callers)
    print(f"library functions called: {len(lib_callers)} by section {dict(sec)}")
    print(f"D3D/XGRPH/DSOUND data objects read directly: {len(libdata)}")


if __name__ == "__main__":
    sys.exit(main())

"""Which addresses still move in a final link: every operand of the functions that are equal except for relocated operands, game against ours,
grouped by what it points at (q12x). No link; ~40 s.

usage: python tools/finalops.py DIR [--va 0x.. ..] [--top 40] [--kind code|data] [-v]
           DIR   a finished tools/finallink.py directory (tools/finaldiff.py must have run: finaldiff_funcs.csv)
           --va  the moved operands of these functions
           -v    every target (default: the first --top of each table)

Tables: 1. moved operands by region of the image (section, library or blob) and distance (ours - the game's): functions that have one, functions
in which nothing else moves; 2. by target. Files: DIR/finalops.tsv, one row per (function, game's target, our target), with the instruction.
"""
import argparse
import bisect
import collections
import csv
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import finaldiff  # noqa: E402
import finallink  # noqa: E402
import harness  # noqa: E402
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

TEXT = [(0x11000, "game"), (0x1CF060, "after game"), (0x1CF537, "xapilib"), (0x1D6AD1, "dsound .text"), (0x1D7036, "RenderWare"), (0x20F9AE, "xonlines .text"),
        (0x210710, "EA SDK"), (0x2276F0, "xvoice codec"), (0x241FE0, "XHV"), (0x243215, "libcmt"), (0x24D1CF, "libc"),
        (0x24D2D7, "xapilib 2"), (0x24D594, "RenderWare 2"), (0x24DAD2, "xvoice engine"), (0x257580, "start-up code"), (0x2CC200, None)]
DATA = [(0x36B7C0, "thunk table"), (0x36BA10, "library .rdata"), (0x383000, "const block"), (0x3AA000, "strings, vtables"), (0x3B1684, "float pool"),
        (0x3B2360, "library .data"), (0x3C7DC0, ".data"), (0x41A7AC, ".bss"), (0x755F48, ".bss, D3D"), (0x76B940, None)]


class Final:
    """A finished final link next to the original: symbols, function pairs, operand pairs."""

    def __init__(self, d):
        self.d = d
        self.o, self.n = Xbe(repo_paths.orig("default.xbe")), Xbe(os.path.join(d, "default.retail.xbe"))
        _b, pes = finaldiff.pe_sections(os.path.join(d, "default.exe"))
        self.sn = {s["name"]: s for s in self.n.sections}
        self.delta = self.sn[".text"]["va"] - dict(pes)[".text"]
        # each PE section moves by its own amount in the XBE
        shifts = sorted((va, self.sn[n]["va"] - va) for n, va in pes if n in self.sn)
        self.syms = []
        for v, s, f, ob in finaldiff.read_map(os.path.join(d, "default.map"), 0):
            i = bisect.bisect_right(shifts, (v, 1 << 60)) - 1
            self.syms.append((v + (shifts[i][1] if i >= 0 else self.delta), s, f, ob))
        self.syms.sort(key=lambda t: t[0])
        self.starts = [t[0] for t in self.syms]
        self.addr = {}
        for v, s, _f, _ob in self.syms:
            self.addr.setdefault(s, v)
        self.src_va = {int(r["va"], 16): r["symbol"] for r in csv.DictReader(open(os.path.join(d, "src_va.csv")))}
        self.ends = dict(finallink.game_functions())
        self.oimg = (self.o.base, self.o.base + self.o.hdr["size_image"])
        self.nimg = (self.n.base, self.n.base + self.n.hdr["size_image"])
        tlo, thi = self.sn[".text"]["va"], self.sn[".text"]["va"] + self.sn[".text"]["vsize"]
        gstart = {"_f_%08x" % va for va in self.ends}
        self.fstarts = sorted({v for v, s, f, ob in self.syms if f and tlo <= v < thi and
                               (not s.startswith("_f_") or s in gstart or not ob.startswith("g_"))} | {thi})

    def rows(self):
        return list(csv.DictReader(open(os.path.join(self.d, "finaldiff_funcs.csv"))))

    def insns(self, va):
        """(the game's instructions, ours), or None if we have no such function"""
        n = self.addr.get(self.src_va.get(va) or "_f_%08x" % va)
        if n is None:
            return None
        end = self.ends[va]
        nend = self.fstarts[bisect.bisect_right(self.fstarts, n)]
        return (harness.func_insns(harness.orig_code(self.o, va, end), va, end),
                harness.func_insns(self.n.read_va(n, max(nend - n, 1) + 0x40), n, nend))

    def pairs(self, va):
        """[(game's instruction, ours, the game's address, our address)] of every relocated operand"""
        two, out = self.insns(va), []
        if not two:
            return out
        o, n = two
        lim = (o[0].address, o[-1].address + o[-1].size, n[0].address, n[-1].address + n[-1].size)
        for x, y in zip(o, n):
            p = []
            harness.same(harness.text(x, *lim[:2]), harness.text(y, *lim[2:]), self.oimg, self.nimg, p)
            out += [(x, y, a, b) for a, b in p]
        return out

    def ours(self, va):
        """'symbol+0x..  object' of an address of our image"""
        i = bisect.bisect_right(self.starts, va) - 1
        if i < 0:
            return "?"
        while i and self.starts[i - 1] == self.starts[i]:
            i -= 1
        v, s, _f, ob = self.syms[i]
        return "%s%s [%s]" % (s, "+%#x" % (va - v) if va != v else "", ob)

    def section(self, xbe, va):
        return next((s["name"] for s in xbe.sections if s["va"] <= va < s["va"] + s["vsize"]), "?")

    def region(self, va):
        for table in (TEXT, DATA):
            if table[0][0] <= va < table[-1][0]:
                return next(n for (a, n), (b, _m) in zip(table, table[1:]) if a <= va < b)
        return self.section(self.o, va)


def names():
    out = {}
    for r in csv.DictReader(open(os.path.join(repo_paths.ROOT, "config", "symbols.csv"), encoding="utf-8", errors="replace")):
        try:
            out.setdefault(int(r["address"] if "address" in r else r["va"], 16), r["name"])
        except (KeyError, ValueError, TypeError):
            pass
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dir")
    ap.add_argument("--va", nargs="+")
    ap.add_argument("--top", type=int, default=40)
    ap.add_argument("--kind", choices=("code", "data"))
    ap.add_argument("-v", action="store_true")
    ap.add_argument("--out", help="the table (default DIR/finalops.tsv); name one for a directory that is not yours")
    a = ap.parse_args()
    F, named = Final(a.dir), names()
    todo = [int(v, 16) for v in a.va] if a.va else [int(r["va"], 16) for r in F.rows() if r["state"] == "masked-equal"]
    rows, funcs, silent = [], collections.defaultdict(set), []
    for va in todo:
        seen = set()
        for x, _y, g, u in F.pairs(va):
            if g == u or (g, u) in seen:
                continue
            seen.add((g, u))
            data = finaldiff.DATA_RANGE[0] <= g < finaldiff.DATA_RANGE[1]
            if a.kind and data != (a.kind == "data"):
                continue
            rows.append((va, x.address, "%s %s" % (x.mnemonic, x.op_str), g, u, F.region(g)))
            funcs[va].add((F.region(g), g, u))
        if not seen:
            silent.append(va)
    with open(a.out or os.path.join(a.dir, "finalops.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("function\tat\tinstruction\tgame\tours\tregion\tdistance\tgame_name\tour_symbol\n")
        for va, at, t, g, u, r in rows:
            fh.write("%#x\t%#x\t%s\t%#x\t%#x\t%s\t%+#x\t%s\t%s\n" % (va, at, t, g, u, r, u - g, named.get(g, ""), F.ours(u)))
    if a.va:
        for va, at, t, g, u, r in rows:
            print("%#x %#x  %-40s %#x -> %#x  %s  %s | %s" % (va, at, t, g, u, r, named.get(g, "?"), F.ours(u)))
        return
    print("%d functions, %d moved operands; %d without one (jump tables, padding): %s" % (
        len(todo), len(rows), len(silent), " ".join("%#x" % v for v in silent[:12])))
    for title, key in (("by region", lambda g, u, r: (r,)), ("by region and distance", lambda g, u, r: (r, "%+#x" % (u - g))),
                       ("by target", lambda g, u, r: (r, "%#x" % g, "%+#x" % (u - g), named.get(g, "?") + " | " + F.ours(u)))):
        have, only = collections.Counter(), collections.Counter()
        for va, s in funcs.items():
            ks = {key(g, u, r) for r, g, u in s}
            for k in ks:
                have[k] += 1
            if len(ks) == 1:
                only[next(iter(ks))] += 1
        print("\n%s (functions with one | functions with nothing else moved)" % title)
        lim = None if a.v or title == "by region" else a.top
        for k, c in have.most_common(lim):
            print("  %5d %5d  %s" % (c, only[k], "  ".join(k)))
        if lim and len(have) > lim:
            print("  .. %d more" % (len(have) - lim))


if __name__ == "__main__":
    main()

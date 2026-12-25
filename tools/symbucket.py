"""(k2x) Why a load pair follows the number of symbols in front of the TU modulo 64: the constant buckets of C2.Dll, read from the running
compiler, in the harness or in a whole-program link.

    python tools/symbucket.py 0x2AEA0 [--pads 0,20,41] [--src copy.cpp]      # harness link, N data symbols in front of the TU
    python tools/symbucket.py 0x2AEA0 0x5F4A0 --link build/relink/k2x_1       # the same function(s) in a whole-program link (its link.rsp)
      --vars N   only the first N variables (default 24)      --save F.json   keep the tables      --limit SEC

How the compiler does it (addresses for base 0x10700000; docs/research/ltcg-matching.md "k2x"):
 1. Every distinct constant of a function (integer, address of an object, float) is entered in one of 64 chains (0x10882050) and gets a live-range
    number in the order the function meets it (0x1077E132). The chain is (0x1077E10B): value & 63 for an integer, and for an address or a float
    literal the symbol's PROGRAM-WIDE number & 63: how many symbols the linker has read before it.
 2. Constants that save nothing are dropped by walking the chains 0..63 (0x1077FF3B), each number is pushed on a free list, last in first out.
 3. The variables then get their numbers in symbol order (0x1077FF3B, second half), popping that list, and fresh rising numbers when it is empty.
 4. Loads / reloads placed at one spot are emitted in the order of these numbers (t6x).
 So the order of two loads hangs on the position of the dropped constants' chains, and a symbol pad shifts all address and float chains together
 against the wrap at 64 and against the integers (fixed chains). Two addresses in ONE object share a chain and never exchange."""
import argparse
import json
import os
import shlex
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

CHAINS, ELEMS, DROP, NAME = 0x10882050, 0x108A79C0, 0x1077FF3B, 0x107855AF


def pops(consts):
    """free list after the drop walk: numbers of the dropped constants in push order (by chain; inside a chain the newest constant first)"""
    return [c["num"] for c in sorted((c for c in consts if c["drop"]), key=lambda c: (c["chain"], -c["num"]))]


def assign(consts, count, first_fresh):
    """live-range numbers of `count` variables' pieces: the free list popped from its end, then fresh ones"""
    st, out = pops(consts), []
    for _ in range(count):
        if st:
            out.append(st.pop())
        else:
            out.append(first_fresh)
            first_fresh += 1
    return out


def shifted(consts, k):
    """the same constants with k more symbols in front of the program"""
    return [dict(c, chain=(c["chain"] + k) & 63) if c["kind"] != "int" else c for c in consts]


def flips(consts, count, fresh, a, b):
    """for each pad 0..63: number of variable piece a < number of piece b"""
    out = []
    for k in range(64):
        v = assign(shifted(consts, k), count, fresh)
        out.append(v[a] < v[b])
    return out


def describe(D, op):
    k = D.rd(op + 8, 1)
    k = k[0] if k else 0
    v = D.u32(op + 0x18)
    if k == 3:
        s = D.u32(D.u32(v + 8))
        return dict(kind="addr", name=D.cstr(D.u32(s + 4))[:60], gnum=D.u32(s + 0x28), off=D.i32(v + 0x10))
    if k == 7:
        return dict(kind="int", name="%#x" % v, gnum=v, off=0)
    if k == 1:
        return dict(kind="sym", name="", gnum=D.u32(v + 0x1C), off=0)
    return dict(kind="k%d" % k, name=D.cstr(D.u32(v + 4))[:60], gnum=D.u32(v + 0x28), off=0)


def table(D, x):
    import c2dbg
    adr = lambda a: a - c2dbg.BASE + D.c2  # noqa: E731
    fn = D.u32(x.Esi)
    out = dict(func=D.cstr(D.u32(fn + 4)), gnum=D.u32(fn + 0x28), consts=[], vars=[], fresh=D.g32(0x10882154))
    for c in range(64):
        n, pos = D.u32(adr(CHAINS + 4 * c)), 0
        while n:
            w = D.u32(n + 4)
            r = D.u32(w + 0x34)
            lst = D.u32(r + 0xC)
            web = D.u32(lst) if lst else 0
            web = web if D.rd(web + 4, 1) == b"\x02" else D.u32(lst + 4) if D.rd(D.u32(lst + 4) + 4, 1) == b"\x02" else lst
            e = describe(D, D.u32(w + 0x28))
            e.update(chain=c, pos=pos, num=D.u32(web + 0x1C), drop=D.i32(r + 0x14) < 1, saving=D.i32(r + 0x14))
            out["consts"].append(e)
            n, pos = D.u32(n), pos + 1
    seg = D.g32(ELEMS)
    while seg:
        e, end = seg + 0xC, D.u32(seg + 4)
        while e < end:
            r = D.u32(e + 0x34)
            if D.rd(e + 4, 1) != b"\x10" and r:
                p, n = D.u32(r + 0xC), 0
                while p:
                    p, n = D.u32(p), n + 1
                op, nm = D.u32(e + 0x28), ""
                if D.u32(e):
                    nm = D.cstr(D.u32(D.u32(e) + 4))[:40]
                out["vars"].append(dict(sym=D.u32(e + 0x1C), kind=D.rd(e + 4, 1)[0], name=nm, pieces=n, op=op))
            e += 0x60
        seg = D.u32(seg)
    return out


def run(cmd, names, limit=200, bump=True):
    """{name: table} of the functions whose decorated name contains one of `names`"""
    import c2dbg
    import xdk

    class Dbg(c2dbg.Debugger):
        def _start(self, entry, bps):
            if bump:
                return super()._start(entry, bps)

            def plain(d, _):
                self.delbp(entry)
                for v, f in bps.items():
                    self.addbp(v, f)
            return plain
    got, left = {}, set(names)

    def drop(D, x):
        nm = D.cstr(D.u32(D.u32(x.Esi) + 4))
        for n in list(left):
            if n in nm:
                got[n] = table(D, x)
                left.discard(n)
                if not left:
                    D.delbp(DROP)
    D = Dbg(cmd, xdk.env(), limit=limit)
    D.run({DROP: drop})
    return got


def show(t, nvars):
    print("== %s  (symbol %d of the program, & 63 = %d)" % (t["func"][:80], t["gnum"], t["gnum"] & 63))
    print("   chain  number  dropped  constant")
    for c in t["consts"]:
        print("   %5d  %6d  %-7s  %-5s %s%s  [%d]" % (c["chain"], c["num"], "yes" if c["drop"] else "", c["kind"], c["name"],
                                                     "+%#x" % c["off"] if c["off"] else "", c["gnum"]))
    tot = sum(v["pieces"] for v in t["vars"])
    nums = assign(t["consts"], tot, t["fresh"])
    i = 0
    print("   variables in number order of their symbols -> live-range numbers")
    for v in t["vars"][:nvars]:
        print("   #%-4x %-40s %s" % (v["sym"], v["name"], " ".join(map(str, nums[i:i + v["pieces"]]))))
        i += v["pieces"]


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("va", nargs="+")
    a.add_argument("--pads", default="0")
    a.add_argument("--src")
    a.add_argument("--link")
    a.add_argument("--sym", action="append", help="part of the decorated name (instead of the annotation's)")
    a.add_argument("--vars", type=int, default=24)
    a.add_argument("--limit", type=int, default=220)
    a.add_argument("--save")
    a = a.parse_args()
    import harness
    import linkpad
    import slotorder
    import tsweep
    import xdk
    os.environ.setdefault("B3_TRACE_OUT", "build/symbucket")
    res = {}
    if a.link:
        names = list(a.sym or [])
        for va in () if a.sym else a.va:
            v = int(va, 16)
            n = [n for q, n in harness.find_targets([tsweep.find_tu("0x%x" % v)]) if int(q, 16) == v][0].split("(")[0].split()[-1]
            names.append(n if n[0] in "?_" else "?" + "@".join(reversed(n.split("::"))) + "@")
        out = os.path.abspath("build/symbucket/link")
        os.makedirs(out, exist_ok=True)
        cmd = [xdk.TOOLS["link"], "/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/OPT:NOREF", "/OPT:ICF", "/LTCG", "/FORCE:UNRESOLVED",
               "/FORCE:MULTIPLE", "/MAP:" + out + "/t.map", "/OUT:" + out + "/t.dll", "@" + os.path.abspath(os.path.join(a.link, "link.rsp"))]
        for n, t in run(cmd, names, a.limit, bump=False).items():
            res[n] = t
            show(t, a.vars)
    else:
        for va in a.va:
            cmd, name, d = slotorder.build(int(va, 16), a.src, None)
            for p in map(int, a.pads.split(",")):
                c = list(cmd)
                if p:
                    o = linkpad.build(os.path.join(d, "p%d" % p), p, shlex.split(tsweep.FLAGS), xdk.run)
                    i = next(i for i, q in enumerate(c) if q.endswith(".obj"))
                    c[i:i] = [o]
                for n, t in run(c, [(a.sym or [name])[0]], a.limit).items():
                    print("pad", p)
                    show(t, a.vars)
                    res["%s@%d" % (n, p)] = t
    if a.save:
        json.dump(res, open(a.save, "w"))
    return 0 if res else 1


if __name__ == "__main__":
    sys.exit(main())

"""opsort.py TU SYM [--dir D] [--all]                 the operand order decisions of one function that hang on symbol NUMBERS (m53x)
opsort.py TU SYM --force LINE:OP:N[,..] --va 0x..   proof: these decisions the other way round, everything else untouched, then the score
opsort.py TU SYM --scan --va 0x.. [--only 0-9,14] [--time 200] [--obj FORM.obj]   (m58x) every decision turned alone, one link each, then all that help together

TU = path under src/ without .cpp, SYM = part of the mangled name, D = a harness folder with case.obj .. and support.lib (default: the TU's last harness build).
VC 7.1 sorts the operands of sums (op 278) and products (op 27a) by key, larger first (ltcg-matching.md "t1x", "m45x", "m53x"):
  named value or component v#N: N * 20h;  temporary t#N: N * 40h;  both mod 10000h
  load through a temporary t#N: (N mod 4) * 4000h + 8;  through a named pointer v#N: (N mod 8) * 2000h + 8 + displacement
So a load against a named component turns when the POINTER's number changes by 1 to 3, or the component's by hundreds (what dead locals do).
List: line (from the function's first line), op, winner first, with key and class. --all: every pass, not only the last sort of each pair.
--force raises the key of the operand with symbol number N (hex) in every sort at LINE (hex) and OP (hex), as another number would. Score 0 = all statements are
right and only these numbers are left (0x5CA10: 60 -> 0 with two decisions). A measuring tool: it changes no file and gives no source form.
--scan answers "which decisions does the game have the other way round". --obj puts the object of another form of the TU in the place of the harness's: run it on
several PLAIN forms and choose the form by its best forced score, not by its score (0x1A7910: 39 with no useful turn, a plain form at 109 with one turn to 0).
Links under the debugger with tools/c2dbg.py, 5 to 30 s a run; needs 1.8 GB free. Tests: tools/test_opsort.py."""
import argparse
import os
import shutil
import struct
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

START, DONE, SORT, SORTED = 0x107765BC, 0x107855AF, 0x1076A2F3, 0x1075CD0C
CURSYM = 0x108819BC                     # C2 data: the symbol of the function that START begins (m58x)


def ptr(a):
    return 0x60000000 <= a < 0x70000000


def words(D, a, n):
    return struct.unpack("<%dI" % n, D.rd(a, 4 * n))


def operand(D, a, deep=1):
    """(key, text, [symbol numbers])"""
    w = words(D, a, 14)
    if w[1] == 0x24B:
        return w[4], "imm %x" % w[6], []
    if w[1] in (0x24F, 0x250, 0x251, 0x24A, 0x24C) and ptr(w[6]):
        s = words(D, w[6], 8)
        k = s[1] & 0xFF
        name = D.cstr(D.u32(s[0] + 4), 40) if s[0] and k != 3 else ""
        return w[4], {3: "t", 0x10: "t", 4: "v"}.get(k, "g") + "#%x" % s[7] + (name and "(%s)" % name), [s[7]]
    if w[1] == 0x252:
        _, t, n = operand(D, w[13], 1) if ptr(w[13]) else (0, "-", [])
        return w[4], "[%s%+d]" % (t, w[12] - (w[12] >> 31 << 32)), n
    r, o = [], w[10]
    while deep and ptr(o) and len(r) < 4:
        r.append(operand(D, o, deep - 1))
        o = D.u32(o)
    return w[4], "op%x{%s}" % (w[1], ", ".join(x[1] for x in r)), [n for x in r for n in x[2]]


def chain(D, a):
    r = []
    while ptr(a) and len(r) < 8:
        r.append(a)
        a = D.u32(a)
    return r


def last_sorts(events):
    """events (line, op, [(key, text, numbers), ..]) -> the last sort of every pair of operands, in order"""
    last = {}
    for i, (line, op, r) in enumerate(events):
        if len(r) > 1:
            last[(line, op, tuple(sorted(x[1] for x in r)))] = i
    return [events[i] for i in sorted(last.values())]


def by_number(ev):
    """does the order hang on a hash? (height and size of the first two keys are equal, both have a symbol)"""
    a, b = ev[2][0], ev[2][1]
    return a[0] >> 16 == b[0] >> 16 and bool(a[2]) and bool(b[2])


def pairs(events):
    """neighbours of a sorted list that hang on numbers -> [(line, op, number behind, number in front)]"""
    r = []
    for line, op, q in last_sorts(events):
        for x, y in zip(q, q[1:]):
            if by_number((line, op, [x, y])) and x[2][0] != y[2][0] and (line, op, y[2][0], x[2][0]) not in r:
                r.append((line, op, y[2][0], x[2][0]))
    return r


def turned(q, turns, line, op):
    """sorted operands [(key, text, numbers)] -> their order (indices) with (line, op, A, B) = A in front of B, None when no turn applies"""
    ix, ch = list(range(len(q))), False
    for tl, to, a, b in turns:
        i = next((k for k in ix if a in q[k][2]), None)
        j = next((k for k in ix if b in q[k][2] and k != i), None)
        if (tl, to) == (line, op) and i is not None and j is not None and ix.index(i) > ix.index(j):
            ix.insert(ix.index(j), ix.pop(ix.index(i)))
            ch = True
    return ix if ch else None


def indices(s, n):
    """'0-3,7' -> [0, 1, 2, 3, 7]; '' -> all n"""
    r = []
    for x in filter(None, s.split(",")):
        a, _, b = x.partition("-")
        r += range(int(a), int(b or a) + 1)
    return [i for i in r if i < n] if s else list(range(n))


class only(dict):
    """breakpoints that set `bps` while the first function with `sym` in its name is compiled and take everything away behind it, so the
    link costs its normal time (m62x: watching the sorts of all functions took 0x34130's link over the time limit). hit: was it met?"""

    def __init__(s, sym, bps):
        dict.__init__(s, {START: s.start})
        s.sym, s.bps, s.hit, s.on = sym, bps, False, False

    def start(s, D, x):
        q = D.g32(CURSYM)
        if s.on:
            s.done(D, x)
        elif not s.hit and ptr(q) and s.sym in D.cstr(D.u32(q + 4), 200):
            s.hit = s.on = True
            D.addbp(DONE, s.done)
            for p, f in s.bps.items():
                D.addbp(p, f)

    def done(s, D, x):
        if s.on:
            s.on = False
            for p in (DONE, START, *s.bps):
                D.delbp(p)


def recorder(ev):
    """a handler for SORTED: appends (line, op, [operand, ..]) to ev"""
    def record(D, x):
        w = words(D, x.Edi, 11)
        ev.append((w[5] & 0xFFFF, w[1], [operand(D, o) for o in chain(D, w[10])]))
    return record


def scan(a, objs, sup, lf, out, tuscore):
    """--scan: every decision turned alone, then the ones that help together"""
    va, t0 = int(a.va, 16), time.time()

    def run(turns, ev=None):
        def turn(D, x):
            if not ptr(x.Edi) or not ptr(x.Eax):
                return
            w = words(D, x.Edi, 6)
            L = sorted(((operand(D, o), o) for o in chain(D, x.Eax)), key=lambda t: -t[0][0])
            ix = turned([q for q, _ in L], turns, w[5] & 0xFFFF, w[1])
            for n, i in enumerate(ix or []):
                D.wr(L[i][1] + 0x10, struct.pack("<I", max(q[0] for q, _ in L) & 0xFFFF0000 | 0xFFFF - n))
        link(objs, sup, lf, out, only(a.sym, {SORT: turn} if ev is None else {SORTED: recorder(ev)}))
        return dict((v, s) for v, s, _ in tuscore.scores(a.tu, out))[va]
    ev = []
    base, P, good = run([], ev), pairs(ev), []
    print("base %s, %d decisions" % (base, len(P)))
    for i in indices(a.only, len(P)):
        if time.time() - t0 > a.time:
            print("time: go on with --only %d-%d" % (i, len(P) - 1))
            break
        s = run([P[i]])
        good += [i] if s < base else []
        print("%3d  l%x:%x  %x in front of %x -> %s" % (i, *P[i], s), flush=True)
    if len(good) > 1:
        print("together", good, "->", run([P[i] for i in good]))


def link(objs, sup, lf, out, bps):
    import c2dbg
    import xdk
    os.makedirs(out, exist_ok=True)
    cmd = [xdk.TOOLS["link"], "/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/OPT:REF", "/LTCG", "/MAP:%s/case.map" % out, "/OUT:%s/case.dll" % out, *lf, *objs, sup]
    if c2dbg.Debugger(cmd, xdk.env(), limit=170).run(bps):
        raise SystemExit("the link failed")
    if isinstance(bps, only) and not bps.hit:
        raise SystemExit("no function with %r in its name" % bps.sym)


def main():
    import harness
    import tsweep
    import tuscore
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("tu")
    p.add_argument("sym")
    p.add_argument("--dir")
    p.add_argument("--va")
    p.add_argument("--force", default="")
    p.add_argument("--all", action="store_true")
    p.add_argument("--scan", action="store_true")
    p.add_argument("--only", default="")
    p.add_argument("--time", type=float, default=200)
    p.add_argument("--obj")
    a = p.parse_args()
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace("\\", "/")
    os.chdir(root)
    d = (a.dir or tuscore.default_dir(a.tu)).replace("\\", "/")
    objs = [x for x in [d + "/case.obj"] + ["%s/case%d.obj" % (d, i) for i in range(1, 40)] if os.path.exists(x)]
    if a.obj:                               # the TU is the second file of a driver-first build
        objs[1 if "/harness__" in d else 0] = a.obj
    lf = harness.link_flags(tsweep.tu_cases("src/%s.cpp" % a.tu)[1])
    out = "build/opsort/%d" % os.getpid()   # one folder per run: two runs in one folder break each other's link
    try:
        work(a, objs, d + "/support.lib", lf, out, tuscore)
    finally:
        shutil.rmtree(out, ignore_errors=True)


def work(a, objs, sup, lf, out, tuscore):
    if a.scan:
        return scan(a, objs, sup, lf, out, tuscore)
    ev = []
    link(objs, sup, lf, out, only(a.sym, {SORTED: recorder(ev)}))
    if not a.force:
        for line, op, r in ev if a.all else last_sorts(ev):
            if a.all or by_number((line, op, r)):
                print("l%-3x op%x  %s" % (line, op, "  >  ".join("%08x %s" % (k, t) for k, t, _ in r)))
        return
    want = {tuple(int(q, 16) for q in x.split(":")) for x in a.force.split(",")}
    before = {v: s for v, s, _ in tuscore.scores(a.tu, out)}
    count = [0]

    def raise_key(D, x):
        if not ptr(x.Edi):
            return
        w = words(D, x.Edi, 11)
        if not any(k[:2] == (w[5] & 0xFFFF, w[1]) for k in want):
            return
        L = chain(D, x.Eax)
        q = [operand(D, o) for o in L]
        for i, o in enumerate(L):
            if len(q) == 2 and len(q[i][2]) == 1 and (w[5] & 0xFFFF, w[1], q[i][2][0]) in want:
                o2 = q[1 - i][0]
                if q[i][0] < o2 and q[i][0] >> 16 == o2 >> 16:
                    D.wr(o + 0x10, struct.pack("<I", o2 | 0xFFFF))
                    count[0] += 1
    link(objs, sup, lf, out, only(a.sym, {SORT: raise_key}))
    now = {v: s for v, s, _ in tuscore.scores(a.tu, out)}
    va = int(a.va, 16) if a.va else None
    print("%d keys raised" % count[0])
    for v in now:
        if v == va or now[v] != before.get(v):
            print("%#x: %s -> %s" % (v, before.get(v), now[v]))


if __name__ == "__main__":
    main()

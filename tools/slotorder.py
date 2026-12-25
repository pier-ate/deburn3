"""(s1x) The order of STACK SLOTS as C2.Dll 13.10.3077 makes it: traced from the running compiler, and a model that reproduces it.

    python tools/slotorder.py 0x12B390                       # build the function's TU + driver in build/slotorder/, trace it
    python tools/slotorder.py 0x12B390 --src build/x/copy.cpp    # a scratch copy in place of the TU
    python tools/slotorder.py --case build/x/toy.cpp --sym F000  # a one-file case (HarnessEntry exported)
      --refs        source line (relative to the function) and tuple opcode of every counted reference
      --conflicts   which objects of equal size are live at the same time
      --save F.json keep the trace;  --load F.json print / check a saved one
      --what "a+1,b-1,drop c,swap a b,merge a b"   the model's order after changed counts (a, b = the object numbers printed)
    exit code 1 if the model disagrees with the compiler.

How the compiler does it (C2.Dll addresses for its base 0x10700000; docs/research/ltcg-matching.md "s1x"):
 1. 0x10785D05 walks the function's final instruction tuples in code order, the sources of each, then its destination. Every
    operand that names a memory symbol (load, store, address) adds 1 to the symbol's count (0x10788642). Loops do not weigh.
 2. The same routine keeps ONE LIST ordered by size (small first), then count (high first). An object moves up when its count
    grows, but only past strictly smaller counts: with equal counts the one that reached the count FIRST stands first.
 3. 0x10790AD6 makes slots from the list, in list order: an object goes into the LAST slot made so far that it does not
    conflict with (lifetimes) and that is at least half its size, else into a new slot. A slot's count is the SUM of its
    objects'. (Home slots of stack parameters come first; an ESP frame of 0x70 bytes or more does not use them.)
 4. Only if all slots together are bigger than 0x80 bytes: a quicksort (0x107AE0C4, middle element as pivot, not stable) by
    count * 1000 / size (integer division), high first. Smaller frames keep the list order.
 5. ESP frame: the last slot gets the highest address, the first one the lowest. EBP frame: the other way round.
So among slots of equal density the result depends on the NUMBER of slots and on their list order, both exact in the model.
Checked against the compiler on 20 functions (4 to 106 slots, all ESP frames); the EBP order is read from the code only.
What counts without a trace in the final code: equal tails are merged AFTER this step, so a reference in both copies counts
twice (0x54700); a memory-form __asm block counts 2 for every address-taken object still in scope at it (0x12B390).
Backwards: see which slots stand in another order, then try --what, and ask which objects could be one struct or two."""
import argparse
import collections
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

SORT_ABOVE = 0x80


# ---------------------------------------------------------------- the model
def tdiv(a, b):
    q = abs(a) // abs(b)
    return q if (a < 0) == (b < 0) else -q


def density(count, size):
    """`count * 1000 / size` in 32-bit signed arithmetic"""
    v = (count * 1000) & 0xFFFFFFFF
    return tdiv(v - (1 << 32) if v >> 31 else v, size)


def quicksort(a, key):
    """0x107AE0C4: Kernighan & Ritchie's quicksort (middle element to the front), high keys first"""
    def rec(lo, hi):
        while lo < hi:
            m = (lo + hi) // 2
            a[lo], a[m] = a[m], a[lo]
            last = lo
            for i in range(lo + 1, hi + 1):
                if key(a[i]) > key(a[lo]):
                    last += 1
                    a[last], a[i] = a[i], a[last]
            a[lo], a[last] = a[last], a[lo]
            rec(lo, last - 1)
            lo = last + 1
    rec(0, len(a) - 1)
    return a


def list_order(refs, size):
    """[(symbol, increment)] in code order -> (list of symbols, counts): 0x10788642"""
    lst, cnt = [], {}
    for s, inc in refs:
        if s not in cnt:
            cnt[s] = inc
            i = len(lst)
            for j, t in enumerate(lst):
                if size[t] > size[s]:
                    i = j
                    break
            lst.insert(i, s)
            continue
        cnt[s] += inc
        i = j = lst.index(s)
        while j and size[lst[j - 1]] == size[s] and cnt[lst[j - 1]] < cnt[s]:
            j -= 1
        if j != i:
            lst.insert(j, lst.pop(i))
    return lst, cnt


def up4(n):
    return (n + 3) & ~3


def colour(lst, cnt, size, align, conflict, first=()):
    """0x10791426: slots [{syms, size, count, align}] behind the parameter slots `first`"""
    out = [dict(r, syms=list(r["syms"])) for r in first]
    n0, total = len(out), 0
    for s in lst:
        for r in reversed(out[n0:]):
            if size[s] <= 2 * r["size"] and not any(t in conflict.get(s, ()) or s in conflict.get(t, ()) for t in r["syms"]):
                r["syms"].append(s)
                r["count"] += cnt[s]
                if size[s] > r["size"]:
                    total += up4(size[s]) - r["size"]
                    r["size"] = size[s]
                r["align"] = max(r["align"], align[s])
                break
        else:
            out.append(dict(syms=[s], size=size[s], count=cnt[s], align=align[s]))
            total += up4(size[s])
    return out[n0:], total


def layout(slots, start, ebp=False):
    """0x1077479D: offsets below the frame top, in the order the slots are taken"""
    cur, off = start, {}
    for i in (range(len(slots)) if ebp else range(len(slots) - 1, -1, -1)):
        r = slots[i]
        n, a = r["size"], r["align"]
        if a:
            n = (n + a - 1) & -a
        cur -= n
        if n == 2 and a > 1:
            cur &= -2
        elif n != 1:
            cur &= -(a or 4)
        off[i] = cur
    return [off[i] for i in range(len(slots))]


def model(t):
    """trace dict -> (slots in final order, offsets, list, counts)"""
    size = {s: v["size"] for s, v in t["syms"].items()}
    align = {s: v["align"] for s, v in t["syms"].items()}
    refs = [(s, n) for s, n, *_ in t["refs"]]
    lst, cnt = list_order(refs, size)
    pars = [s for s in lst if t["syms"][s]["kind"] == 5]
    lst = [s for s in lst if s not in pars]
    conf = {s: set(v) for s, v in t["conflict"].items()}
    homes, rest = [dict(syms=[p], size=size[p], count=cnt[p]) for p in pars], []
    if pars and t.get("home"):
        for s in lst:                                   # stack parameters' home slots take what fits
            for r in homes:
                if size[s] <= r["size"] and not any(q in conf.get(s, ()) or s in conf.get(q, ()) for q in r["syms"]):
                    r["syms"].append(s)
                    break
            else:
                rest.append(s)
        slots, total = colour(rest, cnt, size, align, conf)
        if len(rest) < len(lst) and total >= 0x70 and not t["ebp"]:
            homes, rest = [], lst
            slots, total = colour(lst, cnt, size, align, conf)
    else:
        slots, total = colour(lst, cnt, size, align, conf)
    if total > SORT_ABOVE:
        quicksort(slots, lambda r: density(r["count"], r["size"]))
    return slots, layout(slots, t["start"], t["ebp"]), lst, cnt, total


# ---------------------------------------------------------------- the trace
def bits(d, p):
    out, n = set(), d.u32(p)
    while n:
        b, m = d.u32(n), d.u32(n + 8)
        out |= {b + i for i in range(32) if m >> i & 1}
        n = d.u32(n + 4)
    return out


def trace(cmd, want, limit=170):
    """run the link command under the debugger; {} if the function `want` (substring of the decorated name) never comes"""
    import c2dbg
    import xdk
    got, cur = {}, {}

    def begin(d, x):
        name = d.cstr(d.u32(d.u32(x.Eax) + 4))
        cur.clear()
        for a in (0x10788642, 0x10790DA4, 0x10790E62, 0x10790F31):
            d.delbp(a)
        if want in name and not got:
            cur.update(name=name, refs=[], syms={}, off={}, base=d.u32(x.Eax + 0x38))
            for a in (0x10788642, 0x10790DA4, 0x10790E62, 0x10790F31):
                d.addbp(a)

    def ref(d, x):
        s = x.Edx
        if d.u32(s) and d.u32(s) == d.g32(0x108A9220) or d.rd(s + 6, 1)[0] & 0x40:
            return
        q = "%x" % s
        if q not in cur["syms"]:
            cur["syms"][q] = dict(size=d.i32(s + 0x20), align=1 << (d.rd(s + 0x2C, 1)[0] - 1 & 31), kind=d.rd(s + 4, 1)[0], no=d.u32(s + 0x1C),
                                  user=bool(d.u32(s)))
        t = x.Edi
        cur["refs"].append((q, x.Ebx, d.u32(t + 0x14) & 0xFFFF, d.u32(t + 4), t))

    def recs(d):
        a, n = d.g32(0x108A7890), d.g32(0x108A788C)
        tab = d.g32(0x108A7898)
        out = []
        for i in range(n):
            r = a + 0x1C * i
            out.append(dict(syms=["%x" % d.u32(tab + 4 * j) for j in sorted(bits(d, d.u32(r)))], size=d.i32(r + 8), count=d.i32(r + 12), align=d.u32(r + 20)))
        return out

    def before(d, x):
        sp = x.Esp
        cur["ebp"] = bool(d.u32(sp + 0x24))
        cur["total"] = d.u32(sp + 0x1C)
        cur["before"] = recs(d)
        cur["start"] = d.i32(0x108A9218 - c2dbg.BASE + d.c2)
        n, tab, cf = d.g32(0x108A78A0), d.g32(0x108A7898), d.g32(0x108A7894)
        ids = ["%x" % d.u32(tab + 4 * i) for i in range(n)]
        cur["conflict"] = {ids[i]: sorted(ids[j] for j in bits(d, d.u32(cf + 4 * i)) if j < n) for i in range(n)}
        cur["home"] = any(len(r["syms"]) > 1 for r in cur["before"] if any(cur["syms"].get(s, {}).get("kind") == 5 for s in r["syms"]))

    def put(d, x):
        cur["off"][x.Esi // 0x1C if x.Esi < 0x80000000 else 0] = c2dbg.struct.unpack("<i", c2dbg.struct.pack("<I", x.Ebx))[0]

    def end(d, x):
        cur["after"] = recs(d)
        cur["offsets"] = [cur["off"].get(i) for i in range(len(cur["after"]))]
        got.update(cur)

    dbg = c2dbg.Debugger(cmd, xdk.env(), limit=limit)
    ALL = {0x107855AF: begin, 0x10788642: ref, 0x10790DA4: before, 0x10790E62: put, 0x10790F31: end}
    dbg.run(ALL)
    got.pop("off", None)
    return got


def build(va=None, src=None, case=None, out="build/slotorder"):
    """compile (into build/slotorder/) and return (link command, name part of the symbol)"""
    import harness
    import tsweep
    import xdk
    os.chdir(tsweep.ROOT)
    F = tsweep.FLAGS
    out = os.environ.get("B3_TRACE_OUT", out)               # t6x: two runs on one TU must not share a folder (C1083 "Invalid argument")
    if case:
        d = f"{out}/case_" + os.path.splitext(os.path.basename(case))[0]
        cases, objs, name, extra = [case], [], None, []
        os.makedirs(d, exist_ok=True)
        objs = [harness.compile_obj(case, F, d + "/c0.obj")]
    else:
        tu = tsweep.find_tu("0x%x" % va)
        rel, cases = tsweep.tu_cases(tu)
        d = f"{out}/" + rel.replace("/", "__") + ("" if not src else "__" + os.path.splitext(os.path.basename(src))[0])
        os.makedirs(d, exist_ok=True)
        text = open(tu, encoding="utf-8", errors="replace").read()
        name = [n for v, n in harness.find_targets([tu]) if int(v, 16) == va][0]
        name = name.split("(")[0].split()[-1]
        if name[0] not in "?_":
            name = "?" + "@".join(reversed(name.split("::"))) + "@"
        objs = [harness.compile_obj(src if src and i == 0 else c, F.replace("/GL", "") if ".nogl." in c else F, f"{d}/c{i}.obj",
                                    extra_includes=(os.path.dirname(c),)) for i, c in enumerate(cases)]
        if any("// HARNESS-ORDER: drv-first" in open(c, encoding="utf-8", errors="replace").read() for c in cases[1:]):
            objs[:2] = objs[1::-1]
        extra = harness.link_flags(cases)
    sup = harness.build_support(d)
    dll, mapf = harness.link_dll(objs, sup, F, d, extra)
    return [xdk.TOOLS["link"], "/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/OPT:REF", "/LTCG", f"/MAP:{d}/t.map", f"/OUT:{d}/t.dll", *extra, *objs, sup], name, d


# ---------------------------------------------------------------- output
def numbers(t):
    """object numbers: order of the first reference"""
    n = {}
    for s, *_ in t["refs"]:
        n.setdefault(s, len(n))
    return n


def check(t):
    slots, off, lst, cnt, total = model(t)
    real = [r for r in t["after"] if not any(t["syms"].get(s, {}).get("kind") == 5 for s in r["syms"])]
    roff = [o for r, o in zip(t["after"], t["offsets"]) if r in real]
    a = [(sorted(r["syms"]), r["size"], r["count"]) for r in slots]
    b = [(sorted(r["syms"]), r["size"], r["count"]) for r in real]
    return a == b, off == roff, total, sum(x == y for x, y in zip(a, b)), len(b)


def show(t, refs=False, conflicts=False):
    n = numbers(t)
    lines = collections.defaultdict(list)
    for s, inc, line, op, *_ in t["refs"]:
        lines[s].append((line, op))
    low = min([o for o in t["offsets"] if o is not None] or [0]) & -4
    print("%s: %d objects, %d slots, %#x bytes%s, %s frame" % (t["name"][:90], len(n), len(t["after"]), t["total"],
          " (sorted)" if t["total"] > SORT_ABOVE else " (not sorted)", "EBP" if t["ebp"] else "ESP"))
    print("  offset  size  count  density  objects (number:count, + user variable)")
    for r, o in sorted(zip(t["after"], t["offsets"]), key=lambda v: (v[1] is None, v[1])):
        print("  %6s %5x %6d %8d  %s" % ("-" if o is None else "%x" % (o - low), r["size"], r["count"], density(r["count"], r["size"]),
              " ".join("%d:%d%s" % (n[s], len(lines[s]), "+" if t["syms"][s]["user"] else "") if s in n else "?" for s in sorted(r["syms"], key=lambda s: n.get(s, 1e9)))))
    if refs:
        for s in sorted(n, key=n.get):
            print("  %3d size %x lines %s" % (n[s], t["syms"][s]["size"], " ".join("%d/%x" % (a, b) for a, b in lines[s])))
    if conflicts:
        for s in sorted(n, key=n.get):
            print("  %3d lives with %s" % (n[s], " ".join(str(v) for v in sorted(n[q] for q in t["conflict"].get(s, ()) if q in n))))


def what(t, spec):
    """the trace after changes of single counts"""
    n = {v: k for k, v in numbers(t).items()}
    t = json.loads(json.dumps(t))
    R = t["refs"]
    for w in spec.split(","):
        p = w.split()
        if p[0] == "drop":
            R[:] = [r for r in R if r[0] != n[int(p[1])]]
        elif p[0] == "swap":
            a, b = n[int(p[1])], n[int(p[2])]
            R[:] = [[{a: b, b: a}.get(r[0], r[0]), *r[1:]] for r in R]
        elif p[0] == "merge":
            a, b = n[int(p[1])], n[int(p[2])]
            R[:] = [[a if r[0] == b else r[0], *r[1:]] for r in R]
        elif "+" in w:
            a, c = w.split("+")
            i = max(i for i, r in enumerate(R) if r[0] == n[int(a)])
            R[i + 1:i + 1] = [R[i]] * int(c)
        elif "-" in w:
            a, c = w.split("-")
            for _ in range(int(c)):
                R.pop(max(i for i, r in enumerate(R) if r[0] == n[int(a)]))
    return t


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("va", nargs="?")
    for o in ("--src", "--case", "--sym", "--save", "--load", "--what"):
        ap.add_argument(o)
    ap.add_argument("--refs", action="store_true")
    ap.add_argument("--conflicts", action="store_true")
    a = ap.parse_args(argv)
    if a.load:
        t = json.load(open(a.load))
    else:
        cmd, name, d = build(int(a.va, 16) if a.va else None, a.src, a.case)
        name = a.sym or name
        t = trace(cmd, name)
        if not t:
            sys.exit(f"{name}: the function never reached the frame layout")
    if a.save:
        json.dump(t, open(a.save, "w"))
    show(t, a.refs, a.conflicts)
    ok, okoff, total, same, n = check(t)
    print("model: order %s (%d of %d slots), offsets %s" % ("SAME" if ok else "DIFFERENT", same, n, "SAME" if okoff else "DIFFERENT"))
    if a.what:
        u = what(t, a.what)
        slots, off, lst, cnt, total = model(u)
        n = numbers(t)
        low = min(off)
        print("with %s: %#x bytes" % (a.what, total))
        for r, o in sorted(zip(slots, off), key=lambda v: v[1]):
            print("  %6x %5x %6d %8d  %s" % (o - low, r["size"], r["count"], density(r["count"], r["size"]), " ".join(str(n[s]) for s in r["syms"])))
    return 0 if ok and okoff else 1


if __name__ == "__main__":
    sys.exit(main())

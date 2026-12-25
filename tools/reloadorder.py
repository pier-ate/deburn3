"""(t6x) The order of RELOADS (`mov reg,[slot]` side by side) and what decides it: live-range numbers, traced from the running C2.Dll 13.10.3077.

    python tools/reloadorder.py 0xD6D20                    # build the TU + its driver, trace the function
    python tools/reloadorder.py 0xD6D20 --src build/x/copy.cpp    # a scratch copy in place of the TU
      --block N       only reloads whose source line is N lines into the function (as schedorder.py prints it)
      --rows A B      only the emitted rows A to B
      --hist          the whole history of the numbers (free list) with every value named
    B3_TRACE_OUT=<dir> keeps the build apart from other traces that run at the same time

How the compiler does it (addresses for its base 0x10700000; docs/research/ltcg-matching.md "t6x"):
 1. Every value (live range) gets a number: first the constants, then the variables in the order of their SYMBOL NUMBERS (named locals in the
    order the function meets them, then inlined helpers' locals, then the optimiser's temporaries).
 2. A value that gets no register (a constant whose saving is <= 0, or a variable that is spilled) gives its number back to a free list. The list is
    LAST IN, FIRST OUT (0x10784D3B pushes, 0x1077C10F pops); at the end of a colouring round the dropped values are freed in ascending order.
 3. The spilled variables are then split, in ascending order of their numbers; each new piece pops one number. So within one batch the numbers come
    out DESCENDING: the earlier symbol gets the higher number.
 4. Reloads placed at one spot (behind a call, at a loop's exit) are inserted in ascending order of the pieces' numbers. The scheduler keeps that order
    when the priorities are equal (schedorder.py: "EQUAL, seq").
 So two reloads of one batch stand in the REVERSE order of their symbol numbers, unless a batch border of the free list lies between them: one dropped
 constant more or fewer (another type for a 0 or -1: a constant is one value per type), or a variable that moves into / out of an inlined helper."""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))


def trace(cmd, want, limit=230):
    import c2dbg
    import xdk
    ev, em, got, st = [], [], [], dict(on=0, last=None)

    def web(D, r):
        s = D.u32(r)
        kind = D.rd(s + 4, 1)
        kind = kind[0] if kind else 0
        out = dict(kind=kind, sym=D.u32(s + 0x1C) if s else 0, name="")
        op = D.u32(s + 0x28) if s else 0
        if kind == 0xD and op:
            k = D.rd(op + 8, 1)[0]
            v = D.u32(op + 0x18)
            out["name"] = "const %d:%x" % (k, v)
            if k == 3:
                q = D.u32(v)
                out["name"] = "&" + (D.cstr(D.u32(q + 4))[:40] if q else "sym#%x" % D.u32(v + 0x1C))
        elif s and D.u32(s):
            out["name"] = D.cstr(D.u32(D.u32(s) + 4))[:40]
        return out

    def reset(D, x):
        if st["on"]:
            got.append((list(ev), list(em)))
        st["on"] = 0
        ev.clear()
        em.clear()

    def name(D, x):
        st["on"] = want in D.cstr(D.u32(D.u32(x.Eax) + 4))

    KIND = {0x1077e252: "const", 0x1077fd0c: "var", 0x1078b499: "split"}

    def num(D, x):
        q = next((KIND[a] for a in D.trace(x, 4) if a in KIND), "piece")
        w = dict(kind=0, sym=D.u32(x.Edi + 0x1C), name="")
        ev.append(["num", q, D.u32(x.Esi + 0x1C), w, x.Edi])

    def free(D, x):
        ev.append(["free", "", x.Edx, {}, 0])

    def emit(D, x):
        if st["on"]:
            t = x.Ebx
            s = D.u32(t + 0x28)
            d = D.u32(t + 0x2C)
            o = D.u32(s + 0x18) if s else 0
            em.append(dict(line=D.u32(t + 0x14) & 0xffff, op=D.u32(t + 4), sym=D.u32(o + 0x1c) if o else 0, obj=o, n=0,
                           name=(D.cstr(D.u32(D.u32(o) + 4))[:30] if o and D.u32(o) else ""), dst=D.u32(d + 0x18) if d else 0, t=t))

    def done(D, x):
        if st["on"] and em:
            em[-1]["n"] = x.Eax

    def named(D, x):
        """round start (0x10782473): describe every live web once"""
        if len(ev) > 4000:
            return
        for e in ev:
            if e[0] == "num" and not e[3].get("seen"):
                h = D.u32(0x108807B8 - c2dbg.BASE + D.c2 + 4 * (e[2] & 0x3FF))
                while h and D.u32(h + 0x1C) != e[2]:
                    h = D.u32(h + 0x30)
                if h:
                    e[3] = dict(web(D, h), seen=1)

    D = c2dbg.Debugger(cmd, xdk.env(), limit=limit)
    D.run({0x1077c421: reset, 0x1077C14c: num, 0x10784da6: free, 0x107b1490: emit, 0x107b1495: done, 0x107855AF: name, 0x10782473: named})
    if st["on"]:
        got.append((ev, em))
    return got[0] if got else ([], [])


def history(E):
    """[(split index, number, symbol, batch)] for every split, plus the current web of each (symbol -> numbers)"""
    out, stack, owner = [], [], {}
    for k, e in enumerate(E):
        if e[0] == "free":
            stack.append((e[2], k, owner.get(e[2], "")))
        else:
            top = stack.pop() if stack and stack[-1][0] == e[2] else None
            owner[e[2]] = label(e[3])
            out.append((k, e[1], e[2], e[3], top))
    return out


def label(w):
    return ("#%x %s" % (w.get("sym", 0), w.get("name", ""))).strip()


def batches(E):
    """groups of consecutive splits: [[event, ..], ..]"""
    out, cur = [], []
    for k, e in enumerate(E):
        if e[0] == "num" and e[1] in ("split", "piece"):
            cur.append((k, e))
        elif cur:
            out.append(cur)
            cur = []
    return out + ([cur] if cur else [])


def runs(M):
    """groups of 2 or more neighbouring loads from named slots: candidates for reload groups"""
    out, cur = [], []
    for i, m in enumerate(M):
        if m["n"] and m["sym"] and m["op"] == 0x1:
            cur.append((i, m))
        else:
            if len(cur) > 1:
                out.append(cur)
            cur = []
    return out + ([cur] if len(cur) > 1 else [])


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("va")
    a.add_argument("--src")
    a.add_argument("--sym")
    a.add_argument("--block", type=int)
    a.add_argument("--hist", action="store_true")
    a.add_argument("--rows", type=int, nargs=2)
    a = a.parse_args()
    import slotorder
    cmd, name, d = slotorder.build(int(a.va, 16), a.src, None, out="build/reloadorder")
    E, M = trace(cmd, a.sym or name)
    if not E:
        sys.exit("function not seen in the trace: " + str(name))
    H = history(E)
    if a.hist:
        for k, e in enumerate(E):
            print("%4d %-5s %-6s %4d  %s" % (k, e[0], e[1], e[2], label(e[3]) if e[0] == "num" else ""))
    print("---- split batches (number popped: symbol)")
    for b in batches(E):
        if any(e[3].get("sym") for _, e in b):
            print("events %d..%d: " % (b[0][0], b[-1][0]) + "  ".join("%d:%s" % (e[2], label(e[3])) for _, e in b))
    # number of a symbol's pieces
    P = {}
    for k, kind, n, w, top in H:
        if w.get("sym"):
            P.setdefault(w["sym"], []).append("%d%s" % (n, "" if kind == "var" else "s"))
    print("---- emitted instructions with a symbol source (row = place in the emit list, not the listing)")
    for i, m in enumerate(M):
        if a.rows and not a.rows[0] <= i <= a.rows[1] or a.block and m["line"] != a.block or not (a.rows or a.block):
            continue
        print("%4d line %3d op %3x  #%-4x %-24s len %d  pieces %s" % (i, m["line"], m["op"], m["sym"], m["name"], m["n"], " ".join(P.get(m["sym"], []))))


if __name__ == "__main__":
    main()

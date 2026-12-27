"""(t2x) Which VALUE gets which REGISTER, as C2.Dll 13.10.3077 decides it: traced from the running compiler.

    python tools/regorder.py 0x33130                      # build the TU + its driver in build/regorder/, trace the function
    python tools/regorder.py 0x33130 --src build/x/copy.cpp   # a scratch copy in place of the TU
    python tools/regorder.py --case build/x/toy.cpp --sym F000 # a one-file case (HarnessEntry exported)
      --cls xmm|gpr|all   register class to print (default all)
      --blocks            the share of every block in a web's key
      --costs             the cost of each register at every choice, with the values that caused it
      --save F.json / --load F.json   keep / print a trace
    exit code 1 if the model (rules 2 to 5) disagrees with the compiler.

How the compiler does it (C2.Dll addresses for its base 0x10700000; docs/research/ltcg-matching.md "t2x"):
 1. A WEB is one value: definitions + uses that belong together. A constant or address that is used as an immediate is a web
    too (0x1077E132), one per distinct value and function, with a definition in front of the uses.
 2. SAVING (web+0x40, 0x10782473): sum over the blocks of weight * (cost of the uses - cost of the definitions).
    weight = 2 ^ byte[block+0xA6]. Costs: use 0x107801C0, definition 0x1078002F. Normal web: 2 per use, 2 per definition.
    CONSTANT web: 1 per use as the source of a store to a global or to [reg+disp] / [reg+index]; 0 per store to a plain
    [reg], per move to a register and per compare; 1 for its definition. A web whose saving is <= 0 gets no register
    (0x107896AE): ONE store of a constant stays an immediate, TWO share a register. Exception 0x10789715: saving + definition
    cost > 0 and a WISHED register is free: the saving is set to 1 and the web is coloured next.
    Undo (0x10785300): a register that holds only constants, total saving <= 2, is given back; its uses are immediates again.
    The web of an address is keyed by the symbol INSTANCE: `this` of an inlined member is another one than a plain &g_obj.
 3. KEY (web+0x0C): sum over the blocks where the web lives of  weight * N * (raw saving there), or - weight * N if the web only
    lives through the block; N = number of webs REFERENCED in the block, constants included (0x10782897, 0x10783A3C; n13x, rwaM).
 4. Webs are coloured in the order of their key, high first (0x10782B26); equal keys: the larger POS (web+0x44) first; equal again
    (constants, pos 0): the higher web number. pos = the number of instructions the web pass had walked when it met the definition
    (0x1077FA9C counts, 0x1077FAE3 stores): it takes the blocks in order, but each block from its END to its START. (m52x) So
    inside one block the EARLIER definition goes first, and of two blocks the web defined in the LATER block goes first (0x18F060:
    b, two arms, pos 61, before the parameter tags, pos 58). Several definitions: the one met last counts, i.e. the last block's.
    A piece of a split web keeps the pos of the whole (0x1078B49F).
 5. The register (0x107833F2): among the registers no finished neighbour has, the one with the lowest cost; ties go to the
    order EAX ECX EDX ESI EDI EBX EBP / XMM0 .. XMM7. Cost of r = the wishes of NEIGHBOURS not coloured yet for r (copies and
    two-operand instructions: web+0x38), + 100 * saving of a neighbour that can only take r, - the web's own wishes for r.
 6. No free register: the web is split or spilled (0x10722CBB), and the rest is coloured again."""
import argparse
import collections
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

REG = {1: "eax", 2: "ecx", 3: "edx", 4: "ebx", 6: "ebp", 7: "esi", 8: "edi"}


def key_order(webs):
    """order of rule 4: [(web, key, pos)] -> list of webs; larger pos first, and a later web number is inserted in front of its equals"""
    return [w for w, k, p in sorted(webs, key=lambda t: (-t[1], -t[2], -t[0]))]


def choose(allowed, order, cost):
    """rule 5: 0x1078342E"""
    best = None
    for r in order:
        if r in allowed and (best is None or cost.get(r, 0) < cost.get(best, 0)):
            best = r
    return best


def costs(web, near):
    """near = [(saving, allowed, wishes)] of the uncoloured neighbours; wishes = [(register, weight)] for coloured partners"""
    c = collections.Counter()
    for saving, allowed, wishes in near:
        if saving <= 0:
            continue
        for r, w in wishes:
            if r in allowed:
                c[r] += w
        if len(allowed) == 1:
            c[next(iter(allowed))] += 100 * saving
    for r, w in web:
        c[r] -= w
    return dict(c)


# ---------------------------------------------------------------- the trace
def bits(d, p):
    out, n = [], d.u32(p) if p else 0
    while n:
        b, m = d.u32(n), d.u32(n + 8)
        out += [b + i for i in range(32) if m >> i & 1]
        n = d.u32(n + 4)
    return sorted(out)


def trace(cmd, want, limit=170):
    """events of the register allocation of the function `want` (_f: the whole name; else part of the decorated name); {} if it never comes"""
    import c2dbg
    import xdk
    got, ev = {}, []

    def g(x, o):
        return dbg.u32(x.Esp + o)

    def tup(d, t):
        return [t, d.u32(t + 4), d.u32(t + 0x14) & 0xFFFF]

    def web(d, r):
        s = d.u32(r)
        op = d.u32(s + 0x28) if s else 0
        out = dict(rec=r, no=d.u32(r + 0x1C), kind=d.rd(s + 4, 1)[0] if s else 0, sym=d.u32(s + 0x1C) if s else 0, saving=d.i32(r + 0x40),
                   key=d.i32(r + 0xC), pos=d.u32(r + 0x44), cls=0)
        if out["kind"] == 0xD and op:
            k = d.rd(op + 8, 1)[0]
            v = d.u32(op + 0x18)
            out["const"] = "%d:%x" % (k, v)
            if k == 3:
                q = d.u32(v)
                out["const"] = d.cstr(d.u32(q + 4)) if q else "sym#%x" % d.u32(v + 0x1C)
        elif s and d.u32(s):
            out["name"] = d.cstr(d.u32(d.u32(s) + 4))[:60]
        return out

    def wishes(d, r):
        out, p = [], d.u32(r + 0x38)
        while p and len(out) < 60:
            out.append([d.u32(d.u32(p + 4) + 0x1C), d.i32(p + 8)])
            p = d.u32(p)
        return out

    def near(d, r):
        n = r & 0x3FF
        p = d.u32(0x108807B8 - c2dbg.BASE + d.c2 + 4 * n)
        while p and d.u32(p + 0x1C) != r:
            p = d.u32(p + 0x30)
        return p

    def reset(d, x):
        ev.clear()

    def rnd(d, x):
        ev.append(["round", d.u32(x.Esp + 8)])

    def use(d, x):
        c = d.i32(x.Esp - 0) if 0 else x.Eax
        ev.append(["use", d.u32(x.Esi + 0x1C), c, g(x, 0x24), g(x, 0x20)] + tup(d, x.Ebp))

    def dfc(d, x):
        ev.append(["def", d.u32(x.Ebp + 0x1C), x.Eax, g(x, 0x24), g(x, 0x20)] + tup(d, x.Esi))

    def b1(d, x):
        ev.append(["blk", d.u32(x.Eax + 0x1C), d.i32(x.Eax + 0x18), x.Edx, x.Ebp, g(x, 0x20)])

    def b2(d, x):
        ev.append(["thru", d.u32(x.Eax + 0x1C), 0, x.Edx, x.Ebp, g(x, 0x20)])

    def order(d, x):
        c = d.u32(x.Esp + 4)                                    # at the return into 0x10783B6B: the worklist
        lst, p = [], d.g32(0x108807B4)
        while p and len(lst) < 3000:
            lst.append(web(d, p))
            p = d.u32(p + 0x14)
        ev.append(["list", c, lst])

    def take(d, x):
        ev.append(["take", web(d, x.Ebp)])

    def pick(d, x):
        w, c = g(x, 0x20), g(x, 0x24)
        t = d.u32(0x1086917C - c2dbg.BASE + d.c2 + 4 * c)
        o = []
        while len(o) < 12 and d.u32(t + 4 * len(o)):
            o.append(d.u32(t + 4 * len(o)))
        cost = {str(r): d.i32(0x10880680 - c2dbg.BASE + d.c2 + 4 * r) for r in range(0x4B)}
        ev.append(["pick", d.u32(w + 0x1C), c, o, bits(d, d.u32(w + 0x20)), {r: v for r, v in cost.items() if v}, wishes(d, w), None, nb[:]])

    def nbs(d, x):
        """entry of 0x107833F2: edx = the set of uncoloured neighbours"""
        nb.clear()
        for r in bits(d, x.Edx):
            p = near(d, r)
            if p:
                nb.append([r, d.i32(p + 0x40), bits(d, d.u32(p + 0x20)), wishes(d, p)])

    def picked(d, x):
        ev[-1][7] = x.Ebx

    def split(d, x):
        ev.append(["split", d.u32(x.Ebp + 0x1C)])

    def drop(d, x):
        ev.append(["drop", d.u32(x.Ebp + 0x1C)])

    def name(d, x):
        n = d.cstr(d.u32(d.u32(x.Eax) + 4))
        got["last"] = n
        if c2dbg.same_name(want, n) and "ev" not in got:
            got.update(name=n, line=d.u32(x.Eax + 0x38), ev=json.loads(json.dumps(ev)))
        ev.clear()

    nb = []
    dbg = c2dbg.Debugger(cmd, xdk.env(), limit=limit)
    dbg.run({0x1077C421: reset, 0x10782473: rnd, 0x10782680: use, 0x1078280F: dfc, 0x10784C21: dfc, 0x1078291C: b1, 0x10783A51: b1, 0x10783A7B: b2,
             0x10783B6B: order, 0x10782A5E: take, 0x107833F2: nbs, 0x1078342E: pick, 0x107834A8: picked, 0x10722CAD: split, 0x107896B4: drop,
             0x107855AF: name})
    return got if "ev" in got else {}


# ---------------------------------------------------------------- output
def rname(c, r):
    return REG.get(r, "r%d" % r) if c == 0 else "xmm%d" % (r - XMM0) if c >= 5 and XMM0 <= r < XMM0 + 8 else "r%d" % r


XMM0 = 66


def digest(t):
    """per class: rounds with uses / definitions / block shares / choices"""
    out, cur = [], None
    refs, blk = collections.defaultdict(list), collections.defaultdict(list)       # the last count of every web, over the rounds
    for e in t["ev"]:
        if e[0] == "round":
            cur = dict(cls=e[1], refs=refs, blk=blk, lst=[], pick=[], new=set())
            out.append(cur)
        elif cur is None:
            continue
        elif e[0] in ("use", "def", "blk", "thru"):
            if e[1] not in cur["new"]:
                cur["new"].add(e[1])
                refs[e[1]], blk[e[1]] = [], []
            (refs if e[0] in ("use", "def") else blk)[e[1]].append(e)
        elif e[0] == "list":
            cur["lst"] = e[2]
        else:
            cur["pick"].append(e)
    return out


def walk(t):
    """digest() with, at every `take`, the references and block shares the web had at that moment"""
    out = []
    refs, blk, new = collections.defaultdict(list), collections.defaultdict(list), set()
    for e in t["ev"]:
        if e[0] == "round":
            out.append(dict(pick=[]))
            new = set()
        elif not out:
            continue
        elif e[0] in ("use", "def", "blk", "thru"):
            if e[1] not in new:
                new.add(e[1])
                refs[e[1]], blk[e[1]] = [], []
            (refs if e[0] in ("use", "def") else blk)[e[1]].append(e)
        elif e[0] == "take":
            out[-1]["pick"].append([e[0], e[1], list(refs[e[1]["no"]]), list(blk[e[1]["no"]])])
        elif e[0] != "list":
            out[-1]["pick"].append(e)
    return out


def check(t):
    """model against compiler: (keys, choices) as (good, all)"""
    k = [0, 0]
    c = [0, 0]
    one = dict(t, ev=[])
    parts = []
    for e in t["ev"]:                                           # keys are compared when the worklist is made
        one["ev"].append(e)
        if e[0] == "list":
            parts.append(digest(dict(one, ev=list(one["ev"])))[-1])
    for r in parts:
        for w in r["lst"]:
            if w["no"] in r["new"]:
                k[1] += 1
                k[0] += w["key"] == sum(e[2] * e[3] if e[0] == "blk" else -e[3] for e in r["blk"][w["no"]])
        a = [(w["no"], w["key"], w["pos"]) for w in r["lst"]]
        if a:
            k[1] += 1
            k[0] += key_order(a) == [w[0] for w in a]
    for r in digest(t):
        for e in r["pick"]:
            if e[0] == "pick":
                c[1] += 1
                cost = costs([tuple(v) for v in e[6]], [(s, set(al), [tuple(v) for v in wi]) for _, s, al, wi in e[8]])
                c[0] += choose(set(e[4]), e[3], cost) == e[7]
    return k, c


def show(t, cls="all", blocks=False, cost=False):
    ids = {}
    print(t["name"][:110])
    L = t.get("line", 0)
    c = 0
    for i, r in enumerate(walk(t)):
        for e in [v for v in r["pick"] if v[0] == "pick"][:1]:
            c = e[2]
        if not r["pick"] or cls == "xmm" and c == 0 or cls == "gpr" and c:
            continue
        print("---- round %d, %s registers" % (i, {0: "general", 6: "XMM"}.get(c, "class %d" % c)))
        for e in r["pick"]:
            if e[0] == "take":
                w = e[1]
                refs = e[2]
                d = " ".join("%d" % (v[7] + L) for v in refs if v[0] == "def")
                u = " ".join("%d" % (v[7] + L) + ("" if v[3] == 1 else "*%d" % v[3]) for v in refs if v[0] == "use")
                print("web %3d #%-4x key %6d saving %5d pos %4d  %s  def %s | use %s" % (
                    w["no"], w["sym"], w["key"], w["saving"], w["pos"], w.get("const", w.get("name", "")), d, u))
                if blocks:
                    for b in e[3]:
                        ids.setdefault(b[5], len(ids))
                        print("        block %2d weight %d named %d  %s" % (ids[b[5]], b[4], b[3] // max(b[4], 1), "saving %d -> %+d" % (b[2], b[2] * b[3]) if b[0] == "blk" else "passes -> %+d" % -b[3]))
            elif e[0] == "pick":
                print("      -> %-5s free %s  cost %s  wishes %s" % (rname(c, e[7]), ",".join(rname(c, x) for x in e[4]),
                      " ".join("%s:%d" % (rname(c, int(x)), v) for x, v in e[5].items()) or "-", " ".join("%s:%d" % (rname(c, x), v) for x, v in e[6]) or "-"))
                if cost:
                    for n, s, al, wi in e[8]:
                        if wi or len(al) == 1:
                            print("           neighbour %d saving %d can take %s wishes %s" % (n, s, ",".join(rname(c, x) for x in al), wi))
            else:
                print("      %s web %d" % (e[0], e[1]))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("va", nargs="?")
    for o in ("--src", "--case", "--sym", "--save", "--load"):
        ap.add_argument(o)
    ap.add_argument("--cls", default="all")
    ap.add_argument("--blocks", action="store_true")
    ap.add_argument("--costs", action="store_true")
    a = ap.parse_args(argv)
    if a.load:
        t = json.load(open(a.load))
    else:
        import slotorder
        cmd, name, d = slotorder.build(int(a.va, 16) if a.va else None, a.src, a.case, out="build/regorder")
        name = a.sym or name
        if "::" in name:
            name = "@".join(reversed(name.split("::")))
        t = trace(cmd, "?" + name + "@" if "@" not in name and "?" not in name else name)
        if not t:
            sys.exit(f"{name}: the function never reached the register allocator")
    if a.save:
        json.dump(t, open(a.save, "w"))
    show(t, a.cls, a.blocks, a.costs)
    k, c = check(t)
    print("model: keys and order %d of %d, registers %d of %d" % (*k, *c))
    return 0 if k[0] == k[1] and c[0] == c[1] else 1


if __name__ == "__main__":
    sys.exit(main())

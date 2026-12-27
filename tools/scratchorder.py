"""(t4x) Which SCRATCH register (EAX / ECX / EDX) a single-use value gets, as C2.Dll 13.10.3077 decides it: the "rotation".

    python tools/scratchorder.py 0xDDCF0                      # build the TU + its driver in build/schedorder/, trace the function
    python tools/scratchorder.py 0xDDCF0 --src build/x/copy.cpp   # a scratch copy in place of the TU
    python tools/scratchorder.py --case build/x/toy.cpp --sym F000 # a one-file case (HarnessEntry exported)
      --rows A B      only the values defined in rows A to B
      --save F.json / --load F.json   keep / print a trace
    exit code 1 if the model disagrees with the compiler.

How the compiler does it (C2.Dll addresses for its base 0x10700000; docs/research/ltcg-matching.md "t4x: scratch registers"):
 1. Values that live in more than one instruction pair are webs and get their register from the colouring (tools/regorder.py). A value made for ONE
    use inside a block (the load behind `push [mem]`, `mov [mem],[mem]`, an address, a spilled value read once) is a TEMPORARY. It has no register
    until a last pass over the finished code (0x10775782, before the scheduler), front to back, at its definition (0x10775ACC).
 2. WISH: a temporary made by a `mov` from a register, or one with a partner (temp+0x30), takes that register if it is free; the ring does not move.
 3. RING: else the search starts at the ring pointer (0x108A7D0C, order EAX ECX EDX) and takes the first register that is not in use here
    and that no web lives in while the temporary lives. The pointer then stands BEHIND the register taken. A temporary that
    finds nothing takes the first free register of the full list and leaves the ring alone.
 4. The ring starts at EAX in every function and is never reset inside it. Calls, blocks and loops do nothing to it.
 So a register of the rotation is wrong because of the NUMBER of ring temporaries in front of it (modulo 3, with the skipped ones): the first
 differing row shows the place, the temporaries before it are the candidates."""
import argparse
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

REG = {1: "eax", 2: "ecx", 3: "edx", 4: "ebx", 5: "esp", 6: "ebp", 7: "esi", 8: "edi"}


def step(ring, pos, free, wish=0, full=()):
    """rules 2 and 3: (register, new ring position, how); pos = index into ring, free = registers that may be taken"""
    if wish and wish in free:
        return wish, pos, "wish"
    if pos is not None:
        for k in range(len(ring)):
            r = ring[(pos + k) % len(ring)]
            if r in free:
                return r, (pos + k + 1) % len(ring), "ring"
    for r in full:
        if r in free:
            return r, pos, "first free"
    return 0, pos, "none"


def trace(cmd, want, limit=170):
    import struct
    import c2dbg
    import xdk
    st, got, buf = dict(on=False), {}, []

    def loc(d, va):
        return va - c2dbg.BASE + d.c2

    def name(d, x):
        n = d.cstr(d.u32(d.u32(x.Eax) + 4))
        st["on"] = c2dbg.same_name(want, n) and "picks" not in got
        if st["on"]:
            got.update(name=n, line=d.u32(x.Eax + 0x38), picks=list(buf), emit=[])

    def begin(d, x):                    # 0x10775782 runs before the point where the function's name is seen
        del buf[:]

    def reset(d, x):
        st["on"] = False

    def has(d, r, n):
        p = d.u32(d.u32(loc(d, 0x108A73C8) + 4 * r))
        while p and d.u32(p) < n & ~31:
            p = d.u32(p + 4)
        return bool(p) and d.u32(p) == n & ~31 and d.u32(p + 8) >> (n & 31) & 1 == 1

    def lists(d):
        out = []
        for a in (0x108A9738, 0x108A9758, 0x108A977C):
            w = []
            while len(w) < 9 and d.u32(loc(d, a) + 4 * len(w)):
                w.append(d.u32(loc(d, a) + 4 * len(w)))
            out.append(w)
        return out

    def pick(d, x):
        if "picks" in got:
            return
        opnd, ins = d.u32(x.Esp + 4), d.u32(x.Esp + 8)
        t = d.u32(opnd + 0x1C)
        size = d.u32(opnd + 8) >> 16
        ks = 0 if size >> 12 in (1, 2, 3, 6) else 1 if size >> 12 == 4 else 2
        byte = d.rd(t + 5, 1)[0] & 0x80
        n = d.u32(t + 0x1C)
        ls = lists(d)
        ptr = d.g32((0x108A7D0C, 0x108A7D08, 0x108A7D04)[ks]) - loc(d, (0x108A9738, 0x108A9758, 0x108A977C)[ks]) >> 2
        st["cur"] = dict(t=ins, op=d.u32(ins + 4), line=d.u32(ins + 0x14) & 0xFFFF, no=n, size=size, kind=ks, pos=ptr, list=ls[ks], byte=bool(byte),
                         busy=[r for r in ls[ks] if d.u32(loc(d, 0x108A74F0) + 4 * r)], live=[r for r in ls[ks] if has(d, r, n)])

    def end(d, x):
        if "cur" in st:
            c = st.pop("cur")
            w = d.u32(x.Edx + 0x30)
            c.update(reg=x.Esi, wish=d.u32(w + 0x1C) if w else 0, after=(d.g32((0x108A7D0C, 0x108A7D08, 0x108A7D04)[c["kind"]])
                                                                       - loc(d, (0x108A9738, 0x108A9758, 0x108A977C)[c["kind"]])) >> 2)
            buf.append(c)

    def emit(d, x):
        if st["on"]:
            got["emit"].append([x.Ebx, 0])

    def done(d, x):
        if st["on"] and got["emit"]:
            got["emit"][-1][1] = x.Eax

    dbg = c2dbg.Debugger(cmd, xdk.env(), limit=limit)
    dbg.run({0x107855AF: name, 0x1077C421: reset, 0x10775782: begin, 0x10775ACC: pick, 0x10775BD3: end, 0x107B1490: emit, 0x107B1495: done})
    return got


def predict(c):
    free = {r for r in c["list"] if r not in c["busy"] and r not in c["live"] and (not c["byte"] or r < 6)}
    ring = [r for r in c["list"] if r < 4]
    pos = c["pos"] % len(ring) if ring else None
    return step(ring, pos, free, c["wish"], c["list"])


def check(t):
    p = [c for c in t["picks"] if c["kind"] == 0]
    return sum(predict(c)[0] == c["reg"] for c in p), len(p)


def show(t, rows=None):
    print("  row line temp  register  how                                                instruction (<<< = the row differs from the game)")
    for c in t["picks"]:
        if c["kind"]:
            continue
        i = t["no"].get(str(c["t"]))
        if rows and (i is None or not rows[0] <= i <= rows[1]):
            continue
        r, pos, how = predict(c)
        ring = [q for q in c["list"] if q < 4]
        if how == "ring":
            skip = [ring[(c["pos"] + k) % 3] for k in range(3)]
            skip = skip[:skip.index(r)]
            how = "ring at %s%s" % (REG[ring[c["pos"] % 3]], ", skips " + " ".join("%s (%s)" % (REG[q], "in use" if q in c["busy"] else "a web lives in it") for q in skip) if skip else "")
        g = t.get("game", {}).get(str(i))
        print("%5s %4d %4d  %-8s  %-50s %s%s%s" % ("?" if i is None else i, c["line"], c["no"], REG.get(c["reg"], c["reg"]), how, "op %x" % c["op"] if i is None else t["text"][i],
                                                 "" if r == c["reg"] else "   MODEL SAYS " + REG.get(r, "-"), "   <<< game: " + g if g else ""))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("va", nargs="?")
    for o in ("--src", "--case", "--sym", "--save", "--load", "--game"):
        ap.add_argument(o)
    ap.add_argument("--rows", nargs=2, type=int)
    a = ap.parse_args(argv)
    if a.load:
        t = json.load(open(a.load))
    else:
        import schedorder
        import slotorder
        cmd, name, d = slotorder.build(int(a.va, 16) if a.va else None, a.src, a.case, out="build/schedorder")
        name = a.sym or name
        if "::" in name:
            name = "@".join(reversed(name.split("::")))
        name = "?" + name + "@" if "@" not in name and "?" not in name and name[0] != "_" else name
        t = trace(cmd, name)
        if not t:
            sys.exit(f"{name}: the function never reached the allocator")
        t["text"], no, ins = schedorder.listing(d, name, t)
        t["no"] = {str(k): v for k, v in no.items()}
        g = a.game or a.va
        if g:
            t["game"] = {str(k): v for k, v in schedorder.against_game(int(g, 16), ins).items()}
        del t["emit"]
        t = json.loads(json.dumps(t))
    if a.save:
        json.dump(t, open(a.save, "w"))
    print("%s: %d scratch temporaries, %s rows differ from the game" % (t["name"][:90], sum(c["kind"] == 0 for c in t["picks"]), len(t["game"]) if "game" in t else "?"))
    show(t, a.rows)
    g, n = check(t)
    print("model: %d of %d registers" % (g, n))
    return 0 if g == n else 1


if __name__ == "__main__":
    sys.exit(main())

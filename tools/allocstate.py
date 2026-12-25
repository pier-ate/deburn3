"""(k3x) The register set the allocator still holds from the function compiled BEFORE: show it, or force it for one function.

LTCG compiles functions layer by layer (call depth), inside a layer in descending link order. C2.Dll 13.10.3077 does not reset the set of usable
registers (0x108A7B40, class 0) between functions: a function starts its first colouring round with what the one before it left. After an aligned
function with an EBX frame (`mov ebx,esp; and esp,-10h`) EBX is missing, and a value that needs it is split at once (0x38200: 57 rows in the link).

    python tools/allocstate.py 0x1C8510 [--src build/x/copy.cpp]              # score as built, and with the state forced to each set below
      --drop ebx,ebp    only this set (registers taken out of the function's first round); several --drop allowed
    python tools/allocstate.py --link build/ltcgfull_i23 NAME [NAME ..]       # in a finished whole-program link: what stands in front of a function
      (parts of decorated names; prints each with its 6 predecessors; about 40 s, at least 1.8 GB free)
Reading: a score that falls to 0 with a set dropped = the source is right and the game compiled another function in front of this one."""
import argparse
import collections
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

REG = dict(eax=1, ecx=2, edx=3, ebx=4, ebp=6, esi=7, edi=8)
SETS = 0x108A7B40
START = 0x1077C367          # the live-range numbering of a function begins, ESI = the function


def names(bits):
    return ",".join(r for r, b in REG.items() if bits >> b & 1)


def forced(cmd, want, drop):
    """run the link command with `drop` (register numbers) removed from the set at the start of `want`; True if the function came by"""
    import c2dbg
    import xdk
    hit = []

    def num(d, x):
        if want in d.cstr(d.u32(d.u32(x.Esi) + 4)):
            s = d.u32(d.g32(SETS))
            v = d.u32(s + 8)
            hit.append(v)
            for r in drop:
                v &= ~(1 << r)
            d.wr(s + 8, v.to_bytes(4, "little"))

    c2dbg.Debugger(cmd, xdk.env(), limit=120).run({START: num})
    return hit


def before(folder, want):
    import c2dbg
    import linktrace
    import xdk
    want, last = set(want), collections.deque(maxlen=7)

    def num(d, x):
        s = d.u32(d.g32(SETS))
        n = d.cstr(d.u32(d.u32(x.Esi) + 4))
        last.append((d.u32(s + 8) if s else 0, n))
        hit = [w for w in want if w in n]
        if hit:
            print("== " + n)
            for a, b in last:
                print("   starts with %-28s %s" % (names(a), b[:100]), flush=True)
            want.difference_update(hit)
            if not want:
                c2dbg.k.TerminateProcess(d.h, 0)

    def start(self, entry, bps):
        def plain(d, _):
            self.delbp(entry)
            for v, f in bps.items():
                self.addbp(v, f)
        return plain

    c2dbg.Debugger._start = start                               # C2's own heap: the bump allocator is too small for a whole program
    c2dbg.Debugger(linktrace.link_cmd(folder, "build/allocstate/link"), xdk.env(), limit=225).run({START: num})
    for w in want:
        print("never compiled: " + w)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("va", nargs="+")
    ap.add_argument("--src")
    ap.add_argument("--drop", action="append")
    ap.add_argument("--link")
    a = ap.parse_args()
    if a.link:
        return before(a.link, a.va)
    import dllcmp
    import slotorder
    va = int(a.va[0], 16)
    cmd, name, d = slotorder.build(va, a.src, None, out="build/allocstate")
    dll, mp = [next(c for c in cmd if c.startswith(p))[len(p):] for p in ("/OUT:", "/MAP:")]
    for s in ["", *(a.drop or ["ebx", "ebp", "ebx,ebp"])]:
        hit = forced(cmd, name, [REG[r] for r in s.split(",") if r])
        try:
            sc = dllcmp.score_of(va, name, "%s,%s" % (dll, mp))
        except Exception as e:                                  # the name is not in the map: folded or inlined
            sc = "no score (%s)" % e
        print("without %-10s score %s   (left by the function before: %s)" % (s or "nothing", sc, " / ".join(names(v) for v in hit) or "never compiled"), flush=True)


if __name__ == "__main__":
    main()

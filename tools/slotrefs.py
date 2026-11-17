"""(w6a) Per-stack-slot reference table of one function listing, for frame slot-order problems.

    python tools/slotrefs.py LISTING                 # table: slot, reference count, first / last instruction index, kinds
    python tools/slotrefs.py LISTING --slots 0x18,0x88   # every instruction that references those slots

LISTING is `python tools/xbedis.py orig/default.xbe 0x<va> <n>` output (the game) or `tools/harness.py --dump` output
(ours), saved to a file. Slot S = [esp+X] minus the push depth: pushes since `sub esp` (callee-saved pushes before
the first call count permanently; every call resets the depth to that prologue depth; the scan stops at `ret`).

Why (docs/research/ltcg-matching.md "w6a: stack slot order"): VC 7.1 orders address-taken aggregate locals by IL
reference count (highest count at the lowest address), ties by the earlier last reference; declaration order, names
and scope never matter. Compare the game's table with ours: a slot pair in the other order means a reference count
or last-use difference, i.e. a source difference in how often an object is read / written / passed by address.
Final-code counts are only a proxy for IL counts (value-numbered loads, forwarded stores, optimizer temporaries).
"""
import argparse
import collections
import re


def load(path):
    ins = []
    for line in open(path, errors="replace"):
        m = re.match(r"\s*0x[0-9a-f]+\s+(?:[0-9a-f]{2,}\s+)?([a-z].*)", line)
        if m:
            ins.append(m.group(1).strip())
    return ins


def walk(ins):
    """Yield (index, slot, kind, instruction) for every [esp+X] operand."""
    depth = 0
    pro = 0
    started = False
    seen_call = False
    for idx, i in enumerate(ins):
        if not started:
            if i.startswith("sub esp"):
                started = True
            continue
        for m in re.finditer(r"\[esp(?: \+ (0x[0-9a-f]+))?\]", i):
            off = int(m.group(1), 16) if m.group(1) else 0
            if i.startswith("lea"):
                kind = "lea"
            elif re.match(r"\w+ (\w+ ptr )?\[esp[^\]]*\],", i):
                kind = "st"
            else:
                kind = "ld"
            yield idx, off - depth, kind, i
        if i.startswith("push "):
            depth += 4
            if not seen_call and i in ("push esi", "push edi", "push ebx"):
                pro += 4
        elif i.startswith("pop "):
            depth -= 4
        elif i.startswith("call"):
            seen_call = True
            depth = pro
        elif i == "ret" or re.match(r"ret 0x", i):
            break


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("listing")
    ap.add_argument("--slots", help="comma-separated slot offsets (hex) to list instruction by instruction")
    a = ap.parse_args()
    ins = load(a.listing)
    if a.slots:
        want = {int(x, 16) for x in a.slots.split(",")}
        for idx, s, kind, i in walk(ins):
            if s in want:
                print("%4d  S=%#x  %s" % (idx, s, i))
        return
    refs = collections.defaultdict(list)
    for idx, s, kind, i in walk(ins):
        refs[s].append((idx, kind))
    for s in sorted(refs):
        r = refs[s]
        k = collections.Counter(x[1] for x in r)
        print("S=%#05x n=%2d first=%3d last=%3d %s" % (s, len(r), r[0][0], r[-1][0], dict(k)))


if __name__ == "__main__":
    main()

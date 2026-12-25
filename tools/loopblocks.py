"""loopblocks.py 0xVA [copy.cpp ..] | --open: basic blocks per loop against the strength reducer's limit (m55x).

C2.Dll 0x1079A52A counts last block - first block + 1 of each loop (inner loops and inlined code included) and skips the
strength reducer above [0x108A91C4] = 100: such a loop gets no stepped pointer and no second counter. Compile + link of the
function's TU under the debugger, about 30 s per function. --open does every function in build/progress.json that does
not match (its report: build/reports/loopblocks.tsv). See ltcg-matching.md "m55x" 1.
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import c2dbg  # noqa: E402
import slotorder  # noqa: E402
import xdk  # noqa: E402

GATE, NAME = 0x1079A53E, 0x107855AF


def gate(va, src=None):
    """(function name, [(blocks, limit, first, last)]) of the function at `va`."""
    cmd, name, _ = slotorder.build(va, src, None, out="build/loopblocks")
    if "::" in name:
        name = "@".join(reversed(name.split("::")))
    want = "?" + name + "@" if "@" not in name and "?" not in name else name
    got, loops = {}, []

    def at(dbg, x):
        n = x.Eax - x.Edx + 1
        loops.append((n if n < 1 << 31 else n - (1 << 32), x.Ecx, x.Edx, x.Eax))

    def named(dbg, x):
        n = dbg.cstr(dbg.u32(dbg.u32(x.Eax) + 4))
        if want in n and "loops" not in got:
            got.update(name=n, loops=list(loops))
        loops.clear()

    c2dbg.Debugger(cmd, xdk.env(), limit=170).run({GATE: at, NAME: named})
    return got.get("name"), got.get("loops", [])


def open_functions():
    data = json.load(open("build/progress.json"))
    rows = data["functions"] if isinstance(data, dict) and "functions" in data else data
    rows = rows.values() if isinstance(rows, dict) else rows
    return [r for r in rows if not (r.get("matched") or r.get("match"))]


def main(argv):
    if argv and argv[0] == "--open":
        vas = [int(a, 16) for a in argv[1:]]
        with open("build/reports/loopblocks.tsv", "w", encoding="utf-8") as f:
            f.write("va\tblocks\tlimit\tstate\n")
            for va in vas:
                try:
                    name, loops = gate(va)
                except Exception as e:      # one function that does not build must not stop the list
                    print("0x%X  ERROR %s" % (va, str(e)[:100]), flush=True)
                    continue
                big = max(loops, default=(0, 0, 0, 0))
                state = "SKIPPED" if big[0] > big[1] else "reduced" if loops else "no loop"
                print("0x%06X  %d loops, largest %3d of %d  %s" % (va, len(loops), big[0], big[1], state), flush=True)
                f.write("0x%06X\t%d\t%d\t%s\n" % (va, big[0], big[1], state))
                f.flush()
        return 0
    if not argv:
        print(__doc__)
        return 2
    va = int(argv[0], 16)
    for src in argv[1:] or [None]:
        name, loops = gate(va, src)
        print(src or "src", name or "function not seen")
        for n, limit, first, last in loops:
            print("   blocks %3d..%3d = %3d  limit %d  %s" % (first, last, n, limit, "SKIPPED" if n > limit else "reduced"))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

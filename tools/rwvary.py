"""Try spellings of a RenderWare function: every combination of the alternatives in a scratch copy, scored like rwmatch.py (rw1).

usage: python tools/rwvary.py build/<dir>/<copy>.c 0x<va> [--max 400] [--time 100] [--shuffle] [--show]
The scratch copy is a file of src/renderware/ with alternatives written in place as  {{one<|>two<|>three}}  (they may span lines
and be empty, but not contain `}}`). Each combination is compiled in build/rwmatch/ and the function at 0x<va> compared; the best ones are listed with the
chosen alternatives (0-based), fewest differing rows first. A combination that matches ends the run. src/ is never written: carry
the winning spelling over by hand.
"""
import argparse
import itertools
import os
import random
import re
import sys
import time
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rwmatch  # noqa: E402

MARK = re.compile(r"\{\{(.*?)\}\}", re.S)


def expand(text, pick):
    """the text with alternative pick[k] in place of the k-th marker"""
    it = iter(pick)
    return MARK.sub(lambda m: m.group(1).split("<|>")[next(it)], text)


def choices(text):
    return [range(len(m.group(1).split("<|>"))) for m in MARK.finditer(text)]


def main(argv=None):
    ap = argparse.ArgumentParser(usage=__doc__)
    ap.add_argument("file")
    ap.add_argument("va")
    ap.add_argument("--max", type=int, default=400)
    ap.add_argument("--show", action="store_true", help="the diff of the best combination")
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--time", type=float, default=100, help="seconds, then the best so far are listed")
    ap.add_argument("--shuffle", action="store_true", help="random order (many combinations, little time)")
    a = ap.parse_args(argv)
    text, va = open(a.file, encoding="utf-8").read(), int(a.va, 16)
    combos = list(itertools.product(*choices(text)))
    if len(combos) > a.max:
        print(f"{len(combos)} combinations, only the first {a.max} are tried (--max)")
        combos = combos[:a.max]
    os.makedirs(rwmatch.OUT, exist_ok=True)

    def one(k):
        base = os.path.join(rwmatch.OUT, f"vary_{os.getpid()}_{k}")
        with open(base + ".c", "w", encoding="utf-8") as h:
            h.write(expand(text, combos[k]))
        names = rwmatch.Names([base + ".c"])
        f = rwmatch.File(base + ".c", names, None, base + ".obj")
        r = next((r for r in f.results if r["va"] == va), None)
        for x in (".c", ".obj"):
            if os.path.exists(base + x):
                os.remove(base + x)
        if r is None or "body" not in r:
            return 9999, k, None, None, f.log or "function not in the object"
        rows, n = rwmatch.diff(r, f)
        return (0 if r["ok"] else max(n, 1)), k, r, f, ""

    out, t0 = [], time.time()
    if a.shuffle:
        random.Random(1).shuffle(combos)
    with ThreadPoolExecutor(a.jobs) as pool:
        for lo in range(0, len(combos), a.jobs * 2):
            out += pool.map(one, range(lo, min(lo + a.jobs * 2, len(combos))))
            if any(s == 0 for s, *_ in out) or time.time() - t0 > a.time:
                break
    out.sort(key=lambda t: t[:2])
    for s, k, r, f, log in out[:12]:
        print(f"{'MATCH' if s == 0 else s:>5}  {' '.join(map(str, combos[k]))}  {r['size'] if r else ''} {log[:300]}")
    print(f"{len(out)} of {len(combos)} combinations tried")
    if a.show and out and out[0][2]:
        rwmatch.show(out[0][2], out[0][3])
    return 0 if out and out[0][0] == 0 else 1


if __name__ == "__main__":
    sys.exit(main())

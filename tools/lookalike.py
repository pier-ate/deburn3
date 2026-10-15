"""Look-alike functions: the game functions whose instructions are most like a given one's.

usage: python tools/lookalike.py 0xVA [0xVA ...] [--top 5] [--floor 0.7] [--source]
       python tools/lookalike.py --all [--jobs N] [--floor 0.8]

Copy-pasted code, one header inline expanded in many callers (LTCG inlines across files), and one handler per
object type all compile to near-identical instruction sequences. A MATCHing look-alike is the best starting point
for a function that doesn't match yet: its source often needs only other offsets, constants or one branch, and the
difference between the two sources usually explains the remaining diff. Idea from decomp.wtf's find_similar
(itself after coddog): compare instruction sequences, not bytes, so registers, offsets and addresses don't count.

Each instruction is reduced to its shape: mnemonic plus operand kinds ("mov r,m", "call i", "push r"). Candidates
are pre-filtered by length (within 0.6x-1.67x) and by the cosine of their shape counts, then the best 25 are ranked
by difflib's sequence ratio (0..1, 1 = the same shape sequence). Functions under 8 instructions are skipped (all
small functions look alike).

Statuses come from build/progress.json (MATCH / NONMATCHING per harness; '-' = not attempted). The shape sequences
of every game function are cached in build/lookalike/ops.json; --all writes build/lookalike/ranking.json
({va: [[va, ratio, status], ...]} for every function that doesn't match yet, matched look-alikes only) and prints how
many NONMATCHING functions have a matched look-alike at >= 0.9 / >= floor. tools/ctxpack.py calls rank() for every
pack function (a "look-alikes" line, plus the source of a MATCHing one at >= 0.85).

Measured 2026-10-15 (2621/4269 game functions matching): of 1621 NONMATCHING functions, 12 have a matched look-alike
at >= 0.9, 41 at >= 0.8, 210 at >= 0.6. The easy duplicates were matched long ago; what remains is mostly one-off code.
"""
import argparse
import bisect
import collections
import glob
import hashlib
import json
import math
import os
import re
import sys
from difflib import SequenceMatcher

sys.path.insert(0, os.path.dirname(__file__))
import capstone  # noqa: E402
import harness  # noqa: E402
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = harness.ROOT
GAME = (0x11000, 0x1CF05E)
OUT = os.path.join(ROOT, "build", "lookalike")
MIN_OPS = 8
MAX_OPS = 800      # compare at most this many instructions of a very large function
PREFILTER = 25     # candidates per target that get the exact sequence ratio

_KIND = {capstone.x86.X86_OP_REG: "r", capstone.x86.X86_OP_IMM: "i", capstone.x86.X86_OP_MEM: "m"}


def shape(ins):
    if ins.mnemonic.startswith("j") or ins.mnemonic == "call":
        return ins.mnemonic + (" r" if ins.operands and ins.operands[0].type == capstone.x86.X86_OP_REG else "")
    return f"{ins.mnemonic} {','.join(_KIND.get(o.type, '?') for o in ins.operands)}".rstrip()


def game_starts():
    return [s for s in harness.original_function_starts() if GAME[0] <= s < GAME[1]]


def load_ops():
    """{va: [shape, ...]} for every game function, cached against the start list."""
    starts = game_starts()
    key = hashlib.sha1(",".join(map(str, starts)).encode()).hexdigest()
    path = os.path.join(OUT, "ops.json")
    if os.path.exists(path):
        d = json.load(open(path))
        if d.get("key") == key:
            return {int(k): v for k, v in d["ops"].items()}
    orig = Xbe(repo_paths.orig("default.xbe"))
    ops = {}
    for s, e in zip(starts, starts[1:] + [GAME[1]]):
        ins = harness.func_insns(harness.orig_code(orig, s, e), s, e)
        ops[s] = [shape(i) for i in ins]
    os.makedirs(OUT, exist_ok=True)
    json.dump({"key": key, "ops": ops}, open(path, "w"))
    return ops


def statuses():
    """{va: 'MATCH' | 'NONMATCHING'} from build/progress.json (harness results)."""
    p = os.path.join(ROOT, "build", "progress.json")
    if not os.path.exists(p):
        return {}
    files = json.load(open(p))["files"]
    return {int(v, 16): ("MATCH" if r == "MATCH" else "NONMATCHING") for f in files.values()
            for v, r in f["results"].items()}


class Index:
    def __init__(self, ops=None, status=None):
        self.ops = load_ops() if ops is None else ops
        self.status = statuses() if status is None else status
        self.vec = {}
        for va, o in self.ops.items():
            if len(o) >= MIN_OPS:
                c = collections.Counter(o)
                self.vec[va] = (c, math.sqrt(sum(n * n for n in c.values())))
        self.by_len = sorted((len(self.ops[v]), v) for v in self.vec)
        self.lens = [n for n, _ in self.by_len]

    def rank(self, va, top=5, floor=0.7, pool=None):
        """[(va, ratio, status)] of the `top` functions most like `va`, best first, at least `floor` alike.
        `pool`: a predicate on candidate VAs (e.g. matched only)."""
        if va not in self.vec:
            return []
        t = self.ops[va]
        tc, tn = self.vec[va]
        lo = bisect.bisect_left(self.lens, math.ceil(len(t) * 0.6))
        hi = bisect.bisect_right(self.lens, int(len(t) / 0.6))
        rough = []
        for _, v in self.by_len[lo:hi]:
            if v == va or (pool and not pool(v)):
                continue
            c, n = self.vec[v]
            if len(c) < len(tc):
                dot = sum(k * tc.get(s, 0) for s, k in c.items())
            else:
                dot = sum(k * c.get(s, 0) for s, k in tc.items())
            cos = dot / (tn * n)
            if cos >= floor:
                rough.append((cos, v))
        rough.sort(reverse=True)
        exact = []
        for _, v in rough[:PREFILTER]:
            r = SequenceMatcher(None, t[:MAX_OPS], self.ops[v][:MAX_OPS], autojunk=False).ratio()
            if r >= floor:
                exact.append((v, round(r, 3), self.status.get(v, "-")))
        exact.sort(key=lambda x: -x[1])
        return exact[:top]


FUNC_RE = re.compile(r"//\s*FUNCTION:\s*0x([0-9a-fA-F]+)")


def sources():
    """{va: (path, first line index, lines)} for every `// FUNCTION:` block in src/."""
    out = {}
    for f in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        ls = open(f, encoding="utf-8", errors="replace").read().splitlines()
        for i, l in enumerate(ls):
            m = FUNC_RE.search(l)
            if m:
                out[int(m.group(1), 16)] = (os.path.relpath(f, ROOT).replace(os.sep, "/"), i, ls)
    return out


def source_block(entry, cap=None):
    """The annotated definition from its `// FUNCTION:` line to its closing brace."""
    path, i, ls = entry
    depth, opened, j = 0, False, i + 1
    while j < len(ls):
        c = ls[j].split("//")[0]
        if not opened and (c.strip().startswith("HEADER_INLINE(") or FUNC_RE.search(ls[j])):
            # the body is a header inline: the annotation names it, the definition is in include/
            return ls[i:j + 1] if c.strip() else ls[i:j]
        depth += c.count("{") - c.count("}")
        opened = opened or "{" in c
        if opened and depth <= 0:
            break
        j += 1
    body = ls[i:j + 1]
    if cap and len(body) > cap:
        body = body[:cap - 1] + [f"    // ... {len(body) - cap + 1} more lines in {path}"]
    return body


_IDX = None


def _init(ops, status):
    global _IDX
    _IDX = Index(ops, status)


def _rank_matched(args):
    va, floor = args
    return va, _IDX.rank(va, top=5, floor=floor, pool=lambda v: _IDX.status.get(v) == "MATCH")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("vas", nargs="*")
    ap.add_argument("--top", type=int, default=5)
    ap.add_argument("--floor", type=float, default=None, help="minimum ratio (default 0.7; --all 0.8)")
    ap.add_argument("--source", action="store_true", help="print the source of the best MATCHing look-alike")
    ap.add_argument("--all", action="store_true", help="rank matched look-alikes for every function not matching yet")
    ap.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 2))
    a = ap.parse_args()
    ops, status = load_ops(), statuses()
    if a.all:
        floor = a.floor or 0.8
        todo = [v for v in ops if status.get(v) != "MATCH" and len(ops[v]) >= MIN_OPS]
        if a.jobs > 1:
            import multiprocessing
            with multiprocessing.Pool(a.jobs, _init, (ops, status)) as p:
                res = dict(p.map(_rank_matched, [(v, floor) for v in todo], chunksize=16))
        else:
            _init(ops, status)
            res = dict(map(_rank_matched, [(v, floor) for v in todo]))
        res = {v: r for v, r in res.items() if r}
        os.makedirs(OUT, exist_ok=True)
        json.dump({f"{v:#x}": [[f"{w:#x}", s, st] for w, s, st in r] for v, r in sorted(res.items())},
                  open(os.path.join(OUT, "ranking.json"), "w"), indent=0)
        nm = [v for v in todo if status.get(v) == "NONMATCHING"]
        hi = sum(1 for v in nm if res.get(v) and res[v][0][1] >= 0.9)
        some = sum(1 for v in nm if res.get(v))
        print(f"{len(todo)} game functions not matching yet ({len(nm)} NONMATCHING); "
              f"with a MATCHing look-alike: {hi} at >= 0.9, {some} at >= {floor}")
        print(f"wrote {os.path.relpath(os.path.join(OUT, 'ranking.json'), ROOT)}")
        return
    if not a.vas:
        ap.error("give VAs or --all")
    idx = Index(ops, status)
    src = sources() if a.source else {}
    for s in a.vas:
        va = int(s, 16)
        if va not in ops:
            print(f"{va:#x}: not a known game function start")
            continue
        r = idx.rank(va, a.top, a.floor or 0.7)
        print(f"{va:#x} ({len(ops[va])} insns, {status.get(va, 'not attempted')}):"
              + ("" if r else " no look-alike" + (" (too small)" if len(ops[va]) < MIN_OPS else "")))
        for w, sc, st in r:
            print(f"  {w:#x}  {sc:.3f}  {len(ops[w]):4} insns  {st}")
        best = next((w for w, _, st in r if st == "MATCH"), None)
        if a.source and best in src:
            print(f"\n  source of {best:#x} ({src[best][0]}:{src[best][1] + 1}):")
            print("\n".join("    " + l for l in source_block(src[best])))


if __name__ == "__main__":
    main()

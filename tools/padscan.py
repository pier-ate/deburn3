"""(k1) Which functions of a TU depend on the SYMBOL PAD: the number of symbols the linker has read before the TU's own.

Some LTCG ties (two reloads, the operand order of a sum) follow that number, modulo 64 (docs/research/batches/i9t.md,
tools/linkpad.py). In the harness the TU stands first on the link line, so its number is always the same and the harness
says MATCH; in the whole-program link the function then differs or not with every unrelated change in front of it. This tool
links the TU's harness objects with 0..63 data symbols IN FRONT of the TU (a pad behind it changes nothing) and scores every
function each time: a function whose score changes is a "flipper" and needs a source form that is 0 at EVERY pad.

usage:
  python tools/padscan.py <tu> [--va 0x..,0x..] [--step 1] [--jobs 3] [--all]
  python tools/padscan.py --spec FILE.py [variant ..] [--va ..] [--step 4]    source variants, src/ and harness/ untouched

<tu> is a path under src/ (render/carmeshdraw, with or without src/ and .cpp). FILE.py defines TU and
V = {name: [(file name, old text, new text), ..]} (each old text must occur once); `base` = the tree as it is.
Output per variant and function: how many pads give which score, and the scores in pad order. Without --va only the functions
that change are printed; --all prints also the functions with a constant score other than 0.
Scratch: build/padscan/ (deleted afterwards). About 0.3 s per link; the exit code is 1 if a printed function is not 0 at every pad.
"""
import argparse
import collections
import os
import runpy
import shlex
import shutil
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT


# ---------------------------------------------------------------- pure parts (tests: tools/test_padscan.py)
def norm_tu(s):
    s = s.replace("\\", "/")
    if s.startswith("src/"):
        s = s[4:]
    return s[:-4] if s.endswith(".cpp") else s


def apply_edits(text, edits):
    """`text` with every (old, new) replaced; ValueError if an old text does not occur exactly once."""
    for old, new in edits:
        n = text.count(old)
        if n != 1:
            raise ValueError("pattern occurs %d times: %r" % (n, old[:70]))
        text = text.replace(old, new)
    return text


def summary(per_pad, vas=None, show_all=False):
    """[(va, Counter, [score per pad])] of the functions to print. per_pad: [{va: score}] in pad order."""
    rows = []
    for va in sorted({v for r in per_pad for v in r}):
        s = [r.get(va) for r in per_pad]
        if vas is not None:
            if va not in vas:
                continue
        elif len(set(s)) == 1 and not (show_all and s[0] != 0):
            continue
        rows.append((va, collections.Counter(s), s))
    return rows


# ---------------------------------------------------------------- links
def run(tu, variants, step, jobs, vas, show_all):
    import escprune
    import harness
    import linkpad
    import tsweep
    import xdk
    src = os.path.join(ROOT, "src", tu + ".cpp")
    _rel, cases = tsweep.tu_cases(src)
    targets = harness.find_targets([src])
    flags = shlex.split(escprune.FLAGS)
    root = os.path.join(ROOT, "build", "padscan", "%s_%d" % (tu.replace("/", "__"), os.getpid()))
    shutil.rmtree(root, ignore_errors=True)
    os.makedirs(root)
    bad = False
    try:
        objs0 = tsweep.compile_all(cases, os.path.join(root, "obj"))
        sup = harness.build_support(root)
        lf = tsweep.link_extra(cases, "drv", 20, [])
        sc = tsweep.Scorer()
        pads = {}
        for n in range(0, 64, step):
            d = os.path.join(root, "pad%d" % n)
            os.makedirs(d)
            pads[n] = linkpad.build(d, n, flags, xdk.run) if n else None
        for name, edits in variants:
            vd = os.path.join(root, "v_" + name)
            os.makedirs(vd)
            objs = list(objs0)
            try:
                for base in sorted({f for f, _, _ in edits}):
                    k = next(i for i, c in enumerate(cases) if os.path.basename(c) == base)
                    text = apply_edits(open(cases[k], encoding="utf-8").read(), [(o, w) for f, o, w in edits if f == base])
                    c = os.path.join(vd, base)
                    open(c, "w", encoding="utf-8").write(text)
                    objs[k] = harness.compile_obj(c, escprune.FLAGS, os.path.join(vd, "v%d.obj" % k),
                                                  extra_includes=(os.path.dirname(cases[k]),))
            except (ValueError, StopIteration, harness.BuildError) as e:
                print("%-14s FAILED %s" % (name, str(e).strip()[-300:]), flush=True)
                continue

            def one(n):
                d = os.path.join(vd, "p%d" % n)
                os.makedirs(d)
                r = sc.score_dll(*harness.link_dll(([pads[n]] if pads[n] else []) + objs, sup, escprune.FLAGS, d, lf), targets)
                shutil.rmtree(d, ignore_errors=True)
                return r

            with ThreadPoolExecutor(jobs) as ex:
                per_pad = list(ex.map(one, sorted(pads)))
            rows = summary(per_pad, vas, show_all)
            if not rows:
                print("%-14s no function changes with the pad (%d pads, %d functions)" % (name, len(per_pad), len(per_pad[0])), flush=True)
            for va, cnt, s in rows:
                bad |= any(x != 0 for x in s)
                print("%-14s %#x %s | %s" % (name, va, dict(cnt), " ".join(str(x) for x in s)), flush=True)
    finally:
        shutil.rmtree(root, ignore_errors=True)
    return bad


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("args", nargs="*")
    ap.add_argument("--spec")
    ap.add_argument("--va")
    ap.add_argument("--step", type=int, default=1, help="1 (default) = all 64 pads; windows can be 1 pad wide (0xB4B10): use 4 only to rank")
    ap.add_argument("--jobs", type=int, default=3)
    ap.add_argument("--all", action="store_true")
    a = ap.parse_args(argv)
    vas = {int(v, 16) for v in a.va.split(",")} if a.va else None
    import contextlib
    import io

    class Quiet(io.TextIOBase):              # the scorer's `!! addresses map inconsistently` notes, once per link
        def write(self, s):
            return len(s)
    if a.spec:
        g = runpy.run_path(a.spec)
        v = dict(g["V"])
        v.setdefault("base", [])
        todo = [(norm_tu(g["TU"]), [(n, v[n]) for n in (a.args or v)])]
    elif a.args:
        todo = [(norm_tu(t), [("base", [])]) for t in a.args]
    else:
        ap.error("a TU or --spec is needed")
    rc, out, real_print = 0, sys.stdout, print
    globals()["print"] = lambda *x, **k: real_print(*x, **{**k, "file": out})
    with contextlib.redirect_stdout(Quiet()):
        for tu, variants in todo:
            if len(todo) > 1:
                print("==", tu, flush=True)
            rc |= run(tu, variants, a.step, a.jobs, vas, a.all)
    return int(rc)


if __name__ == "__main__":
    sys.exit(main())

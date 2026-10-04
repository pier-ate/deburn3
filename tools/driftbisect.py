"""Find the commit that broke each drifted function (annotated as matching, harness now differs).

usage: python tools/driftbisect.py [--log build/progress_full.log] [--jobs 3] [TU-substring ...]

Reads the DRIFT lines that tools/progress.py prints, groups them by TU, and for each TU binary-searches the
first-parent history between the last commit that edited the TU's src file (assumed good: that is when the
agent annotated it) and HEAD. Each step checks the TU out in a scratch git worktree under build/bisect/ and
runs the harness on it. The untracked inputs (orig/, sdk/, build/map/) are linked in with directory junctions
(Windows; symlinks elsewhere). No inference: this replaces hand-bisecting with a script.

Output, per TU: the first bad commit and its subject, or "already failing at <good>" (the annotation never
held, or the harness changed before it), or "not reproduced" (matches at HEAD in a clean checkout: the drift
came from uncommitted work in the main tree).
"""
import argparse
import collections
import concurrent.futures
import glob
import os
import queue
import re
import shutil
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
LINKS = ["orig", "sdk", os.path.join("build", "map")]


def git(*a, cwd=ROOT):
    return subprocess.run(["git", *a], cwd=cwd, capture_output=True, text=True, check=True).stdout.strip()


def link(dst, src):
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    if os.path.exists(dst):
        return
    if os.name == "nt":
        subprocess.run(["cmd", "/c", "mklink", "/J", dst, src], capture_output=True, check=True)
    else:
        os.symlink(src, dst)


def make_tree(n):
    d = os.path.join(ROOT, "build", "bisect", f"wt{n}")
    if not os.path.exists(os.path.join(d, ".git")):
        if os.path.exists(d):
            shutil.rmtree(d)
        git("worktree", "add", "--detach", d, "HEAD")
    for l in LINKS:
        link(os.path.join(d, l), os.path.join(ROOT, l))
    return d


def check(tree, commit, tu, vas):
    """True if every VA in vas matches at commit."""
    git("checkout", "--detach", "-q", "-f", commit, cwd=tree)
    tu = os.path.normpath(tu)       # mixed '/' and '\' made the driver appear twice in cases (built twice: every
    src = os.path.join(tree, "src", tu)  # check failed, so every verdict was "already failing"; fixed 2026-10-04)
    if not os.path.exists(src):
        return False
    base = os.path.join(tree, "harness", os.path.splitext(tu)[0])
    cases = [src, base + ".drv.cpp"] + sorted(set(glob.glob(base + ".*.cpp")) - {base + ".drv.cpp"})
    cases = [c for c in cases if os.path.exists(c)]
    r = subprocess.run([sys.executable, os.path.join(tree, "tools", "harness.py"), *cases, "--flags", FLAGS],
                       cwd=tree, capture_output=True, text=True)
    ok = {int(m.group(1), 16) for m in re.finditer(r"^\s*(0x[0-9a-f]+) .*: MATCH$", r.stdout, re.M)}
    return all(v in ok for v in vas)


POOL = queue.Queue()


def bisect(tu, vas):
    n = POOL.get()
    try:
        return _bisect(make_tree(n), tu, vas)
    finally:
        POOL.put(n)


def _bisect(tree, tu, vas):
    good = git("log", "-1", "--format=%H", "--", "src/" + tu)
    revs = git("rev-list", "--first-parent", "--reverse", f"{good}..HEAD").split()
    # the main tree's HEAD as a SHA: "HEAD" inside the scratch worktree is its own stale detached checkout
    if check(tree, git("rev-parse", "HEAD"), tu, vas):
        return tu, vas, "not reproduced (matches at HEAD in a clean checkout: uncommitted work in the main tree)"
    if not check(tree, good, tu, vas):
        return tu, vas, f"already failing at its last edit {good[:7]} ({git('log', '-1', '--format=%s', good)[:70]})"
    lo, hi = 0, len(revs) - 1                      # revs[hi] (HEAD) is bad; find the first bad
    while lo < hi:
        mid = (lo + hi) // 2
        if check(tree, revs[mid], tu, vas):
            lo = mid + 1
        else:
            hi = mid
    c = revs[lo]
    return tu, vas, f"first bad {c[:7]} {git('log', '-1', '--format=%s', c)[:90]}"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("filters", nargs="*")
    ap.add_argument("--log", default=os.path.join(ROOT, "build", "progress_full.log"))
    ap.add_argument("--jobs", type=int, default=3)
    a = ap.parse_args()
    drift = collections.defaultdict(list)
    for l in open(a.log, encoding="utf-8", errors="replace"):
        m = re.match(r"DRIFT (\S+) (0x[0-9a-f]+): .*harness says differs", l)
        if m and (not a.filters or any(f in m.group(1).replace("\\", "/") for f in a.filters)):
            drift[m.group(1).replace("\\", "/")].append(int(m.group(2), 16))
    for n in range(a.jobs):
        POOL.put(n)
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
        futs = [ex.submit(bisect, tu, vas) for tu, vas in sorted(drift.items())]
        for f in futs:
            tu, vas, res = f.result()
            print(f"{tu:45} {len(vas):2} fn  {res}", flush=True)


if __name__ == "__main__":
    main()

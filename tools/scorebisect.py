"""Find the commit that made a NONMATCHING function's score worse (esc336).

usage: python tools/scorebisect.py <good-commit> tu:va [tu:va ...]
  e.g. python tools/scorebisect.py 6a222936 render/carmeshdraw:0x2ef90 hud/hudcomponent:0x4da90

Binary-searches the first-parent commits good..HEAD per TU. Each step extracts that commit's src/, include/,
harness/ and config/ with `git archive` into build/scorebisect/t_<commit>/ (no worktree, no checkout, no
junctions) and runs the CURRENT tools/harness.py on it ($B3_SRC_ROOT) with the same file set and flags as
build/scoreall.py (src + harness/<tu>.drv.cpp + harness/<tu>.*.cpp, --score all). Tool changes therefore drop out
and only source changes are bisected. A step counts as bad when its score is above the midpoint of the good and
HEAD scores. Up to four TUs run in parallel; one TU per tu:va (two VAs of one TU would share a build folder).
The scratch trees are ~31 MB each; delete build/scorebisect/ when done.
Prints "FIRST BAD <tu> <va>: <commit> (<good>-><head>; trail) <subject>" per TU.
"""
import glob
import io
import os
import re
import subprocess
import sys
import tarfile
import threading
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
SCRATCH = os.path.join(ROOT, "build", "scorebisect")
_locks = {}
_glock = threading.Lock()


def tree(c):
    with _glock:
        lk = _locks.setdefault(c, threading.Lock())
    with lk:
        t = os.path.join(SCRATCH, "t_" + c[:8])
        if not os.path.isdir(os.path.join(t, "src")):
            os.makedirs(t, exist_ok=True)
            data = subprocess.run(["git", "archive", c, "src", "include", "harness", "config"], cwd=ROOT,
                                  capture_output=True, check=True).stdout
            tarfile.open(fileobj=io.BytesIO(data)).extractall(t, filter="fully_trusted")
        return t


def score(c, tu, va):
    t = tree(c)
    base = os.path.join(t, "harness", tu)
    cases = [os.path.normpath(x) for x in [os.path.join(t, "src", tu + ".cpp"), base + ".drv.cpp"] +
             sorted(glob.glob(base + ".*.cpp"))]
    cases = [x for i, x in enumerate(cases) if os.path.exists(x) and x not in cases[:i]]
    env = dict(os.environ, B3_SRC_ROOT=t, B3_INPUT_ROOT=ROOT)
    r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "harness.py")] + cases +
                       ["--flags", FLAGS, "--score", "all", "--no-datacheck"], capture_output=True, text=True,
                       cwd=t, env=env, timeout=int(os.environ.get("SCOREBISECT_TIMEOUT", "230")))   # esc457: loaded machines
    for line in r.stdout.splitlines():
        m = re.match(r"\s*(0x[0-9a-fA-F]+)\s+(\d+)\s*$", line)
        if m and int(m.group(1), 16) == int(va, 16):
            return int(m.group(2))
    return None


def bisect(commits, tu, va):
    lo, hi = 0, len(commits) - 1
    s_lo, s_hi = score(commits[lo], tu, va), score(commits[hi], tu, va)
    print(f"{tu} {va}: good {commits[lo][:8]}={s_lo} head={s_hi}", flush=True)
    if s_lo is None or s_hi is None or s_hi <= s_lo:
        return f"{tu} {va}: no regression reproduced ({s_lo} -> {s_hi})"
    thr = (s_lo + s_hi) / 2
    trail = []
    while hi - lo > 1:
        mid = (lo + hi) // 2
        s = score(commits[mid], tu, va)
        trail.append(f"{commits[mid][:8]}={s}")
        if s is not None and s < thr:
            lo = mid
        else:
            hi = mid
    subj = subprocess.run(["git", "log", "-1", "--format=%s", commits[hi]], cwd=ROOT, capture_output=True,
                          text=True).stdout.strip()[:90]
    return f"FIRST BAD {tu} {va}: {commits[hi][:8]} ({s_lo}->{s_hi}; {' '.join(trail)}) {subj}"


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    good = sys.argv[1]
    jobs = [a.rsplit(":", 1) for a in sys.argv[2:]]
    commits = subprocess.run(["git", "rev-list", "--first-parent", "--reverse", good + "..HEAD"], cwd=ROOT,
                             capture_output=True, text=True, check=True).stdout.split()
    commits = [good] + commits
    with ThreadPoolExecutor(4) as ex:
        for res in ex.map(lambda j: bisect(commits, *j), jobs):
            print(res, flush=True)


if __name__ == "__main__":
    main()

"""Run harness cases under a matrix of compiler flag sets (flags investigation).

usage: python research/phase1/harness/flags/run_matrix.py [case.cpp ...] [--keys base,Ox,...] [--per-target]

With no cases, runs every flags_*.cpp next to this script. Each (case, flag set) pair is built
from a temporary copy named <case>__<key>.cpp, so builds land in build/harness/<case>__<key>/
and can run in parallel. Prints matched/total per case and flag set; --per-target also prints
which targets broke.

See docs/research/flags-investigation.md for the results.
"""
import argparse
import concurrent.futures as cf
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
B = "/G6 /GF /Gy /arch:SSE /GL"
SETS = {
    "base":   f"/O2 /Ob1 {B}",
    "Ox":     f"/Ox /Ob1 {B}",
    "OxBare": "/Ox /Ob1 /G6 /arch:SSE /GL",            # /Ox without /GF /Gy
    "G5":     "/O2 /Ob1 /G5 /GF /Gy /arch:SSE /GL",
    "GB":     "/O2 /Ob1 /GB /GF /Gy /arch:SSE /GL",
    "G7":     "/O2 /Ob1 /G7 /GF /Gy /arch:SSE /GL",
    "Op":     f"/O2 /Ob1 {B} /Op",
    "Oy-":    f"/O2 /Ob1 {B} /Oy-",
    "Ob2":    f"/O2 /Ob2 {B}",
    "Ob2ni":  f"/O2 /Ob2 {B} /DNOINL=__declspec(noinline)",
    "Ob1ni":  f"/O2 /Ob1 {B} /DNOINL=__declspec(noinline)",
    "Os":     f"/O2 /Os /Ob1 {B}",
    "J":      f"/O2 /Ob1 {B} /J",
    "Oa":     f"/O2 /Ob1 {B} /Oa",
    "Ow":     f"/O2 /Ob1 {B} /Ow",
    "Oi-":    f"/O2 /Ob1 {B} /Oi-",
    "Zp4":    f"/O2 /Ob1 {B} /Zp4",
    "Zp16":   f"/O2 /Ob1 {B} /Zp16",
    "noSSE":  "/O2 /Ob1 /G6 /GF /Gy /GL",
    "EHsc":   f"/O2 /Ob1 {B} /EHsc",
    "GS":     f"/O2 /Ob1 {B} /GS",
}


def run(tmp, case, key):
    name = os.path.splitext(os.path.basename(case))[0]
    copy = os.path.join(tmp, f"{name}__{re.sub('[^A-Za-z0-9]', '_', key)}.cpp")
    shutil.copy(case, copy)
    r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "harness.py"), copy, "--flags", SETS[key]],
                       capture_output=True, text=True, cwd=ROOT)
    m = re.search(r"(\d+)/(\d+) matched", r.stdout)
    broke = re.findall(r"^\s+0x[0-9a-f]+ (\S+): (?:differs|symbol)", r.stdout, re.M)
    return case, key, (f"{m.group(1)}/{m.group(2)}" if m else "ERR"), broke


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cases", nargs="*")
    ap.add_argument("--keys", default=",".join(SETS))
    ap.add_argument("--per-target", action="store_true")
    args = ap.parse_args()
    cases = args.cases or sorted(glob.glob(os.path.join(HERE, "flags_*.cpp")))
    keys = args.keys.split(",")
    res = {}
    with tempfile.TemporaryDirectory() as tmp, cf.ThreadPoolExecutor(8) as ex:
        jobs = [ex.submit(run, tmp, c, k) for c in cases for k in keys]
        for j in jobs:
            c, k, s, broke = j.result()
            res[(c, k)] = (s, broke)
    w = max(len(os.path.basename(c)) for c in cases) - 2
    print("case".ljust(w) + "".join(k.rjust(7) for k in keys))
    for c in cases:
        print(os.path.basename(c)[:-4].ljust(w) + "".join(res[(c, k)][0].rjust(7) for k in keys))
    if args.per_target:
        for c in cases:
            for k in keys:
                if res[(c, k)][1]:
                    print(f"{os.path.basename(c)} {k}: {' '.join(res[(c, k)][1])}")


if __name__ == "__main__":
    main()

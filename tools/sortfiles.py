"""Put the functions of our source files into address order, a file at a time, and keep only what still matches (q5x).

usage: python tools/sortfiles.py [--only TEXT] [--skip TEXT ..] [--limit N] [FILE.cpp ..]     # without files: config/xcu/file_sort.csv

For each file: tools/funcsort.py's order is written, then tools/progress.py --no-map builds the file and every harness that includes it. All
functions must match, else the old text goes back. A file somebody changed while its builds ran is left as it is and reported (LOOK).
Log: build/reports/sortfiles.tsv (file, result, functions out of order, reason).
"""
import csv
import glob
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import filemerge  # noqa: E402
from filesplit import rd, stem, wr  # noqa: E402
from funcsort import resort  # noqa: E402


def hosts(tu):
    """the harnesses that hold the file: its own and each one with a driver that includes the source"""
    pat = re.compile(r'#\s*include\s+"[./]*src/%s\.cpp"' % re.escape(tu))
    h = [tu]
    for p in glob.glob(os.path.join(ROOT, "harness", "**", "*.cpp"), recursive=True):
        if pat.search(rd(p)):
            h.append(os.path.relpath(os.path.join(os.path.dirname(p), os.path.basename(p).split(".")[0]), os.path.join(ROOT, "harness")).replace("\\", "/"))
    return [x for x in dict.fromkeys(h) if os.path.exists(os.path.join(ROOT, "src", x + ".cpp"))]


def one(path):
    p = os.path.join(ROOT, path)
    old = rd(p)
    try:
        new, moved = resort(old.replace("\r\n", "\n"))
    except Exception as e:
        return "REFUSED", 0, "%s: %s" % (type(e).__name__, e)
    if not moved:
        return "SORTED", 0, ""
    if "\r\n" in old:
        new = new.replace("\n", "\r\n")
    wr(p, new)
    bad = ""
    try:
        for tu in hosts(stem(path)):
            ok, say = filemerge.build(tu)
            if not ok:
                bad = say
                break
    except BaseException as e:
        bad = type(e).__name__
        if not isinstance(e, Exception):
            wr(p, old)
            raise
    if not bad:
        return "OK", moved, ""
    if rd(p) != new:
        return "LOOK", moved, "changed by somebody during the builds: " + bad
    wr(p, old)
    return "BACK", moved, bad


def main(argv):
    val = lambda k: [argv[i + 1] for i, a in enumerate(argv) if a == k]
    files = [a for i, a in enumerate(argv) if a.endswith(".cpp") and (i == 0 or argv[i - 1] not in ("--only", "--skip"))]
    if not files:
        with open(os.path.join(ROOT, "config", "xcu", "file_sort.csv"), encoding="utf-8") as f:
            files = [q["file"] for q in csv.DictReader(f)]
    files = [p for p in files if all(t in p for t in val("--only")) and not any(t in p for t in val("--skip")) and os.path.exists(os.path.join(ROOT, p))]
    n = {}
    for p in files[:int((val("--limit") or ["9999"])[0])]:
        r, moved, why = one(p)
        n[r] = n.get(r, 0) + 1
        print("%-8s %-50s %3d %s" % (r, p[4:], moved, why[:160]), flush=True)
        with open(os.path.join(ROOT, "build", "reports", "sortfiles.tsv"), "a", encoding="utf-8") as f:
            f.write("\t".join([p, r, str(moved), why]) + "\n")
    print(n, "done", flush=True)


if __name__ == "__main__":
    main(sys.argv[1:])

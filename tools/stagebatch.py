"""Stage one integrated batch's files for commit, and nothing another in-flight agent is editing.

usage: python tools/stagebatch.py <batch-name> [--dry-run] [extra paths...]

With 8+ agents running at once, `git add src harness include` would sweep up other batches' half-finished edits, and
hand-picked path lists missed files (p190's screenmgr.h, p170's new harness files). This stages:
  - the batch's TUs (build/batch_<name>.json) and every harness/<tu>.* file that changed or is new;
  - docs/research/batches/<name>.md and config/symbols.csv;
  - any changed include/, harness/ or src/ path the report names (agents list their header edits as merge items);
  - extra paths given on the command line.
It warns about any staged file that another in-flight batch also holds (its TU list or its report).
"""
import json
import os
import re
import subprocess
import sys
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))


def git(*a):
    return subprocess.run(["git", *a], cwd=ROOT, capture_output=True, text=True).stdout


def changed_paths():
    out = set()
    for l in git("status", "--porcelain", "--untracked-files=all").splitlines():
        p = l[3:].strip().strip('"').replace("\\", "/")
        if " -> " in p:
            p = p.split(" -> ")[1]
        if l[:2].strip() != "D":
            out.add(p)
    return out


def tus_of(b):
    f = os.path.join(ROOT, "build", f"batch_{b}.json")
    return {r["tu"] for r in json.load(open(f))} if os.path.exists(f) else set()


def own_paths(b, changed, tus=None):
    """The changed paths batch b owns: its TUs, their harness files, and paths its report names."""
    out = set()
    for tu in (tus_of(b) if tus is None else tus):
        stem = tu[len("src/"):-len(".cpp")]
        out |= {p for p in changed if p == tu or p.startswith(f"harness/{stem}.")}
    rep = os.path.join(ROOT, "docs", "research", "batches", f"{b}.md")
    if not os.path.exists(rep):
        rep = os.path.join(ROOT, "build", "reports", f"{b}.txt")
    if os.path.exists(rep):
        txt = open(rep, encoding="utf-8", errors="replace").read()
        out |= {p for p in re.findall(r"(?<![\w/])((?:include|harness|src)/[\w./-]+\.(?:h|inc|cpp))", txt) if p in changed}
    return out


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    name, extra = args[0], args[1:]
    dry = "--dry-run" in sys.argv
    changed = changed_paths()
    mine = own_paths(name, changed)
    for p in (f"docs/research/batches/{name}.md", "config/symbols.csv"):
        if p in changed:
            mine.add(p)
    mine |= {e.replace("\\", "/") for e in extra}
    # other in-flight batches (cut in the last 12 h, no filed report): flag overlaps
    for f in os.listdir(os.path.join(ROOT, "build")):
        b = f[len("batch_"):-len(".json")] if f.startswith("batch_") and f.endswith(".json") else None
        if not b or b == name or os.path.exists(os.path.join(ROOT, "docs", "research", "batches", b + ".md")):
            continue
        if time.time() - os.path.getmtime(os.path.join(ROOT, "build", f)) > 12 * 3600:
            continue
        both = mine & own_paths(b, changed)
        if both:
            print(f"WARNING: also held by in-flight {b}: {', '.join(sorted(both))}")
    for p in sorted(mine):
        print("  " + p)
    if mine and not dry:
        subprocess.run(["git", "add", "--", *sorted(mine)], cwd=ROOT)
    print(f"{'would stage' if dry else 'staged'} {len(mine)} file(s) for {name}")


if __name__ == "__main__":
    main()

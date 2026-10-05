"""Try the game's LTCG inliner thresholds on every harness driver that doesn't set them yet (esc27/esc31).

usage: python tools/t56sweep.py [--jobs 6] [--apply] [path-filter]

For each src/ TU with a driver that has no `/d2:` HARNESS-LINK line and no uncommitted edits (src or harness),
runs the TU's harness twice: as is, and with $HARNESS_LINKFLAGS=/d2:"-inlT56 -inlfcsw20". A TU gains the
flag only if every function that matched before still matches and at least one more matches. With --apply
the line `// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"` is added at the top of its driver; without it, the
gains are only printed. One line per TU; the summary at the end lists the TUs changed and the VAs gained.
Harness MATCHes are evidence only (rule-byte-identical-proof).
"""
import argparse
import glob
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
T56 = '/d2:"-inlT56 -inlfcsw20"'
LINE = '// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"\n'


def files_of(src):
    rel = os.path.relpath(src, os.path.join(ROOT, "src"))
    base = os.path.join(ROOT, "harness", os.path.splitext(rel)[0])
    drv = base + ".drv.cpp"
    extras = [e for e in sorted(glob.glob(base + ".*.cpp")) if e != drv]
    return rel, drv, [src, drv] + extras


def run(files, extra_env):
    env = dict(os.environ, **extra_env)
    r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "harness.py"), *files, "--flags", FLAGS],
                       capture_output=True, text=True, cwd=ROOT, env=env)
    return {m.group(1): m.group(2) for m in
            re.finditer(r"^\s+(0x[0-9a-f]+) \S+: (MATCH|differs)", r.stdout, re.M)}


def one(src):
    rel, drv, files = files_of(src)
    # both runs share build/harness/<tu>, so they go one after the other
    before = run(files, {"HARNESS_LINKFLAGS": ""})
    if not before:
        return rel, drv, None, "no results (build failure?)"
    after = run(files, {"HARNESS_LINKFLAGS": T56})
    if not after:
        return rel, drv, None, "flagged build failed"
    mb = {v for v, s in before.items() if s == "MATCH"}
    ma = {v for v, s in after.items() if s == "MATCH"}
    lost, gained = mb - ma, ma - mb
    if lost:
        return rel, drv, None, f"{len(mb)} -> {len(ma)}, would lose {', '.join(sorted(lost))}"
    if not gained:
        return rel, drv, None, f"{len(mb)} unchanged"
    return rel, drv, sorted(gained), f"{len(mb)} -> {len(ma)}: +{', '.join(sorted(gained))}"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("filter", nargs="?", default="")
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--apply", action="store_true")
    a = ap.parse_args()
    dirty = {l[3:].strip().replace("\\", "/") for l in subprocess.run(
        ["git", "status", "--porcelain", "--", "src", "harness"], capture_output=True, text=True,
        cwd=ROOT).stdout.splitlines()}
    # TUs held by in-flight batches (cut, no docs/research/batches/<b>.md yet) are off limits too
    import json
    for f in os.listdir(os.path.join(ROOT, "build")):
        if f.startswith("batch_") and f.endswith(".json") and \
                not os.path.exists(os.path.join(ROOT, "docs", "research", "batches", f[6:-5] + ".md")):
            dirty |= {r["tu"] for r in json.load(open(os.path.join(ROOT, "build", f)))}
    todo = []
    for src in sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)):
        rel, drv, files = files_of(src)
        if a.filter and a.filter not in rel.replace("\\", "/"):
            continue
        if not os.path.exists(drv) or "FUNCTION:" not in open(src, encoding="utf-8", errors="replace").read():
            continue
        if any(re.search(r"HARNESS-LINK:.*?/d2:", open(f, encoding="utf-8", errors="replace").read()) for f in files[1:]):
            continue
        if any(os.path.relpath(f, ROOT).replace("\\", "/") in dirty for f in files):
            print(f"skip {rel}: uncommitted edits", flush=True)
            continue
        todo.append(src)
    print(f"{len(todo)} TUs to try", flush=True)
    changed = []
    with ThreadPoolExecutor(a.jobs) as ex:
        for rel, drv, gained, msg in ex.map(one, todo):
            print(f"{rel}: {msg}", flush=True)
            if gained:
                changed.append((rel, gained))
                if a.apply:
                    s = open(drv, encoding="utf-8", errors="replace", newline="").read()
                    nl = "\r\n" if "\r\n" in s else "\n"
                    open(drv, "w", encoding="utf-8", newline="").write(LINE.replace("\n", nl) + s)
    print(f"\n{len(changed)} TUs gain matches ({sum(len(g) for _, g in changed)} functions)"
          + ("" if a.apply else "; rerun with --apply to add the line"))
    for rel, g in changed:
        print(f"  {rel}: {' '.join(g)}")


if __name__ == "__main__":
    main()

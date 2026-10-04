"""Matching progress over the game source tree.

usage: python tools/progress.py [--jobs N] [--json build/progress.json] [path-filter]

For every src/**/*.cpp with `// FUNCTION:` annotations, runs tools/harness.py on
the source file plus its driver harness/<same path>.drv.cpp (and any
harness/<same path>.*.cpp stand-ins). Reports per-file and overall matched
functions and bytes, against the game totals from build/map/functions.csv
(game code is 0x11000-0x1CF05E).
"""
import argparse
import concurrent.futures
import csv
import glob
import json
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
GAME = (0x11000, 0x1CF05E)


def run_one(src):
    rel = os.path.relpath(src, os.path.join(ROOT, "src"))
    base = os.path.join(ROOT, "harness", os.path.splitext(rel)[0])
    extras = sorted(glob.glob(base + ".*.cpp"))
    drv = base + ".drv.cpp"
    files = [src] + ([drv] if os.path.exists(drv) else []) + [e for e in extras if e != drv]
    r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "harness.py"), *files, "--flags", FLAGS],
                       capture_output=True, text=True, cwd=ROOT)
    res = {}
    for m in re.finditer(r"^\s+(0x[0-9a-f]+) (\S+): (MATCH|differs|symbol not found|symbol ambiguous.*)$", r.stdout, re.M):
        res[int(m.group(1), 16)] = m.group(3).split(":")[0]
    # harness.py exits 1 both for "some target differs" and for a failed build, so a TU with annotations
    # but no per-function results is a build failure (it used to show as a silent 0/0: p33_fe broke 5 TUs)
    err = None if res else (r.stdout + r.stderr)[-2000:]
    return rel, res, err


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("filter", nargs="?", default="")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--json", default=os.path.join(ROOT, "build", "progress.json"))
    a = ap.parse_args()
    sizes = {int(r["va"], 16): int(r["size"]) for r in csv.DictReader(open(os.path.join(ROOT, "build", "map", "functions.csv")))}
    game = {va: sz for va, sz in sizes.items() if GAME[0] <= va < GAME[1]}
    # skip the permuter's temporary _variant_*.cpp files (they appear and vanish mid-run)
    srcs = [s for s in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)
            if not os.path.basename(s).startswith("_variant_")
            and a.filter in s.replace("\\", "/") and "FUNCTION:" in open(s, encoding="utf-8", errors="replace").read()]
    report = {}
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
        for rel, res, err in ex.map(run_one, srcs):
            report[rel] = dict(results={f"{k:#010x}": v for k, v in res.items()}, error=err)
            ok = [va for va, v in res.items() if v == "MATCH"]
            print(f"{rel:60} {len(ok):4}/{len(res):<4} matched" + (f"  ERROR: {next((l for l in reversed(err.splitlines()) if 'error' in l.lower()), err.strip().splitlines()[-1] if err.strip() else '?')[:160]}" if err else ""))
    # drift: functions annotated as matching (no NONMATCHING note) whose harness result isn't MATCH. They went
    # unnoticed (C_vt_003ABF94: 6 annotated, 1 matching) because nothing compared the two.
    drift = []
    for s in srcs:
        rel = os.path.relpath(s, os.path.join(ROOT, "src"))
        res = report[rel]["results"]
        for m in re.finditer(r"//\s*FUNCTION:\s*(0x[0-9a-fA-F]+)([^\n]*)", open(s, encoding="utf-8", errors="replace").read()):
            key = f"{int(m.group(1), 16):#010x}"
            if "NONMATCHING" not in m.group(2) and res.get(key, "MATCH") != "MATCH":
                drift.append((rel, key, res[key]))
    for rel, key, v in drift:
        print(f"DRIFT {rel} {key}: annotated as matching, harness says {v}")
    # a filtered run merges into the existing JSON, so it stays a whole-tree record (files that no longer exist drop out)
    if a.filter and os.path.exists(a.json):
        try:
            old = json.load(open(a.json))["files"]
        except (ValueError, KeyError):
            old = {}
        live = {os.path.relpath(s, os.path.join(ROOT, "src")) for s in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)}
        report = {k: v for k, v in old.items() if k in live} | report
    matched = {int(va, 16) for f in report.values() for va, v in f["results"].items() if v == "MATCH"}
    attempted = {int(va, 16) for f in report.values() for va in f["results"]}
    mb = sum(game.get(v, 0) for v in matched)
    tb = sum(game.values())
    scope = "whole tree, merged with build/progress.json" if a.filter else "whole tree"
    print(f"\nfunctions: {len(matched)} matched / {len(attempted)} attempted / {len(game)} game "
          f"({100 * len(matched) / len(game):.2f}%)   bytes: {mb} / {tb} ({100 * mb / tb:.2f}%)   [{scope}]")
    os.makedirs(os.path.dirname(a.json), exist_ok=True)
    tmp = f"{a.json}.{os.getpid()}"
    json.dump(dict(files=report, matched=len(matched), game_functions=len(game), matched_bytes=mb, game_bytes=tb),
              open(tmp, "w"), indent=1)
    os.replace(tmp, a.json)

if __name__ == "__main__":
    main()

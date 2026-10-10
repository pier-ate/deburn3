"""Find harness escape/pin entries that cost matches (M29: one over-escaping `&g_lobbyRecord` pin cost 11 functions).

usage: python tools/escapesweep.py [TU-substring ...] [--apply] [--max-entries 24] [--time-limit SECONDS]

A harness driver keeps globals alive with arrays like `void *volatile harness_escape[] = { &g_a, g_b, ... };`.
An entry that escapes a global the game's code never lets escape changes how the compiler treats it (it must assume
the global can change behind any call), which can cost register allocation and store order in every function using it.

For each TU that has a driver with such arrays and at least one non-matching function, this removes one array entry
at a time, re-runs `tools/progress.py --force <tu>` and compares the per-function results with the baseline:
  * GAIN: more functions match and none that matched stops matching;
  * ties and losses are discarded.
Without --apply, the driver is always restored and the gains are only reported. With --apply, every GAIN entry is
removed (one at a time, greedily, re-checked against the new baseline). A removal that breaks the build simply
scores 0 and is discarded.

TUs with uncommitted changes (an agent may be editing them) are skipped. Results: build/escapesweep/results.csv
(resumable: TUs already in it are skipped) and build/escapesweep/log.txt. The ledger (build/progress.json) ends
up with each TU's final (baseline or improved) results, because the last progress run per TU is on the final driver.
This is a committed bulk-rewrite script, so it edits harness/ files directly.
"""
import argparse
import csv
import json
import os
import re
import subprocess
import sys
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "build", "escapesweep")
ARRAY = re.compile(r"(void\s*\*\s*volatile\s+\w+\s*\[\s*\]\s*=\s*\{)([^}]*)(\})")


def log(msg):
    line = f"[{time.strftime('%H:%M:%S')}] {msg}"
    print(line, flush=True)
    with open(os.path.join(OUT, "log.txt"), "a", encoding="utf-8") as f:
        f.write(line + "\n")


def results(tu):
    """Per-function results for src/<tu>.cpp after a forced progress run, or None if the build failed."""
    r = subprocess.run([sys.executable, "tools/progress.py", "--no-map", "--force", f"{tu}.cpp"], cwd=ROOT,
                       capture_output=True, text=True, timeout=900)
    led = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    e = led["files"].get(tu.replace("/", os.sep) + ".cpp") or led["files"].get(tu + ".cpp")
    if not e or e.get("error"):
        return None
    return {va for va, v in e["results"].items() if v == "MATCH"}, set(e["results"])


def entries(text):
    """[(array match start, entry text, entry span in text)] for every entry of every escape array."""
    out = []
    for m in ARRAY.finditer(text):
        body_start = m.start(2)
        pos = 0
        for part in m.group(2).split(","):
            s = part.strip()
            if s:
                off = body_start + pos + part.index(s)
                out.append((s, off, off + len(s)))
            pos += len(part) + 1
    return out


def without(text, span):
    """text with the entry at span removed, along with one adjacent comma."""
    a, b = span
    rest = text[b:]
    m = re.match(r"\s*,", rest)
    if m:
        return text[:a] + rest[m.end():].lstrip(" ")
    head = text[:a]
    m = re.search(r",\s*$", head)
    return (head[:m.start()] if m else head) + rest


def write(path, text, tries=20):
    """Write a driver, retrying while another process (a compiler, an indexer) holds the file open."""
    for i in range(tries):
        try:
            with open(path, "w", encoding="utf-8", newline="") as f:
                f.write(text)
            return
        except PermissionError:
            if i == tries - 1:
                raise
            time.sleep(1.5)


def busy_paths():
    r = subprocess.run(["git", "status", "--porcelain"], cwd=ROOT, capture_output=True, text=True)
    return {l[3:].strip().replace("\\", "/") for l in r.stdout.splitlines()}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("filters", nargs="*")
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--max-entries", type=int, default=24, help="skip drivers with more entries than this")
    ap.add_argument("--time-limit", type=float, default=0, help="stop starting new TUs after this many seconds")
    a = ap.parse_args()
    os.makedirs(OUT, exist_ok=True)
    resf = os.path.join(OUT, "results.csv")
    done = {r["tu"] for r in csv.DictReader(open(resf))} if os.path.exists(resf) else set()
    led = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    t0 = time.time()
    todo = []
    for rel, e in sorted(led.items()):
        tu = rel.replace("\\", "/")[:-4]
        drv = os.path.join(ROOT, "harness", tu + ".drv.cpp")
        if tu in done or not os.path.exists(drv) or (a.filters and not any(f in tu for f in a.filters)):
            continue
        res = e.get("results") or {}
        if not res or all(v == "MATCH" for v in res.values()):
            continue
        n = len(entries(open(drv, encoding="utf-8", errors="replace").read()))
        if 0 < n <= a.max_entries:
            todo.append((tu, n))
    log(f"{len(todo)} TUs to sweep ({sum(n for _, n in todo)} entries)")
    for tu, _ in todo:
        if a.time_limit and time.time() - t0 > a.time_limit:
            log("time limit reached")
            break
        drv_rel = f"harness/{tu}.drv.cpp"
        if {drv_rel, f"src/{tu}.cpp"} & busy_paths():
            log(f"{tu}: busy (uncommitted changes), skipped")
            continue
        drv = os.path.join(ROOT, drv_rel)
        orig = open(drv, encoding="utf-8", newline="").read()
        cur = orig
        gains = []
        try:
            base = results(tu)
            if base is None:
                log(f"{tu}: baseline build failed, skipped")
                continue
            log(f"{tu}: baseline {len(base[0])}/{len(base[1])}")
            i = 0
            while i < len(entries(cur)):
                name, s, e_ = entries(cur)[i]
                trial = without(cur, (s, e_))
                write(drv, trial)
                r = results(tu)
                lost = (base[0] - r[0]) if r else base[0]
                won = (r[0] - base[0]) if r else set()
                if r and won and not lost:
                    log(f"{tu}: GAIN removing {name}: +{len(won)} {sorted(won)}")
                    gains.append((name, sorted(won)))
                    if a.apply:
                        cur, base = trial, r
                        continue            # the next entry now sits at index i
                i += 1
        finally:
            write(drv, cur)
            results(tu)                     # the ledger ends with this TU's final driver
        new = not os.path.exists(resf)
        with open(resf, "a", newline="") as f:
            w = csv.writer(f)
            if new:
                w.writerow(["tu", "gains", "applied"])
            w.writerow([tu, "; ".join(f"{n} -> {' '.join(v)}" for n, v in gains), "yes" if a.apply and gains else ""])
    log("done")


if __name__ == "__main__":
    main()

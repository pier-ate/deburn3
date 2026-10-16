"""Sweep the harness escape arrays: drop each entry that only hurts.

usage: python tools/escsweep.py [--filter SUBSTR] [--dry] [--log OUT]

Harness drivers keep globals alive with `void *volatile harness_escape...[] = { &g_x, g_arr, ... };`. An escaped
address makes LTCG treat the global as aliased, so its loads can't move above stores through pointers: esc123
matched 0x9FE30 by dropping three float globals from such an array (docs/research/ltcg-matching.md "esc123"), and
esc32/R6c found escaped globals the game never writes stealing callee-saved registers. 154 harness files have
escape arrays. For each entry, one at a time: remove it, rebuild the TU's harness (`harness.py --score all`:
one score per target, 0 = MATCH), and keep the removal only if the build still links, no target that matched
stops matching, and the TU's total score drops; otherwise put the entry back. An array that becomes empty keeps
a `0` so it still compiles. Results -> build/reports/escsweep.txt (one line per entry: kept/reverted and why).
This edits harness/ files in place (a committed bulk-rewrite tool); run it when no agent is editing those TUs.
"""
import glob
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
ARRAY = re.compile(r"(void\s*\*\s*volatile\s+harness_escape\w*\s*\[\s*\]\s*=\s*\{)([^}]*)(\})")


def split_entries(body):
    """Top-level comma split (entries may contain casts or calls with commas)."""
    out, depth, cur = [], 0, ""
    for ch in body:
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        if ch == "," and depth == 0:
            out.append(cur)
            cur = ""
        else:
            cur += ch
    if cur.strip():
        out.append(cur)
    return [e for e in out if e.strip()]


def cases_for(hfile):
    """The TU's src file and every harness file of it (as tryfn/progress.py build it)."""
    rel = os.path.relpath(hfile, os.path.join(ROOT, "harness")).replace("\\", "/")
    d, name = os.path.split(rel)
    stem = name.split(".")[0]
    src = os.path.join(ROOT, "src", d, stem + ".cpp")
    if not os.path.exists(src):
        return None
    base = os.path.join(ROOT, "harness", d, stem)
    cases = [src, base + ".drv.cpp"] + sorted(glob.glob(base + ".*.cpp"))
    return [c for i, c in enumerate(cases) if os.path.exists(c) and c not in cases[:i]]


def scores(cases):
    r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "harness.py"), *cases, "--flags", FLAGS,
                        "--score", "all"], capture_output=True, text=True, cwd=ROOT, timeout=600)
    out = {}
    for l in r.stdout.splitlines():
        m = re.match(r"(0x[0-9a-f]+) (\d+|\?)$", l.strip())
        if m:
            out[m.group(1)] = None if m.group(2) == "?" else int(m.group(2))
    return out if out else None


def judge(before, after):
    if after is None:
        return False, "build failed"
    lost = [v for v, s in before.items() if s == 0 and after.get(v) != 0]
    if lost:
        return False, f"loses MATCH {' '.join(lost)}"
    tb = sum(s for s in before.values() if s is not None)
    ta = sum(s for s in after.values() if s is not None)
    gained = [v for v, s in after.items() if s == 0 and before.get(v) not in (0,)]
    if ta < tb:
        return True, f"total {tb} -> {ta}" + (f"; MATCH {' '.join(gained)}" if gained else "")
    return False, f"total {tb} -> {ta} (no gain)"


def main():
    filt = sys.argv[sys.argv.index("--filter") + 1] if "--filter" in sys.argv else ""
    log = sys.argv[sys.argv.index("--log") + 1] if "--log" in sys.argv else os.path.join(ROOT, "build", "reports",
                                                                                         "escsweep.txt")
    files = sorted(f for f in glob.glob(os.path.join(ROOT, "harness", "**", "*.cpp"), recursive=True)
                   if filt in f.replace("\\", "/") and ARRAY.search(open(f, encoding="utf-8", errors="replace").read()))
    print(f"{len(files)} harness files with escape arrays", flush=True)
    if "--dry" in sys.argv:
        for f in files:
            n = sum(len(split_entries(m.group(2))) for m in ARRAY.finditer(open(f, encoding="utf-8").read()))
            print(f"  {os.path.relpath(f, ROOT)}: {n} entries")
        return
    import threading
    from concurrent.futures import ThreadPoolExecutor
    jobs = int(sys.argv[sys.argv.index("--jobs") + 1]) if "--jobs" in sys.argv else 3
    by_tu = {}
    for f in files:   # a TU's harness files share its build folder: one TU at a time per worker
        cs = cases_for(f)
        if cs:
            by_tu.setdefault(cs[0], []).append(f)
    lock = threading.Lock()
    lg = open(log, "a", encoding="utf-8")

    def emit(line):
        with lock:
            print(line, flush=True)
            lg.write(line + "\n")
            lg.flush()

    def tu_worker(fs):
        for f in fs:
            sweep_file(f, emit)

    with ThreadPoolExecutor(jobs) as ex:
        list(ex.map(tu_worker, by_tu.values()))
    lg.close()


def sweep_file(f, emit):
    if True:
        if True:
            cases = cases_for(f)
            if not cases:
                return
            base = scores(cases)
            if base is None:
                emit(f"{os.path.relpath(f, ROOT)}: baseline build failed, skipped")
                return
            k = 0
            while True:
                text = open(f, encoding="utf-8", newline="").read()
                arrays = list(ARRAY.finditer(text))
                # the k-th entry over all arrays of this file (entries kept so far are stepped over)
                spot, idx = None, k
                for m in arrays:
                    es = split_entries(m.group(2))
                    if idx < len(es):
                        spot = (m, es, idx)
                        break
                    idx -= len(es)
                if spot is None:
                    break
                m, es, i = spot
                rest = es[:i] + es[i + 1:]
                new = text[:m.start(2)] + (",".join(rest) if rest else " 0 ") + text[m.end(2):]
                open(f, "w", encoding="utf-8", newline="").write(new)
                try:
                    after = scores(cases)
                except subprocess.TimeoutExpired:
                    after = None
                keep, why = judge(base, after)
                if keep:
                    base = after
                else:
                    open(f, "w", encoding="utf-8", newline="").write(text)
                    k += 1
                emit(f"{os.path.relpath(f, ROOT)}: {es[i].strip()}: {'DROPPED' if keep else 'kept'} ({why})")


if __name__ == "__main__":
    main()

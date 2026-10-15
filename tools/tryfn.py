"""Build one function's TU in the harness and show only that function's diff; keep a log of attempts.

usage: python tools/tryfn.py <va> [<va> ...] [--src FILE] [--quiet] [--no-log]
       python tools/tryfn.py --best <va>        (print the best attempt's source and score)

Finds the src/ file annotated `// FUNCTION: <va>`, its harness driver and stand-ins (harness/<tu>.drv.cpp and
harness/<tu>.*.cpp, as progress.py does), runs tools/harness.py with the project flags, and prints the diff
only for the requested functions (the rest of the TU gets one status line each). --quiet prints status lines only.
Replaces the per-agent wrapper scripts (blk.py, show.py, sm.py) seen in every batch transcript.
Exit 0 when all requested functions match.

Attempt log (after decomp.wtf's loop: "change one thing at a time and watch the score; keep what lowers it", and
the next agent "starts from your best attempt"): every run records, per requested function, the score
(harness.score(): weighted instruction edit distance, 0 = MATCH) and the function's source in
build/attempts/0x<va>/ (attempts.csv; one <hash>.cpp per distinct body; best.cpp = the lowest score so far), and
says whether this attempt is better or worse than the best. Scores are comparable only while the rest of the build
(other src functions, driver, stand-ins) stays the same: the log keeps a hash of that context and says when it
changed. tools/ctxpack.py shows the best attempt to whoever gets the function next.
"""
import csv
import glob
import hashlib
import os
import re
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(__file__))
from lookalike import FUNC_RE, source_block  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
ATTEMPTS = os.path.join(ROOT, "build", "attempts")


def find_src(va):
    rx = re.compile(r"//\s*FUNCTION:\s*0x0*%x\b" % va, re.I)
    for p in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        if os.path.basename(p).startswith("_variant_"):
            continue
        if rx.search(open(p, encoding="utf-8", errors="replace").read()):
            return p
    sys.exit(f"no src file annotates FUNCTION {va:#x}")


def function_body(src, va):
    ls = open(src, encoding="utf-8", errors="replace").read().splitlines()
    for i, l in enumerate(ls):
        m = FUNC_RE.search(l)
        if m and int(m.group(1), 16) == va:
            return "\n".join(source_block((src, i, ls))), i, ls
    return "", None, ls


def context_hash(cases, src, va):
    """Hash of everything in the build except the function's own body."""
    h = hashlib.sha1()
    for c in cases:
        text = open(c, encoding="utf-8", errors="replace").read()
        if c == src:
            body, _, _ = function_body(src, va)
            text = text.replace(body, "")
        h.update(text.encode("utf-8", "replace"))
    return h.hexdigest()[:10]


def read_log(va):
    p = os.path.join(ATTEMPTS, f"{va:#x}", "attempts.csv")
    return list(csv.DictReader(open(p, encoding="utf-8"))) if os.path.exists(p) else []


def best_attempt(va):
    """(score, attempt row) of the lowest-scoring attempt, or None."""
    rows = [r for r in read_log(va) if r["score"] not in ("", "?")]
    if not rows:
        return None
    r = min(rows, key=lambda r: (int(r["score"]), int(r["n"])))
    return int(r["score"]), r


def record(va, score, body, ctx):
    d = os.path.join(ATTEMPTS, f"{va:#x}")
    os.makedirs(d, exist_ok=True)
    rows = read_log(va)
    prev = best_attempt(va)
    h = hashlib.sha1(body.encode("utf-8", "replace")).hexdigest()[:10]
    if rows and rows[-1]["body"] == h and rows[-1]["context"] == ctx:
        return f"unchanged since attempt {rows[-1]['n']} (score {rows[-1]['score'] or '?'})"
    with open(os.path.join(d, f"{h}.cpp"), "w", encoding="utf-8") as f:
        f.write(body + "\n")
    n = len(rows) + 1
    new = not os.path.exists(os.path.join(d, "attempts.csv"))
    with open(os.path.join(d, "attempts.csv"), "a", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        if new:
            w.writerow(["n", "time", "score", "body", "context"])
        w.writerow([n, time.strftime("%Y-%m-%d %H:%M:%S"), "" if score is None else score, h, ctx])
    if score is None:
        return f"attempt {n}: no score (build failed or symbol not found)"
    rel = os.path.relpath(os.path.join(d, "best.cpp"), ROOT).replace(os.sep, "/")
    if prev is None or score <= prev[0]:
        with open(os.path.join(d, "best.cpp"), "w", encoding="utf-8") as f:
            f.write(body + "\n")
        if score == 0:
            return f"attempt {n}: MATCH"
        if prev is None:
            return f"attempt {n}: score {score} (first attempt; kept in {rel})"
        return f"attempt {n}: score {score}, " + ("same as the best" if score == prev[0] else
                                                   f"new best (was {prev[0]} at attempt {prev[1]['n']})") + f"; kept in {rel}"
    note = "" if prev[1]["context"] == ctx else " (the driver, stand-ins or other functions changed since then, so the scores may not compare)"
    return f"attempt {n}: score {score}, WORSE than the best {prev[0]} (attempt {prev[1]['n']}, {rel}){note}"


def main():
    if "--best" in sys.argv:
        va = int(sys.argv[sys.argv.index("--best") + 1], 16)
        b = best_attempt(va)
        if not b:
            sys.exit(f"no attempts logged for {va:#x}")
        print(f"// best attempt {b[1]['n']} of {va:#x}: score {b[0]} ({b[1]['time']})")
        print(open(os.path.join(ATTEMPTS, f"{va:#x}", "best.cpp"), encoding="utf-8").read(), end="")
        return
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    src = sys.argv[sys.argv.index("--src") + 1] if "--src" in sys.argv else None
    if src:
        args.remove(src)
    vas = [int(a, 16) for a in args]
    if not vas:
        sys.exit(__doc__)
    src = os.path.abspath(src) if src else find_src(vas[0])
    rel = os.path.relpath(src, os.path.join(ROOT, "src"))
    base = os.path.join(ROOT, "harness", os.path.splitext(rel)[0])
    cases = [src, base + ".drv.cpp"] + sorted(glob.glob(base + ".*.cpp"))
    cases = [c for i, c in enumerate(cases) if os.path.exists(c) and c not in cases[:i]]
    cmd = [sys.executable, os.path.join(ROOT, "tools", "harness.py")] + cases + ["--flags", FLAGS]
    if "--quiet" not in sys.argv:
        cmd += ["--show"] + sum((["--only", f"{v:#x}"] for v in vas), [])
    r = subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT)
    out = (r.stdout + r.stderr).splitlines()
    print(f"[{os.path.relpath(src, ROOT)} + {len(cases) - 1} harness file(s)]")
    print("\n".join(l for l in out if not l.startswith("flags:")))
    # scores: a "diff: score N" line comes before its function's status line; MATCH is 0
    scores, pending = {}, None
    for l in out:
        m = re.match(r"\s+diff: score (\d+)", l)
        if m:
            pending = int(m.group(1))
            continue
        m = re.match(r"\s+(0x[0-9a-fA-F]+) \S+: (MATCH|differs)", l)
        if m:
            scores[int(m.group(1), 16)] = 0 if m.group(2) == "MATCH" else pending
            pending = None
    if "--no-log" not in sys.argv and "--quiet" not in sys.argv:
        for va in vas:
            body, _, _ = function_body(src, va)
            if body:
                print(f"  {va:#010x} {record(va, scores.get(va), body, context_hash(cases, src, va))}")
    ok = all(any(re.match(r"\s*0x0*%x\b.*MATCH" % v, l, re.I) for l in out) for v in vas)
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()

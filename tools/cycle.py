"""One coordinator round in one call: land every finished batch, then cut replacements.

usage: python tools/cycle.py [--cut N] [--subs frontend,vehicle,...] [--maxsize 0x600] [--dry-run]

Each tool call from the coordinating session re-reads its whole (long) context, so handling a batch as
integrate + stage + commit + cut + launch cost 4-5 full-context round trips per batch (2026-10-05: that, not the
batch agents, dominated token use). This does the mechanical part in one process:
  1. every batch with a report in build/reports/<b>.txt but no docs/research/batches/<b>.md is integrated
     (tools/integrate.py); a batch whose re-check prints an ERROR or DRIFT line is NOT committed and is listed
     for attention; otherwise its own files are staged (tools/stagebatch.py) and committed on their own;
  2. --cut N cuts N new batches (tools/mkbatch.py), rotating through --subs, and prints their names.
Output is one line per batch, so the caller reads little.
"""
import argparse
import json
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
TRAILER = ("\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n"
           "Claude-Session: https://claude.ai/code/session_01Y5qbuMyFfzSe4fPpYab53o")


def run(*a, **kw):
    return subprocess.run(list(a), cwd=ROOT, capture_output=True, text=True, **kw)


def finished():
    out = []
    for f in sorted(os.listdir(os.path.join(ROOT, "build", "reports"))):
        b = f[:-4]
        if f.endswith(".txt") and os.path.exists(os.path.join(ROOT, "build", f"batch_{b}.json")) \
                and not os.path.exists(os.path.join(ROOT, "docs", "research", "batches", b + ".md")):
            out.append(b)
    return out


def land(b, dry):
    r = run(sys.executable, "tools/integrate.py", b)
    txt = r.stdout + r.stderr
    m = re.search(r"(\d+) annotated as matching / (\d+) annotated / (\d+) assigned", txt)
    summ = f"{m.group(1)}/{m.group(3)}" if m else "?"
    bad = [l.strip()[:160] for l in txt.splitlines() if "ERROR" in l or l.startswith("DRIFT") or "  DRIFT" in l]
    if bad:
        return f"{b}: {summ} NOT COMMITTED, re-check problems:\n    " + "\n    ".join(bad)
    # the report's first matching line names the new matches
    rep = open(os.path.join(ROOT, "build", "reports", b + ".txt"), encoding="utf-8", errors="replace").read()
    vas = sorted(set(re.findall(r"0x0*([0-9A-Fa-f]{4,6})\b[^\n|]{0,40}\|?\s*[^\n]{0,20}\bMATCH\b", rep)))[:6]
    if dry:
        return f"{b}: {summ} (dry run)"
    s = run(sys.executable, "tools/stagebatch.py", b).stdout
    warn = [l for l in s.splitlines() if l.startswith("WARNING")]
    msg = f"Batch {b} {summ}" + (": " + ", ".join("0x" + v.upper() for v in vas) if vas else "")
    c = run("git", "commit", "-q", "-m", msg + TRAILER)
    head = run("git", "log", "--oneline", "-1").stdout.strip()
    return f"{b}: {summ} -> {head[:9]}" + (f"  [{'; '.join(warn)[:200]}]" if warn else "") + \
        ("" if c.returncode == 0 else f"  COMMIT FAILED: {c.stderr.strip()[:200]}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cut", type=int, default=0)
    ap.add_argument("--subs", default="frontend,vehicle,audio,render,cg1,world,net,hud,game,camera,ai,physics")
    ap.add_argument("--maxsize", default="0x600")
    ap.add_argument("--dry-run", action="store_true")
    a = ap.parse_args()
    for b in finished():
        print(land(b, a.dry_run), flush=True)
    if a.cut:
        # next batch number after the highest pNNN so far
        nums = [int(m.group(1)) for f in os.listdir(os.path.join(ROOT, "build"))
                for m in [re.match(r"batch_p(\d+)_", f)] if m]
        n = max(nums, default=0) + 1
        subs = a.subs.split(",")
        start = n % len(subs)
        cut, tries = [], 0
        while len(cut) < a.cut and tries < len(subs):
            sub = subs[(start + tries) % len(subs)]
            name = f"p{n}_{sub[:4]}"
            r = run(sys.executable, "tools/mkbatch.py", name, f"src/{sub}", "4", env={**os.environ, "MAXSIZE": a.maxsize})
            last = (r.stdout.strip().splitlines() or [""])[-1]
            if re.match(rf"{name} [1-9]", last):
                cut.append(name)
                n += 1
            else:                                   # empty cut: drop its files and try the next subsystem
                for f in (f"build/batch_{name}.json", f"build/task_{name}.txt", f"build/ctxpack_{name}.md"):
                    if os.path.exists(os.path.join(ROOT, f)):
                        os.remove(os.path.join(ROOT, f))
            tries += 1
        print("cut: " + " ".join(cut))


if __name__ == "__main__":
    main()

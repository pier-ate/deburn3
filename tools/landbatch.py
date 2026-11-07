"""Integrate, stage and commit one finished batch, stopping at the first failure.

usage: python tools/landbatch.py <batch> -m "<commit message>" [--force-gate] [--only] [extra paths...]

--only: commit just the listed paths (+ batch doc, symbols.csv, progress map). Use it whenever you list the files:
otherwise stagebatch also stages every changed path the report names, including files the agent only mentioned.

Runs tools/integrate.py (log: build/integrate_<batch>.log), then tools/stagebatch.py with any extra paths, adds the
progress map files, and commits. Nothing is committed unless integrate exits 0: twice (p486, p498) a hand-chained
`integrate ...; grep ... && stagebatch && git commit` committed a batch whose gate had failed, because the chain
tested grep's exit code instead of integrate's. Use --force-gate only after reading the gate errors (e.g. a header's
padding turned into fields with every offset checked).
"""
import argparse
import os
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("batch")
    ap.add_argument("-m", "--message", required=True)
    ap.add_argument("--force-gate", action="store_true")
    ap.add_argument("--only", action="store_true",
                    help="stage only the extra paths (+ batch doc, symbols.csv, map); see stagebatch.py")
    ap.add_argument("extra", nargs="*")
    a = ap.parse_args()

    log = os.path.join(ROOT, "build", f"integrate_{a.batch}.log")
    cmd = [sys.executable, "tools/integrate.py", a.batch] + (["--force-gate"] if a.force_gate else [])
    with open(log, "w", encoding="utf-8") as f:
        rc = subprocess.run(cmd, cwd=ROOT, stdout=f, stderr=subprocess.STDOUT).returncode
    text = open(log, encoding="utf-8", errors="replace").read()
    for line in text.splitlines():
        if any(k in line for k in ("GATE ERROR", "DRIFT", "regress", "no longer", "batch ")):
            print(line[:220])
    if rc != 0:
        print(f"landbatch: integrate exited {rc}; nothing staged or committed (log: {log})")
        return rc
    # --force-gate is for reviewed merge items (header edits); it must never wave a lost match through. p521's
    # header field clashed with an existing name, every includer stopped compiling, and the regressions were
    # "ignored for the exit code" and committed (1c601407, fixed in 3e1bc543).
    regress = [l for l in text.splitlines() if "GATE ERROR: regression" in l]
    if regress:
        print(f"landbatch: {len(regress)} regression(s) (a match lost or a TU no longer building); not committing "
              f"even with --force-gate (log: {log})")
        return 1

    out = subprocess.run([sys.executable, "tools/stagebatch.py", a.batch, *(["--only"] if a.only else []), *a.extra],
                         cwd=ROOT,
                         capture_output=True, text=True)
    for line in out.stdout.splitlines():
        if line.startswith(("SKIPPED", "WARNING", "staged")):
            print(line)
    if out.returncode != 0:
        print(f"landbatch: stagebatch exited {out.returncode}; not committing")
        return out.returncode
    subprocess.run(["git", "add", "--", "docs/images/progress.svg", "docs/progress-history/"], cwd=ROOT,
                   capture_output=True)
    c = subprocess.run(["git", "commit", "-q", "-m", a.message], cwd=ROOT, capture_output=True, text=True)
    if c.returncode != 0:
        print(c.stdout + c.stderr)
        return c.returncode
    print(subprocess.run(["git", "log", "--oneline", "-1"], cwd=ROOT, capture_output=True, text=True).stdout.strip())
    return 0


if __name__ == "__main__":
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from landlock import land_lock
    with land_lock():   # one landing at a time across every process (tools/landlock.py)
        rc = main()
    sys.exit(rc)

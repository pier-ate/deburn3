"""Proves that a change touched only comments: the code of every changed source file is the same as before.

usage: python tools/commentcheck.py [REV] [path ..]     REV default HEAD; paths default: every changed file under src/ and include/

Compared line by line without comments, empty lines and white space at the ends of lines (no source uses __LINE__). The annotations that tools read
(FUNCTION, GLOBAL, EXTERN, .., floatlits-ok) must still be there, in the same order. A comment that lost its `0x` address is only listed: tools find
globals and members by them, so an address must not go without a reason. Exit code 1 if code or an annotation changed. Tests: tools/test_srctext.py."""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness  # noqa: E402
import srctext  # noqa: E402

ADDRESS = re.compile(r"\b0x00[0-9A-Fa-f]{6}\b")


def git(*a):
    return subprocess.run(["git", *a], capture_output=True, encoding="utf-8", errors="replace", timeout=120)


def main():
    args = sys.argv[1:]
    if args and args[0] in ("-h", "--help"):
        print(__doc__)
        return 0
    rev = "HEAD"
    if args and git("rev-parse", "-q", "--verify", args[0] + "^{commit}").returncode == 0 and not os.path.exists(args[0]):
        rev = args.pop(0)
    files = git("diff", "--name-only", rev, "--", *(args or ["src", "include"])).stdout.split("\n")
    files = [f for f in files if f.endswith((".cpp", ".c", ".h", ".inc", ".hpp"))]
    bad = lost = before = after = 0
    for f in files:
        old = git("show", f"{rev}:{f}")
        if old.returncode or not os.path.exists(f):
            print(f"NEW/GONE  {f}: not a change of comments")
            bad += 1
            continue
        a = old.stdout.replace("\r\n", "\n")
        with open(f, encoding="utf-8", errors="replace", newline="") as h:
            b = h.read().replace("\r\n", "\n")
        before, after = before + sum(c.text.count("\n") + 1 for c in srctext.comments(a)), after + sum(c.text.count("\n") + 1 for c in srctext.comments(b))
        x, y = srctext.code_lines(a), srctext.code_lines(b)
        if x != y:
            i = next((i for i, (p, q) in enumerate(zip(x, y)) if p != q), min(len(x), len(y)))
            print(f"CODE      {f}: was `{(x + ['(end)'])[i][:100]}`, is `{(y + ['(end)'])[i][:100]}`")
            bad += 1
        x, y = srctext.annotations(a), srctext.annotations(b)
        if x != y:
            print(f"ANNOTATION {f}: lost {[q for q in x if q not in y][:4]}, new {[q for q in y if q not in x][:4]}, or another order")
            bad += 1
        x, y = ({m.group(1).lower() for m in harness.FUNC_RE.finditer(t)} for t in (a, b))
        if x != y:                          # an annotation in front of a struct is read only if a comment in between has a "(" (0x15B170)
            print(f"TARGET    {f}: harness.py no longer reads {sorted(x - y)}, new {sorted(y - x)}; does the annotation stand at its function?")
            bad += 1
        gone = set(ADDRESS.findall(a)) - set(ADDRESS.findall(b))
        if gone:
            lost += len(gone)
            print(f"address   {f}: {len(gone)} no longer in the file: {' '.join(sorted(gone)[:6])}")
    print(f"{len(files)} files against {rev}: {bad} with other code or annotations, {lost} addresses gone; comment lines {before} -> {after}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())

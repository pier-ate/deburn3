"""Inventory of the MVP drafts in src/: functions that exist only under B3_MVP (not harness-built).

  python tools/mvpdrafts.py [--out build/reports/mvp_drafts.csv]

A draft is a function body inside a B3_MVP-true preprocessor branch (`#ifdef B3_MVP`, `#if defined(B3_MVP)`,
`#if defined(B3_MVP) && ...`) that names an original address: a `// FUNCTION: 0x...` annotation in the block, or
a name ending in `_<hex VA>` (Mvp_DrawInstances_3A840). For each draft the CSV gives the VA, size (build/map/
functions.csv), file and line, whether the harness already has a result for that VA (build/progress.json:
MATCH / NONMATCHING / none) and whether the same VA also has a non-MVP body in src (a stand-in or a
harness-built version outside B3_MVP). Sorted by size, smallest first: the order to promote drafts to matches in.
"""
import argparse
import csv
import json
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
FUNC_RE = re.compile(r"//\s*FUNCTION:\s*(0x[0-9a-fA-F]+)")
NAME_VA_RE = re.compile(r"\b(?:Mvp_)?[A-Za-z0-9_]*?_([0-9A-Fa-f]{5,6})\s*\(")
DEF_RE = re.compile(r"^[A-Za-z_][\w\s\*&:<>,]*?\b([A-Za-z_][\w:]*)\s*\([^;]*$")


def mvp_branch(cond):
    """True when a #if/#ifdef condition is satisfied in the MVP link only (mentions B3_MVP, not negated)."""
    c = cond.replace(" ", "")
    return "B3_MVP" in c and "!defined(B3_MVP)" not in c and not c.startswith("ifndefB3_MVP")


def scan(path):
    """Yield (line_no, va, name) for draft functions in B3_MVP-only branches of one file."""
    stack = []          # per #if level: True when the current branch is MVP-only
    pending = None      # VA from a FUNCTION annotation waiting for its definition
    with open(path, encoding="utf-8", errors="replace") as f:
        for i, line in enumerate(f, 1):
            s = line.strip()
            if s.startswith("#if"):
                stack.append(mvp_branch(s[1:]))
                continue
            if s.startswith("#elif") or s.startswith("#else"):
                if stack:
                    stack[-1] = False     # the alternative branch of an MVP-only #if is the harness build
                continue
            if s.startswith("#endif"):
                if stack:
                    stack.pop()
                continue
            in_mvp = any(stack)
            m = FUNC_RE.search(s)
            if m:
                pending = (int(m.group(1), 16), i) if in_mvp else None
                continue
            if not in_mvp or not s or s.startswith("//"):
                continue
            d = DEF_RE.match(s)
            if not d or s.startswith(("return", "if", "for", "while", "switch", "else")):
                continue
            name = d.group(1)
            if pending:
                yield pending[1], pending[0], name
                pending = None
                continue
            n = NAME_VA_RE.search(s)
            if n and n.group(0).startswith(name.split("::")[-1][:4]):
                yield i, int(n.group(1), 16), name


def non_mvp_vas(src):
    """VAs with a FUNCTION annotation outside any B3_MVP-only branch (harness-visible bodies)."""
    out = set()
    for dirpath, _, files in os.walk(src):
        for fn in files:
            if not fn.endswith(".cpp"):
                continue
            stack = []
            with open(os.path.join(dirpath, fn), encoding="utf-8", errors="replace") as f:
                for line in f:
                    s = line.strip()
                    if s.startswith("#if"):
                        stack.append(mvp_branch(s[1:]))
                    elif s.startswith(("#elif", "#else")) and stack:
                        stack[-1] = False
                    elif s.startswith("#endif") and stack:
                        stack.pop()
                    elif not any(stack):
                        m = FUNC_RE.search(s)
                        if m:
                            out.add(int(m.group(1), 16))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "mvp_drafts.csv"))
    a = ap.parse_args()
    sizes = {}
    with open(repo_paths.build_map("functions.csv"), encoding="utf-8") as f:
        for r in csv.DictReader(f):
            sizes[int(r["va"], 16)] = int(r["size"])
    status = {}
    try:
        with open(os.path.join(ROOT, "build", "progress.json"), encoding="utf-8") as f:
            for tu, rec in json.load(f)["files"].items():
                for va, st in (rec.get("results") or {}).items():
                    status[int(va, 16)] = st
    except (OSError, ValueError, KeyError):
        pass
    src = os.path.join(ROOT, "src")
    harness_vas = non_mvp_vas(src)
    rows, seen = [], set()
    for dirpath, _, files in os.walk(src):
        for fn in sorted(files):
            if not fn.endswith(".cpp"):
                continue
            path = os.path.join(dirpath, fn)
            for line, va, name in scan(path):
                if va in seen or va not in sizes:
                    continue
                seen.add(va)
                rows.append(dict(va=f"0x{va:06X}", size=sizes[va], name=name,
                                 file=os.path.relpath(path, ROOT).replace("\\", "/"), line=line,
                                 harness=status.get(va, "none"), non_mvp_body="yes" if va in harness_vas else "no"))
    rows.sort(key=lambda r: r["size"])
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0]) if rows else ["va"])
        w.writeheader()
        w.writerows(rows)
    total = sum(r["size"] for r in rows)
    print(f"{len(rows)} MVP drafts, {total:,} bytes -> {os.path.relpath(a.out, ROOT)}")
    for k in ("MATCH", "none"):
        print(f"  harness {k}: {sum(1 for r in rows if r['harness'] == k)}")
    print(f"  with a non-MVP body too: {sum(1 for r in rows if r['non_mvp_body'] == 'yes')}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

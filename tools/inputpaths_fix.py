"""Route the untracked inputs through tools/repo_paths.py (t1 housekeeping, 2026-11-21).

A tool that builds an input path from its own ROOT (`os.path.join(ROOT, "orig", "default.xbe")`) fails in a git
worktree, which has no orig/, sdk/ or build/map/ (by design: tools/repo_paths.py finds them in the main checkout).
This is the mechanical rewrite, dry-run by default (--apply writes):

    os.path.join(ROOT, "orig", X..)         ->  repo_paths.orig(X..)
    os.path.join(ROOT, "sdk", X..)          ->  repo_paths.sdk(X..)
    os.path.join(ROOT, "build", "map", X..) ->  repo_paths.build_map(X..)

plus a top-level `import repo_paths` right after the file's first top-level `sys.path.insert(..)` (so the tools
directory is on sys.path). Files with no such line, or whose uses are not that exact form, are listed as MANUAL.
Skipped on purpose: cache files kept under build/map/ that tools write (sse_refs.json, size_refs.json,
sizeof_cache.json: a worktree must write its own build/), tools/relocs.py's --out default, tools/ghidra_export.py's
output dir, tools/driftbisect.py's OLD_LINKS (the junction names it removes).

usage: python tools/inputpaths_fix.py [--apply] [file.py ..]      (default: every tools/*.py)
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
Q = r"""(["'])"""
PATTERNS = [
    (re.compile(r"os\.path\.join\(\s*ROOT\s*,\s*(['\"])build\1\s*,\s*\1map\1\s*,\s*"), "repo_paths.build_map("),
    (re.compile(r"os\.path\.join\(\s*ROOT\s*,\s*(['\"])orig\1\s*,\s*"), "repo_paths.orig("),
    (re.compile(r"os\.path\.join\(\s*ROOT\s*,\s*(['\"])sdk\1\s*,\s*"), "repo_paths.sdk("),
]
CACHE = re.compile(r"(sse_refs|size_refs|sizeof_cache)\.json")
SKIP_FILES = {"repo_paths.py", "inputpaths_fix.py", "driftbisect.py", "ghidra_export.py"}
HAS_IMPORT = re.compile(r"^(import repo_paths\b|from repo_paths import\b)", re.M)
SYSPATH = re.compile(r"^sys\.path\.insert\(.*\)\s*(#.*)?$")


def rewrite(text):
    """-> (new_text, n_sites, needs_import)"""
    out, n = [], 0
    for line in text.split("\n"):
        if CACHE.search(line) or line.lstrip().startswith("#") or '"--out"' in line:   # caches / outputs stay in ROOT
            out.append(line)
            continue
        for pat, rep in PATTERNS:
            line, k = pat.subn(rep, line)
            n += k
        out.append(line)
    return "\n".join(out), n


def add_import(text):
    if HAS_IMPORT.search(text):
        return text, True
    lines = text.split("\n")
    for i, l in enumerate(lines):
        if SYSPATH.match(l) and l.count("(") == l.count(")"):
            lines.insert(i + 1, "import repo_paths  # noqa: E402")
            return "\n".join(lines), True
    return text, False


def main():
    apply = "--apply" in sys.argv
    files = [a for a in sys.argv[1:] if not a.startswith("--")]
    if not files:
        files = sorted(f for f in os.listdir(HERE) if f.endswith(".py"))
    total = 0
    for f in files:
        base = os.path.basename(f)
        if base in SKIP_FILES:
            continue
        path = f if os.path.isabs(f) or os.path.exists(f) else os.path.join(HERE, f)
        with open(path, encoding="utf-8", newline="") as fh:
            text = fh.read()
        nl = "\r\n" if "\r\n" in text else "\n"
        norm = text.replace("\r\n", "\n")
        new, n = rewrite(norm)
        if not n:
            continue
        new, ok = add_import(new)
        total += n
        print(f"{base}: {n} site(s)" + ("" if ok else "  MANUAL: no top-level sys.path.insert to hang `import repo_paths` on"))
        if apply and ok:
            with open(path, "w", encoding="utf-8", newline="") as fh:
                fh.write(new.replace("\n", nl))
    print(f"{total} site(s) {'rewritten' if apply else 'found (dry run; --apply writes)'}")


if __name__ == "__main__":
    main()

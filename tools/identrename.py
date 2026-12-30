"""Rename C identifiers across source files, all renames of a map applied at once (ea6c).

    python tools/identrename.py MAP PATH.. [--exclude SUBSTR ..] [--apply]

MAP: one rename per line, `old new [file-substring ..]`; `#` starts a comment. With file substrings the rename
applies only to files whose repo-relative path contains one of them. The renames of one map are simultaneous, so a
chain `A B` + `B C` moves A to B and B to C without folding A into C.

A match is the whole identifier `old`, optionally with one leading underscore (`_old`: the map-symbol form used by
`// FUNCTION: 0x.. _Name` annotations, kept as `_new`). Comments and strings are renamed too. Without --apply it
only prints the per-file counts. A .csv file is renamed only when it is itself one of the paths (config/symbols.csv,
p4x; there a member's old name is written `Class::Name`).
"""
import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXTS = {".c", ".cpp", ".h", ".inc", ".hpp"}


def load_map(path):
    rules = []
    for n, line in enumerate(Path(path).read_text(encoding="utf-8").splitlines(), 1):
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        parts = line.split()
        if len(parts) < 2:
            sys.exit(f"{path}:{n}: need `old new [file-substring ..]`")
        rules.append((parts[0], parts[1], parts[2:]))
    olds = [r[0] for r in rules]
    dup = {o for o in olds if olds.count(o) > 1 and not all(r[2] for r in rules if r[0] == o)}
    if dup:
        sys.exit(f"{path}: unscoped old name listed twice: {sorted(dup)}")
    return rules


def files_under(paths, excludes):
    for p in paths:
        p = (ROOT / p) if not Path(p).is_absolute() else Path(p)
        cands = [p] if p.is_file() else sorted(x for x in p.rglob("*") if x.is_file())
        for f in cands:
            if f.suffix.lower() not in EXTS and not (p.is_file() and f.suffix.lower() == ".csv"):
                continue
            rel = f.relative_to(ROOT).as_posix()
            if any(e in rel for e in excludes):
                continue
            yield f, rel


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("map")
    ap.add_argument("paths", nargs="+")
    ap.add_argument("--exclude", nargs="*", default=[])
    ap.add_argument("--apply", action="store_true")
    a = ap.parse_args()
    rules = load_map(a.map)
    total = 0
    for f, rel in files_under(a.paths, a.exclude):
        table = {}
        for old, new, scope in rules:
            if scope and not any(s in rel for s in scope):
                continue
            table.setdefault(old, new)
        if not table:
            continue
        rx = re.compile(r"(?<![A-Za-z0-9_])(_?)(" + "|".join(map(re.escape, sorted(table, key=len, reverse=True)))
                        + r")(?![A-Za-z0-9_])")
        text = f.read_bytes().decode("utf-8")   # bytes: keep CRLF / LF as they are
        counts = {}

        def sub(m):
            counts[m.group(2)] = counts.get(m.group(2), 0) + 1
            return m.group(1) + table[m.group(2)]

        out = rx.sub(sub, text)
        if counts:
            total += sum(counts.values())
            print(f"{rel}: " + ", ".join(f"{k}->{table[k]} x{v}" for k, v in sorted(counts.items())))
            if a.apply:
                f.write_bytes(out.encode("utf-8"))
    print(f"{total} replacements{' applied' if a.apply else ' (dry run)'}")


if __name__ == "__main__":
    main()

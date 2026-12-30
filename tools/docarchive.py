"""Take old `## ` sections out of a document whose full text is in the archive tag.

usage:
  python -X utf8 tools/docarchive.py DOC "FIRST HEADING" ["LAST HEADING"] [--tag decomp-archive-2] [--apply]

Drops the sections from the one whose heading starts with FIRST HEADING up to and including the one that starts with
LAST HEADING (default: the end of the file). It refuses unless DOC in the tag holds every one of them word for word, so
that nothing is lost. A dry run without --apply. Read a dropped section with `git show TAG:DOC`.
"""
import argparse
import os
import subprocess
import sys

from docsplit import ROOT, heading, parse_sections, read, write


def find(secs, start):
    hits = [i for i, s in enumerate(secs) if heading(s).startswith(start)]
    if len(hits) != 1:
        raise SystemExit(f"{len(hits)} headings start with `{start}`; exactly one is needed")
    return hits[0]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("doc")
    ap.add_argument("first")
    ap.add_argument("last", nargs="?")
    ap.add_argument("--tag", default="decomp-archive-2")
    ap.add_argument("--apply", action="store_true")
    a = ap.parse_args()

    rel = a.doc.replace("\\", "/")
    path = os.path.join(ROOT, rel)
    old = subprocess.run(["git", "show", f"{a.tag}:{rel}"], cwd=ROOT, capture_output=True, check=True)
    archived = {s.replace("\r\n", "\n").rstrip() for s in parse_sections(old.stdout.decode("utf-8"))[1]}

    pre, secs = parse_sections(read(path))
    i = find(secs, a.first)
    j = find(secs, a.last) if a.last else len(secs) - 1
    if j < i:
        raise SystemExit("LAST HEADING comes before FIRST HEADING")
    drop = secs[i:j + 1]
    lost = [heading(s) for s in drop if s.replace("\r\n", "\n").rstrip() not in archived]
    if lost:
        print(f"refused: {len(lost)} sections are not in {a.tag} word for word:")
        print("\n".join("  " + h for h in lost))
        return 1

    new = pre + "".join(secs[:i] + secs[j + 1:])
    size = len((pre + "".join(secs)).encode("utf-8"))
    print(f"{rel}: {len(drop)} of {len(secs)} sections out, `{heading(drop[0])}` to `{heading(drop[-1])}`; "
          f"{size / 1024:.0f} KB -> {len(new.encode('utf-8')) / 1024:.0f} KB")
    if a.apply:
        write(path, new)
    return 0


if __name__ == "__main__":
    sys.exit(main())

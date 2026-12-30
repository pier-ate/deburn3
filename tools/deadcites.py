"""Find mentions of documents and sections that the repository does not have, and take the regular ones out.

usage:
  python -X utf8 tools/deadcites.py [--strip | --diff] [FILE ...]

Two kinds are dead: `<doc>.md "<section>"` where the page exists but has no such section, and `<name>.md` where no file of
that name exists. A section counts as present when a heading contains the words, or (for a phrase of two words or more)
the page's text does.

Without options it lists them, `file:line: mention`. --strip removes those in a regular form: "Report: X.", "(X)", "(..; X)",
"Evidence in X.". It lists the others, "BY HAND", for a person to rewrite. --diff shows what --strip would do.
Run tools/commentcheck.py after a --strip.
"""
import argparse
import difflib
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
AREAS = ["docs", "src", "include", "harness", "port", "tools", "config", ".claude", "CLAUDE.md", "PROGRESS.md", "README.md"]
EXT = (".md", ".cpp", ".h", ".hpp", ".c", ".py", ".txt", ".csv", ".inl")
# symbols.csv names the pages of the takedawn project; the tools here have such names in their code
SKIP = ("docs/progress-history/", "docs/quality_reviews.json", "config/symbols.csv", "tools/deadcites.py", "tools/docrefs.py",
        "tools/renamefiles.py", "tools/test_", ".claude/hooks/test_")
NOT_PAGES = {"self", "harness", "H", "notes", "testing"}      # Python attributes (capstone's `md`), other projects' pages

MENTION = re.compile(r"`?(?<![\w/<>*{}.-])(?:docs/)?(?:research/)?(?:batches/)?(?P<stem>[A-Za-z0-9_][A-Za-z0-9_-]*)\.md(?!\w)`?"
                     r"(?P<keys>[,:]?[ ]*\"[^\"\n]{2,120}\"(?:[ ]*(?:,|and|/|or)[ ]*\"[^\"\n]{2,120}\")*)?")
KEY = re.compile(r"\"([^\"\n]{2,120})\"")

X = r"\x01\d+\x02"                               # a dead mention, while the forms are applied
XS = rf"{X}(?:(?:,|;| and| \.\.)\s+{X})*"
LABEL = r"(?:Batch reports?|Reports?|Details|Evidence|Results|Table, forms and numbers)"
EVID = rf"\s[Ee]vidence(?:[ ,][^.;\n]*?)? in {XS}"
FORMS = [(re.compile(p, re.M), r) for p, r in [
    (rf"^(?:[ ]*[-*] )?{LABEL}:\s+{XS}\.\n", ""),                                    # a line of its own
    (rf"[ ]?\b{LABEL}:\s+{XS}\.$", ""),                                              # .. Report: X.
    (rf"\b{LABEL}:\s+{XS}\.[ ]", ""),                                                # Report: X. More
    (rf"\.{EVID}[;,] (\w)", lambda m: ". " + m.group(1).upper()),                    # .. Evidence in X; more
    (rf"[.;]{EVID}\.", "."),                                                         # .. Evidence in X.
    (rf"\.\s{XS}(?: item \d+| esc\d+| \([^()\n]*\))?\.?(?=\s|$)", "."),              # .. X.
    (rf"\s+\((?:see |reports? |(?:list|table) in )?{XS}(?: has the table)?\)", ""),  # .. (X)
    (rf"\((?:see )?{XS}[;,:]\s", "("),                                               # (X; more)
    (rf"[;,:]\s(?:see |report |(?:list|table) in )?{XS}(?=\))", ""),                 # (more; X)
]]


class Pages:
    def __init__(self, files):
        self.path, self.cache = {}, {}
        for f in files:
            if f.endswith(".md"):
                self.path.setdefault(os.path.basename(f)[:-3], []).append(f)

    def has(self, stem, key):
        if stem not in self.cache:
            text = "\n".join(read(f) for f in self.path[stem])
            heads = [ln.lower() for ln in text.splitlines() if ln.startswith("#")]
            self.cache[stem] = heads, re.sub(r"\s+", " ", MENTION.sub(" ", text)).lower()
        heads, body = self.cache[stem]
        k = key.strip().lstrip("#").strip().rstrip(".)").strip().lower()
        return any(k in h for h in heads) or (" " in k and k in body)

    def dead(self, m):
        if m.group("stem") in NOT_PAGES:
            return False
        if m.group("stem") not in self.path:
            return True
        keys = [k for k in KEY.findall(m.group("keys") or "") if "<" not in k]       # not the placeholder "<section>"
        return bool(keys) and not any(self.has(m.group("stem"), k) for k in keys)


def read(rel):
    with open(os.path.join(ROOT, rel), encoding="utf-8", errors="surrogateescape", newline="") as f:
        return f.read()


def strip(text, pages):
    dead = []

    def mark(m):
        if not pages.dead(m):
            return m.group(0)
        dead.append(m.group(0))
        return f"\x01{len(dead) - 1}\x02"
    text = MENTION.sub(mark, text)
    for rx, to in FORMS:
        text = rx.sub(to, text)
    return re.sub(r"\x01(\d+)\x02", lambda m: dead[int(m.group(1))], text)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("files", nargs="*")
    ap.add_argument("--strip", action="store_true")
    ap.add_argument("--diff", action="store_true")
    a = ap.parse_args()
    out = subprocess.run(["git", "ls-files", "--"] + AREAS, cwd=ROOT, capture_output=True, text=True, check=True).stdout
    every = [f for f in out.splitlines() if os.path.exists(os.path.join(ROOT, f))]
    pages = Pages(every)
    todo = [f.replace("\\", "/") for f in a.files] or [f for f in every if f.endswith(EXT) and not f.startswith(SKIP)]
    change, total, left = a.strip or a.diff, 0, 0
    for f in todo:
        text = read(f)
        n = sum(pages.dead(m) for m in MENTION.finditer(text))
        if not n:
            continue
        total += n
        new = strip(text, pages) if change else text
        for m in MENTION.finditer(new):
            if pages.dead(m):
                left += 1
                print(f"{'BY HAND ' if change else ''}{f}:{new.count(chr(10), 0, m.start()) + 1}: {m.group(0)}")
        if a.diff:
            print("\n".join(difflib.unified_diff(text.split("\n"), new.split("\n"), f, f, "", "", 0, "")))
        if a.strip and new != text:
            with open(os.path.join(ROOT, f), "w", encoding="utf-8", errors="surrogateescape", newline="") as fh:
                fh.write(new)
    print(f"{total} dead mentions" + (f", {total - left} in a regular form" if change else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())

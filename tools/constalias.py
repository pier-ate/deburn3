"""constalias.py: readable names for the constants named by address (`#define kDegToRad g_k3A1248`), and their use everywhere.

    python tools/constalias.py                    # dry run: uses of the bare names per file, names without an alias
    python tools/constalias.py --apply [FILE ..]  # writes the alias at every use in src/ and include/ (or in the files given)
    python tools/constalias.py --list             # the aliases

The objects keep their address names: harness.py, ltcgfull.py and the data tools read the address from them, and the name takes part in the
linker's order. So the readable name is a macro, defined next to the declaration (most in include/core/rdataconst.h), and the preprocessor
gives the compiler the same tokens as before. The list of aliases is those #define lines; nothing is kept here.

An alias is `#define kName g_kADDR` or, for an array read as [0], `#define kName g_kADDR[0]`. One in include/ holds for every file, one in a
.cpp for that file. Names with `kr` are left out: they are a file's own reading of a constant (`#define krRowEndIndent g_k398378`), which
need not be right for its other uses.

Only code is changed: comments, strings, preprocessor lines and declarations stay. A comment behind the code keeps its column where it can.
The one exception: a list of address names behind `#include "core/rdataconst.h"` goes.
Tools that look for the address names in a source text call expand() first. Tests: tools/test_constalias.py."""
import argparse
import collections
import functools
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import srctext  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NAME = r"g_k[0-9A-F]{6}"
DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+(k\w+)[ \t]+(" + NAME + r")(\[0\])?[ \t]*(?=//|/\*|\r?$)", re.M)
DECLARATION = re.compile(r"\bextern\s+(?:__declspec\(\s*\w+\s*\)\s*)?const\s+(?:float|double)\s+" + NAME + r"\s*(?:\[\s*\d*\s*\])?\s*(?=[=;])")
BARE = re.compile(r"\b(" + NAME + r")\b(\[0\])?")
STRING = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'')
DIRECTIVE = re.compile(r"^[ \t]*#(?:[^\n\\]|\\\r?\n|\\.)*", re.M)


def defines(text, local=False):
    """{alias: 'g_kADDR' or 'g_kADDR[0]'} of a text; without the kr names unless `local`"""
    return {m[1]: m[2] + (m[3] or "") for m in DEFINE.finditer(text) if local or not m[1].startswith("kr")}


def read(p):
    with open(p, encoding="utf-8", errors="surrogateescape", newline="") as f:
        return f.read()


@functools.lru_cache(None)
def aliases(root=ROOT):
    """the aliases of include/"""
    out = {}
    for p in sorted(glob.glob(os.path.join(root, "include", "**", "*.h"), recursive=True)):
        for k, v in defines(read(p)).items():
            if out.setdefault(k, v) != v:
                raise SystemExit("%s stands for %s and %s" % (k, out[k], v))
    return out


def expand(text, root=ROOT):
    """the text with the address names in place of the aliases (its own and those of include/), for tools that search for g_kADDR"""
    names = {**aliases(root), **defines(text, local=True)}
    if not names:
        return text
    rx = re.compile(r"\b(%s)\b" % "|".join(map(re.escape, names)))
    return "\n".join(x if DEFINE.match(x) else rx.sub(lambda m: names[m[1]], x) for x in text.split("\n"))


def protected(text):
    """[(start, end)] of what is not to be changed"""
    spans = [(c.start, c.end) for c in srctext.comments(text)]
    return sorted(spans + [m.span() for rx in (STRING, DIRECTIVE, DECLARATION) for m in rx.finditer(text)])


def rewrite(text, names):
    """(new text, Counter of names replaced, Counter of address names left in the code)"""
    by_object = {}
    for k, v in names.items():
        if by_object.setdefault(v, k) != k:
            raise SystemExit("%s has two aliases: %s and %s" % (v, by_object[v], k))
    spans, done, left = protected(text), collections.Counter(), collections.Counter()
    out = []
    at = 0
    for line in text.split("\n"):
        new, p, grown = [], 0, 0
        for m in BARE.finditer(line):
            a, b = at + m.start(), at + m.end()
            if any(s < b and a < e for s, e in spans):
                continue
            whole = m[0] if m[0] in by_object else m[1]
            if whole not in by_object:
                left[m[0]] += 1
                continue
            new += [line[p:m.start()], by_object[whole]]
            p = m.start() + len(whole)
            grown += len(by_object[whole]) - len(whole)
            done[whole] += 1
        tail = line[p:]
        if grown:
            k = next((c.start - p for c in srctext.comments(line) if c.start >= p and c.text.startswith("//")), None)
            if k is not None:
                room = len(tail[:k]) - len(tail[:k].rstrip(" "))
                if room > 1:                    # the comment stays in its column
                    tail = tail[:k - room] + " " * max(2, room - grown) + tail[k:]
        out.append("".join(new) + tail)
        at += len(line) + 1
    return "\n".join(out), done, left


def tidy_includes(text):
    """without the lists of address names behind `#include "core/rdataconst.h"`: they said which constant a file wanted from it"""
    return re.sub(r'^([ \t]*#[ \t]*include[ \t]+"core/rdataconst\.h")[ \t]*// ' + NAME + r"\b[^\r\n]*", r"\1", text, flags=re.M)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("files", nargs="*")
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--list", action="store_true")
    a = ap.parse_args()
    if a.list:
        for k, v in sorted(aliases().items(), key=lambda q: q[1]):
            print("%-14s %s" % (v, k))
        return 0
    fs = [os.path.abspath(f) for f in a.files] or sorted(
        p for d in ("src", "include") for e in ("cpp", "h", "inc") for p in glob.glob(os.path.join(ROOT, d, "**", "*." + e), recursive=True))
    total, rest = collections.Counter(), collections.Counter()
    n = 0
    for p in fs:
        t = read(p)
        if "g_k" not in t:
            continue
        shared = aliases()
        new, done, left = rewrite(t, {**shared, **{k: v for k, v in defines(t).items() if v not in shared.values()}})
        new = tidy_includes(new)
        total += done
        rest += left
        if new != t:
            n += 1
            if a.apply:
                with open(p, "w", encoding="utf-8", errors="surrogateescape", newline="") as f:
                    f.write(new)
            else:
                print("%5d %s" % (sum(done.values()), os.path.relpath(p, ROOT).replace(os.sep, "/")))
    print("%d uses in %d files %s" % (sum(total.values()), n, "rewritten" if a.apply else "to rewrite"))
    if rest:
        print("no alias:", ", ".join("%s %d" % q for q in rest.most_common()))
    return 0


if __name__ == "__main__":
    sys.exit(main())

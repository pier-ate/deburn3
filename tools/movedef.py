"""(q16x) Moves definitions of data objects from a collection file (src/core/gamedata.cpp, zerodata.cpp ..) into the file that owns them in the
game, harness included, and keeps the move only when nothing is lost. See docs/research/header-constants.md "q16x".

usage: python tools/movedef.py FROM TO name .. [--try]        one group; without --try a dry run that prints where each object goes
       python tools/movedef.py FROM --list MOVES.txt [--try]  a line `TO name name ..` per group (# comments); a group that fails is tried name by name
       --before TEXT    the definitions go in front of the first line of TO that starts with TEXT (default: in the place of TO's own
                        `extern` declaration of the object, else in front of the first annotated function)

The definition goes as it stands, with its comment. In the harness of TO, and of every file whose harness brings TO in as source, a second definition
of the name becomes a declaration (tools/harnessrepair.py, by the linker's own messages). --try builds all of these files (tools/progress.py
--no-map) and puts every file back unless all their functions match; a file somebody else wrote meanwhile is not put back but named.
A `const` object whose values the compiler must not see fails here: give it an alias instead (header-constants.md "q13x", rule 2).
"""
import glob
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import dropdef  # noqa: E402
import harnessrepair as R  # noqa: E402
from filemerge import build  # noqa: E402

rel = lambda p: os.path.relpath(p, ROOT).replace("\\", "/")


def cut(text, name):
    """(the definition of name, text without it)"""
    hit = [(a, b, x) for a, b, x, _ in R.scan(text) if name in R.defined(x)]
    if not hit:                                             # a function pointer, or an initialiser with an #include line in it
        hit = [(a, b, text[a:b]) for a, b in dropdef.find(text, name)]
        hit = hit or [(m.start(), m.end(), m.group(0)) for m in re.finditer(r"^(?!extern|//|#| )[^\n;={]*\(__cdecl \*%s\)[^\n;={]*;[^\n]*\n" % re.escape(name), text, re.M)]
    if len(hit) != 1:
        raise SystemExit("%d definitions of %s" % (len(hit), name))
    a, b, x = hit[0]
    i = min(k for k in (re.search(r"^(?!//|\s*$)", x, re.M).start(),))     # comment lines in front stay with the object only when they touch it
    lead = x[:i]
    keep = re.search(r"((?:^//(?! ====)[^\n]*\n)*)\Z", lead, re.M).group(1)
    return keep + x[i:].rstrip("\n") + "\n", text[:a] + lead[:len(lead) - len(keep)] + text[b:].lstrip("\n")


def place(text, name, item, before):
    if before:
        m = re.search(r"^%s" % re.escape(before), text, re.M)
        if not m:
            raise SystemExit("no line starts with " + before)
        return text[:m.start()] + item + text[m.start():], "in front of " + before
    m = re.search(r"^extern\b[^;={]*?\b%s\b[^;=,{]*;[^\n]*\n" % re.escape(name), text, re.M)
    if m and "," not in re.sub(r"\([^)]*\)", "", m.group(0).split(";")[0]):
        return text[:m.start()] + item + text[m.end():], "in the place of its declaration"
    for a, _, x, _ in R.scan(text):
        if "// FUNCTION: 0x" in x:
            return text[:a] + item + "\n" + text[a:], "in front of the first function"
    raise SystemExit("no place for " + name)


def hosts(src):
    """files whose harness brings src in as source"""
    out, base, memo = set(), "/" + os.path.basename(src), {}
    for p in glob.glob(os.path.join(ROOT, "harness", "**", "*.cpp"), recursive=True):
        t = "/".join(rel(p).split("/")[1:-1] + [os.path.basename(p).split(".")[0]])
        if t in out or not os.path.exists(os.path.join(ROOT, "src", t + ".cpp")):
            continue
        k = R.norm(p)
        if k not in memo:
            try:
                memo[k] = {rel(q) for q in R.sources(p).values()}
            except OSError:                                 # another tool's temporary file went away
                memo[k] = set()
        if any(q == src for q in memo[k]):
            out.add(t)
    return sorted(out - {src[4:-4]})


def move(frm, to, names, do, before=None):
    f0, t0 = os.path.join(ROOT, frm), os.path.join(ROOT, to)
    ft, tt = R.lf(f0), R.lf(t0)
    for n in names:
        item, ft = cut(ft, n)
        tt, where = place(tt, n, item, before)
        print("  %s -> %s, %s" % (n, to, where))
    if not do:
        return None
    was, wrote = {}, {}

    def put(d):
        for p, t in d.items():
            old = was.setdefault(p, open(p, "rb").read() if os.path.exists(p) else None)
            b = t if isinstance(t, bytes) else (t.replace("\n", "\r\n") if old and b"\r\n" in old else t).encode("utf-8")
            with open(p, "wb") as f:
                f.write(b)
            wrote[p] = b

    def back():
        for p, t in was.items():
            if open(p, "rb").read() != wrote[p]:
                print("    NOT put back, somebody wrote it meanwhile: " + rel(p))
            elif t is not None:
                with open(p, "wb") as f:
                    f.write(t)
    put({f0: ft, t0: tt})
    try:
        # q18x: FROM too, when it has functions of its own: its harness has lost the definition (give the driver a copy with the values)
        for tu in [to[4:-4]] + hosts(to) + ([rel(f0)[4:-4]] if "// FUNCTION:" in ft else []):
            for _ in range(25):
                ok, s = build(tu)
                if ok or not re.search(r" 0/0 |\?", s):
                    break
                t = R.harness(tu)
                x = R.repair(tu, t, lambda p: False) or R.unresolved(tu, t)
                if not x:
                    break
                put(x)
            print("    %s %s" % ("ok " if ok else "BAD", s.strip()[:200]), flush=True)
            if not ok:
                back()
                return False
    except BaseException:
        back()
        raise
    return True


def main(argv):
    do = "--try" in argv
    before = argv[argv.index("--before") + 1] if "--before" in argv else None
    a = [x for i, x in enumerate(argv) if not x.startswith("--") and (i == 0 or argv[i - 1] not in ("--before", "--list"))]
    if "--list" in argv:
        g = [x.split("#")[0].split() for x in open(argv[argv.index("--list") + 1], encoding="utf-8")]
        g = [(x[0], x[1:]) for x in g if x]
    else:
        g = [(a[1], a[2:])]
    good = bad = 0
    for to, names in g:
        r = move(a[0], to, names, do, before)
        if r is False and len(names) > 1:
            r = [move(a[0], to, [n], do, before) for n in names]
            good += r.count(True)
            bad += r.count(False)
        elif do:
            good, bad = good + (len(names) if r else 0), bad + (0 if r else len(names))
    if do:
        print("%d moved, %d stay" % (good, bad))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

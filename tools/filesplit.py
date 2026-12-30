"""Move functions of a source file into a NEW file, harness included (q2x). See docs/research/header-constants.md "Rows and files".

usage: python tools/filesplit.py src/race/introcamerastate.cpp src/race/outrocamerastate.cpp 0x168BF0 [0x.. ..] [--apply] [-v]
       python tools/filesplit.py --plan [high|medium] [--only TEXT] [--apply]      # every split of config/xcu/file_moves.csv into a file that does
                                                                                  # not exist yet, at that confidence or better
       --try: --apply, then progress.py for both files and every harness that includes the old one; any miss puts everything back (q5x)
       --undo src/race/outrocamerastate.cpp: put back what the split into that file wrote (build/filesplit_back/)

Source: the file is cut into its top-level items (tools/funcsort.py). The functions go in address order; includes are copied; a declaration, macro,
type, static helper or constant goes to every file that needs it, with whatever it needs itself. A definition of an object or of a plain function
goes with its only user, else it stays and the new file gets a declaration. Refused (nothing written): a static variable both files use, a
`#pragma`, or a needed item inside extern "C" { }.
Harness: nothing is written anew. The new file's harness is the old one's, file by file (`#include "old.drv.cpp"`), and each of the two files gets
the other one as a stand-in (`old.<new>.cpp`, `new.<old>.cpp` include the source), so both harness links hold the same code as before.
Every other harness that includes the old source gets the new one the same way. config/symbols.csv and config/inobject_keep.txt follow.
Afterwards: python tools/progress.py --no-map <file> for both, and tools/tuscore.py --cmp. Refuses a file that git reports as changed unless it was
changed by this script (--changed-ok). Tests: tools/test_filesplit.py.
"""
import collections
import csv
import glob
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
from funcsort import ANN, KEY, WORD, declares, items, strip  # noqa: E402


class Refused(Exception):
    pass


def rd(p):
    with open(p, encoding="utf-8", newline="") as f:
        return f.read()


def wr(p, t):
    with open(p, "w", encoding="utf-8", newline="") as f:
        f.write(t)


def pieces(text):
    """funcsort's items, but a HEADER_INLINE line is an item of its own and `#pragma inline_depth(0)` .. `()` holds its function"""
    one = []
    for t in items(text):
        p = [m.start() for m in ANN.finditer(t)]
        for a, b in zip([0] + p[1:], p[1:] + [len(t)]):
            one.append(t[a:b])
    out, inside = [], False
    for t in one:
        m = re.findall(r"^\s*#\s*pragma\s+inline_depth\((\d*)\)", t, re.M)
        if inside:
            out[-1] += t
        else:
            out.append(t)
        if m:
            inside = m[-1] != ""
    assert "".join(out) == text
    return out


def seated(its):
    """an annotation in front of declarations goes down to its function (else the declarations travel with the annotation)"""
    out = []
    for t in its:                                       # one inline_depth pair around several functions: a pair for each
        p = [m.start() for m in ANN.finditer(t)][1:]
        m = re.search(r"^\s*#\s*pragma\s+inline_depth\((\d+)\)", t, re.M)
        if p and m and m.start() < p[0]:
            q = [t[a:b] for a, b in zip([0] + p, p + [len(t)])]
            out += [("" if k == 0 else "#pragma inline_depth(%s)\n" % m.group(1)) + x + ("" if k == len(q) - 1 else "#pragma inline_depth()\n\n") for k, x in enumerate(q)]
        else:
            out.append(t)
    its = out
    for i, t in enumerate(its):
        m = ANN.search(t)
        if not m or kind(t) == "function" or "HEADER_INLINE" in t or not strip(t).strip():
            continue
        c = strip(t)
        k = len(t[:len(c) - len(c.lstrip())].rsplit("\n", 1)[0]) + 1            # the comment lines in front of the code
        j = next((j for j in range(i + 1, len(its)) if ANN.search(its[j]) or kind(its[j]) == "function"), None)
        if j is None or ANN.search(its[j]) or m.start() >= k:
            continue
        s = t[:k].lstrip("\n")
        its[i] = t[:len(t[:k]) - len(s)] + t[k:]
        its[j] = "\n" + s + its[j].lstrip("\n")
    return its


def kind(item):
    """include / directive / copy (may stand in both files) / static (a variable) / object / function / other"""
    c = strip(item)
    s = " ".join(x for x in c.split("\n") if x.strip() and not x.strip().startswith("#")).strip()
    d = re.findall(r"^\s*#\s*(\w+)", c, re.M)
    if d == ["include"] and not s:
        return "include"
    if "pragma" in d:                   # a closed inline_depth pair around helpers travels like a helper
        return "copy" if re.findall(r"inline_depth\((\d*)\)", c)[-1:] == [""] and s and re.search(r"\b(static|inline|__forceinline)\b", s) and "extern" not in s else "pragma"
    if d and (set(d) - {"define"} and s or d[0] in ("if", "ifdef", "ifndef")):
        return "block"
    if d:
        return "directive"
    if not s:
        return "comment"
    if s in ("}",) or re.match(r'extern\s*\{', s):
        return "linkage"
    s = re.sub(r"^((?:class|struct|union)\s+)__declspec\s*\((?:[^()]|\([^()]*\))*\)\s*", r"\1", s)      # q13x: struct __declspec(align(16)) X
    if re.match(r"(typedef|template|using)\b", s) or re.match(r"(class|struct|union|enum)\b[^{;()]*(\{.*\}\s*)?;$", s):
        return "copy"
    if re.match(r"((class|struct|union)\s+\w+\s*;\s*)+$", s):
        return "copy"
    head = s.split("{")[0].split("=")[0]
    fn = "(" in head and not re.search(r"\(\s*(?:__\w+\s*)?\*", head)
    body = "{" in s
    if re.match(r"(static|inline|__forceinline|__inline)\b", s) or re.search(r"\b(inline|__forceinline)\b", head):
        return "copy" if fn or re.search(r"\bconst\b(?!.*\*\s*volatile)", head) and not re.search(r"\*\s*\w+(\[\w*\])*\s*$", head.replace("const ", "")) else "static"
    if fn:
        return "function" if body else "copy"
    if re.match(r"extern\b", s) and "=" not in s:
        return "copy"
    if re.match(r"const\b", s) and "*" not in head:
        return "copy"
    return "object"


def prototype(item):
    """a declaration of an object or function definition"""
    s = strip(item).strip()
    if kind(item) == "function":
        return " ".join(s.split("{")[0].split()) + ";\n"
    if re.match(r"extern\b", s):
        s = re.sub(r"^extern\s+", "", s)
    d = s.split("=")[0].strip().rstrip(";").strip()
    if "{" in d or "," in d and "=" in s:
        raise Refused("cannot declare: " + d[:80])
    return "extern %s;\n" % " ".join(d.split())


def split(text, vas, head):
    """(old text, new text, notes)"""
    its = seated(pieces(text))
    if any(len(ANN.findall(t)) > 1 for t in its):
        raise Refused("two functions between one pair of #pragma inline_depth")
    va = [int(ANN.search(t).group(1), 16) if ANN.search(t) else None for t in its]
    if set(vas) - set(va):
        raise Refused("no such function: " + " ".join("0x%X" % v for v in sorted(set(vas) - set(va))))
    ks = [kind(t) if v is None else "ann" for t, v in zip(its, va)]
    dec = [declares(t) if v is None else set() for t, v in zip(its, va)]
    for d, t in zip(dec, its):                      # funcsort does not know `class X : public Y {` and forward declarations
        d |= set() if d is None or ANN.search(t) else set(re.findall(r"^\s*(?:struct|class|union)\s+(?:__declspec\s*\((?:[^()]|\([^()]*\))*\)\s*)?(\w+)\s*(?::[^{;]*\{|;|\{)", strip(t), re.M))
    use = [set(WORD.findall(strip(t))) - KEY for t in its]
    for i, (k, t) in enumerate(zip(ks, its)):
        if k == "function" and not dec[i]:
            m = re.search(r"(\w+)\s*\(", strip(t))
            dec[i] = {m.group(1)} if m else set()
    moved = {i for i, v in enumerate(va) if v in vas}
    stay = {i for i, v in enumerate(va) if v is not None} - moved
    if not stay:
        raise Refused("every function would move")

    def closure(seed):
        need, todo = set(), list(seed)
        while todo:
            i = todo.pop()
            for j in range(len(its)):
                if j not in need and va[j] is None and j != i and dec[j] & use[i]:
                    need.add(j)
                    todo.append(j)
        return need
    n_new, n_old = closure(moved), closure(stay)
    notes, new, gone = [], [], set(moved)
    # what the rest of the old file needs: everything not only used by the moved functions
    changed = True
    only = set()
    while changed:
        changed = False
        for j in sorted(n_new - n_old - only):
            users = {i for i in range(len(its)) if i != j and dec[j] & use[i] and i not in moved and i not in only}
            if not users and ks[j] not in ("include", "pragma", "linkage", "block"):
                only.add(j)
                changed = True
    for i, t in enumerate(its):
        closed = re.findall(r"^\s*#\s*pragma\s+inline_depth\((\d*)\)", t, re.M)[-1:] == [""]
        if ks[i] == "pragma" and not (i not in n_new and (closed or "comment(linker" in t) and not re.search(r"#\s*pragma\s+(optimize|auto_inline|pack)", t)):
            raise Refused("#pragma: " + t.strip()[:60])
    gone |= only
    for i in sorted(n_new):
        k = ks[i]
        if k == "linkage":
            raise Refused('extern "C" { } around a needed item')
        if k == "static" and i not in only:
            raise Refused("a static variable of both files: " + strip(its[i]).strip()[:70])
    first = min(i for i, v in enumerate(va) if v is not None)
    code, protos = [], []
    for i, t in enumerate(its):
        if ks[i] == "include":
            inc = [x for x in t.split("\n") if re.match(r"\s*#\s*include", x)]
            code.append((0, i, "\n".join(inc) + "\n"))
        elif ks[i] == "directive" and i < max([j for j in range(first) if ks[j] == "include"], default=-1):
            code.append((1, i, t))                          # a switch in front of an include
        elif i in n_new:
            if ks[i] in ("object", "function") and i not in only:
                p = prototype(t)
                if ks[i] == "function" and "::" in p.split("(")[0]:     # its class declares a member
                    continue
                protos.append(p)
                notes.append("declared: " + p.strip())
                code.append((1, i, p))
            else:
                if i == 0 or i < first and t.lstrip().startswith("//") and i == min((j for j in range(len(its)) if ks[j] != "include"), default=-1):
                    t = re.sub(r"\A(?:[ \t]*//[^\n]*\n)+(?=\s*#)", "", t)
                code.append((1, i, t))
                if i in only and ks[i] in ("object", "function"):
                    notes.append("moved: " + " ".join(strip(t).split())[:70])
        elif ks[i] == "directive" and re.search(r"#\s*undef\s+(\w+)", t) and re.search(r"#\s*undef\s+(\w+)", t).group(1) in {n for j in n_new for n in dec[j]}:
            code.append((1, i, t))
    # an annotated plain function one side defines and the other calls, with no other declaration in the file
    named = set().union(*[dec[j] for j in range(len(its)) if va[j] is None] or [set()])
    bare = {i: re.sub(r"^\s*#\s*pragma[^\n]*\n", "", its[i], flags=re.M) for i in moved | stay}
    free = lambda i: kind(bare[i]) == "function" and "HEADER_INLINE" not in its[i] and "::" not in prototype(bare[i]).split("(")[0] and not re.match(r"static\b", prototype(bare[i]))
    called = lambda i, js: (re.search(r"(\w+)\s*\(", re.sub(r"__declspec\s*\([^)]*\)", "", prototype(bare[i]))) or [0, ""])[1] in set().union(*[use[j] for j in js] or [set()]) - named
    for i in sorted(stay):
        if free(i) and called(i, n_new | moved):
            code.append((1, min(moved | {i}) - .5, prototype(bare[i])))
            notes.append("declared: " + prototype(bare[i]).strip())
    back = {i: prototype(bare[i]) for i in moved if free(i) and called(i, stay | n_old)}
    # functions in address order, each with the items that stood in front of it
    order = sorted(moved, key=lambda i: va[i])
    body, done = [], set()
    if order == sorted(moved):
        body = [t for _, i, t in sorted(code + [(1, i, its[i]) for i in moved], key=lambda x: x[1])]
    else:
        pre = sorted(code, key=lambda x: x[1])
        body = [t for _, i, t in pre]
        for n, i in enumerate(order):               # a function that now stands behind its caller
            m = re.search(r"([\w:~]+)\s*\(", re.sub(r"__declspec\s*\([^)]*\)", "", strip(its[i])))
            if m and ":" not in m.group(1) and any(m.group(1) in use[j] for j in order[:n]) and kind(its[i]) == "function":
                body.append(prototype(its[i]))
        body += [its[i] for i in order]
        notes.append("functions were out of order: every helper stands in front")
    txt = head + "".join(body)
    txt = re.sub(r"\n{3,}", "\n\n", txt).rstrip("\n") + "\n"
    old = "".join(back.get(i, "") if i in gone else t for i, t in enumerate(its))
    left = [t for i, t in enumerate(its) if i in gone and va[i] is None]
    notes += ["with it: " + " ".join(strip(t).split())[:60] for t in left if kind(t) not in ("object", "function")]
    return re.sub(r"\n{4,}", "\n\n\n", old), txt, notes


def stem(p):
    return os.path.relpath(os.path.join(ROOT, p), os.path.join(ROOT, "src")).replace("\\", "/")[:-4]


def harness_files(old, new, text=False):
    """{path: text} of the harness side; text: the old driver files' text instead of an include (filemerge.py --move takes it apart afterwards)"""
    so, sn = stem(old), stem(new)
    bo, bn = os.path.basename(so), os.path.basename(sn)
    ho, hn = os.path.join(ROOT, "harness", so), os.path.join(ROOT, "harness", sn)
    up = "../" * (so.count("/") + 1)
    out = {}
    for p in sorted(glob.glob(ho + ".*.cpp")):
        t = rd(p)
        ext = os.path.basename(p)[len(bo) + 1:]
        if text:
            import harnessrepair
            out[hn + "." + ext] = harnessrepair.inlined(os.path.normpath(p), os.path.normpath(hn))
            continue
        lines = ["// The harness of src/%s.cpp, which this file was part of (q2x, tools/filesplit.py)." % so]
        lines += [x.strip() for x in t.split("\n") if re.match(r"\s*//\s*(HARNESS-\w+:|LINK-ORDER)", x)]
        out[hn + "." + ext] = "\n".join(lines) + '\n#include "%s"\n' % os.path.relpath(p, os.path.dirname(hn)).replace("\\", "/")
    say = "// (q2x) The other half of the file before tools/filesplit.py cut it: both harness links keep the code they had.\n"
    out[hn + ".%s_src.cpp" % bo] = say + '#include "%ssrc/%s.cpp"\n' % (up, so)
    # the old file and every harness that includes the old source
    hosts = {ho}
    pat = re.compile(r'#\s*include\s+"[./]*src/%s\.cpp"' % re.escape(so))
    for p in glob.glob(os.path.join(ROOT, "harness", "**", "*.cpp"), recursive=True):
        if pat.search(rd(p)):
            hosts.add(os.path.join(os.path.dirname(p), os.path.basename(p).split(".")[0]))
    for h in sorted(hosts):
        if os.path.normpath(h) == os.path.normpath(hn):
            continue
        r = os.path.relpath(os.path.join(ROOT, "src", sn + ".cpp"), os.path.dirname(h)).replace("\\", "/")
        out[h + ".%s_src.cpp" % bn] = say + '#include "%s"\n' % r
    return {os.path.normpath(k): v for k, v in out.items()}, sorted(os.path.relpath(h, os.path.join(ROOT, "harness")).replace("\\", "/") for h in hosts if h != ho)


def config_files(old, new, vas, oldtext, newtext):
    out = {}
    p = os.path.join(ROOT, "config", "symbols.csv")
    t, n = rd(p), 0
    ls = t.split("\n")
    for i, x in enumerate(ls):
        if x.startswith("0x") and "," + old + "," in x and int(x.split(",")[0], 16) in vas:
            ls[i] = x.replace("," + old + ",", "," + new + ",", 1)
            n += 1
    if n:
        out[p] = "\n".join(ls)
    p = os.path.join(ROOT, "config", "inobject_keep.txt")
    ls, hit = rd(p).split("\n"), False
    for i, x in enumerate(ls):
        w = x.split("#")[0].split()
        if w and stem(old) in w[1:] and re.search(r"\b%s\b" % re.escape(w[0]), strip(newtext)):
            keep = re.search(r"\b%s\b" % re.escape(w[0]), strip(oldtext))
            ls[i] = x.replace(stem(old), stem(old) + " " + stem(new) if keep else stem(new), 1)
            hit = True
    if hit:
        out[p] = "\n".join(ls)
    return out


def changed():
    r = subprocess.run(["git", "-C", ROOT, "status", "--short", "src", "harness"], capture_output=True, text=True).stdout
    return {x[3:].strip().strip('"') for x in r.split("\n") if x}


def one(old, new, vas, apply, verbose, row=""):
    raw = rd(os.path.join(ROOT, old))
    crlf = "\r\n" in raw
    if os.path.exists(os.path.join(ROOT, new)):
        raise Refused("exists already")
    head = "// %s%s. Part of %s until q2x (tools/filesplit.py; the evidence is in\n// config/xcu/row_functions.csv).\n" % (
        os.path.basename(new)[:-4], ": the game's source file of row %s of config/xcu/header_profiles.csv" % row if row != "" else "", os.path.basename(old))
    o, n, notes = split(raw.replace("\r\n", "\n"), set(vas), head)
    h, hosts = harness_files(old, new)
    for p in h:
        if os.path.exists(p):
            raise Refused("harness file exists: " + p)
    print("%s -> %s: %d function(s), old %d -> %d lines, new %d%s" % (old[4:], os.path.basename(new), len(vas), raw.count("\n"), o.count("\n"), n.count("\n"),
          "; also in the harness of " + " ".join(hosts) if hosts else ""))
    if verbose:
        for x in notes:
            print("    " + x)
    if apply:
        nl = (lambda t: t.replace("\n", "\r\n")) if crlf else (lambda t: t)
        out = {os.path.join(ROOT, old): nl(o), os.path.join(ROOT, new): nl(n)}
        out.update(h)
        out.update(config_files(old, new, set(vas), o, n))
        os.makedirs(BACK, exist_ok=True)
        with open(record(new), "w", encoding="utf-8") as f:
            json.dump({os.path.relpath(p, ROOT): rd(p) if os.path.exists(p) else None for p in out}, f)
        for p, t in out.items():
            wr(p, t)
        if apply == "try":
            import filemerge
            r = [filemerge.build(x) for x in dict.fromkeys([stem(old), stem(new)] + hosts)]
            for ok, s in r:
                print("    %s %s" % ("ok " if ok else "BAD", s))
            if not all(ok for ok, _ in r):
                undo(new)
                raise Refused("a function no longer matches")
    return hosts


BACK = os.path.join(ROOT, "build", "filesplit_back")


def record(new):
    return os.path.join(BACK, stem(new).replace("/", "__") + ".json")


def undo(new):
    """put back every file the split into `new` wrote (its own record in build/filesplit_back/)"""
    with open(record(new), encoding="utf-8") as f:
        d = json.load(f)
    for p, t in d.items():
        p = os.path.join(ROOT, p)
        if t is not None:
            wr(p, t)
        elif os.path.exists(p):
            os.remove(p)
    os.remove(record(new))
    print("put back: %s (%d files)" % (new, len(d)))


def main(argv):
    apply, verbose = "try" if "--try" in argv else "--apply" in argv, "-v" in argv
    a = [x for x in argv if not x.startswith("-")]
    if "--undo" in argv:
        undo(a[0])
        return 0
    if "--plan" not in argv:
        try:
            one(a[0], a[1], [int(x, 16) for x in a[2:]], apply, verbose)
        except Refused as e:
            print("REFUSED %s: %s" % (a[1], e))
            return 1
        return 0
    lv = {"high": ("high",), "medium": ("high", "medium"), "low": ("high", "medium", "low")}[next((x for x in a if x in ("high", "medium", "low")), "high")]
    only = argv[argv.index("--only") + 1] if "--only" in argv else ""
    busy = set() if "--changed-ok" in argv else changed()
    with open(os.path.join(ROOT, "config", "xcu", "file_moves.csv"), encoding="utf-8") as f:
        q = [x for x in csv.DictReader(f)]
    g = collections.OrderedDict()
    for x in q:
        g.setdefault(x["to"], []).append(x)
    ok = no = 0
    for to, xs in g.items():
        if os.path.exists(os.path.join(ROOT, to)) or only not in xs[0]["from"] + " " + to:
            continue
        if any(x["confidence"] not in lv for x in xs):
            continue
        fr = {x["from"] for x in xs}
        try:
            if len(fr) > 1:
                raise Refused("from %d files" % len(fr))
            fr = fr.pop()
            if fr in busy and not apply:
                raise Refused("changed by somebody: " + fr)
            one(fr, to, [int(x["va"], 16) for x in xs], apply, verbose, xs[0]["row"])
            ok += 1
        except Refused as e:
            no += 1
            print("REFUSED %s: %s" % (to, e))
    print("%d files, %d refused" % (ok, no))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

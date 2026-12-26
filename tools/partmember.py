"""Globals that are parts of one bigger object become its typed members: `g_saveSpaceNeeded` -> `g_saveJob.m_clustersNeeded` (p8x).

    python tools/partmember.py MAP [--apply] [-v] [--not-file F ..]

MAP: `include <header>` (the header below include/ that declares the container and its class; it holds for the lines after it),
then one line per part, `old_name expression` (`#` starts a comment). The expression is what every use becomes: a member, an
element (`g_x.m_locks[3]`), a member of a member. `container <type> <name> <address>` behind its include line: harness builds that
lose the definition of a part and define no container get one, address escaped. With `storage <size> <decorated name>` behind the
address the driver gets plain bytes under that name instead (a class with virtual functions needs no vtable then).
`g_x g_x` (a container as its own part): its extern lines outside its header go, users get the header.
`rewrite <regex of files> /regex/ replacement`: after the parts, on the files whose path matches (members of the class that change
with it: `r010.state` -> `m_rec014.busy`).

What it edits in include/, src/, harness/ and port/ (a dry run without --apply, -v prints the changed lines):
  - extern declarations and `#define old IN_OBJECT(..)` lines of a part are deleted, and so are its definitions, in src/ and in the
    harness; a statement with several names loses only the part. If a driver does not define the container, tools/harness.py's
    support object does (config/harness_objects.csv);
  - every other use, also in comments (not on a `// FUNCTION:` line's symbol), becomes the expression;
  - a file that uses one now and does not see the header gets the #include behind its first block of includes.
Left with a reason: statements over several lines, names in __asm or in string literals (linker pragmas), a use on the line of another
declaration it does not understand. tools/membername.py is the version with a macro and an offset instead of a member.
Run tools/progress.py on the files it prints. `--config [--apply]` then does the rows of config/: symbols.csv gets the member as the
name (`was g_x` in the notes), rows of parts in data_cppescape / data_noescape / harness_objects.csv are dropped.
Tests: tools/test_partmember.py.
"""
import argparse
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import membername  # noqa: E402

ROOT = membername.ROOT


RULES = []                              # the map's `rewrite` lines: (files, regex, replacement)


def load(path):
    parts, header, containers = {}, None, {}
    for l in open(path, encoding="utf-8"):
        l = re.split(r"(?:^|\s)#\s", l)[0].strip()
        if l.startswith("include "):
            header = l.split()[1].strip('"<>')
        elif l.startswith("rewrite "):
            _r, files, rest = l.split(None, 2)
            m = re.match(r"/(.*)/(?:\s+(.*))?$", rest)
            RULES.append((re.compile(files), re.compile(m.group(1)), m.group(2) or ""))
        elif l.startswith("container "):
            _c, typ, name, addr = l.split()[:4]
            containers[name] = (typ, header, int(addr, 16)) + tuple(l.split()[5:7])
        elif l:
            n, e = l.split(None, 1)
            parts[n] = (e.strip(), header)
    return parts, containers


def split_code(line):
    """(code, comment) with // inside a string left alone"""
    m = re.match(r'((?:[^"/]|"(?:[^"\\]|\\.)*"|/(?!/))*)(//.*)?$', line, re.S)
    return (m.group(1), m.group(2) or "") if m else (line, "")


def rewrite(text, parts, why, fname):
    """The text with every part replaced; adds the headers it needs to the returned set."""
    rx = re.compile(r"(?<![\w.>])(?:(?<=::))?\b(%s)\b" % "|".join(sorted(map(re.escape, parts), key=len, reverse=True)))
    if not parts or not rx.search(text):
        return text, set()
    nl = "\r\n" if "\r\n" in text else "\n"
    out, need = [], set()
    for no, l in enumerate(text.split(nl), 1):
        if not rx.search(l):
            out.append(l)
            continue
        code, com = split_code(l)
        hit = rx.search(code)
        if hit:
            if re.match(r"\s*#\s*define\s+%s\b" % hit.group(1), code):
                if "IN_OBJECT" not in code:
                    why.append("%s:%d: a macro of its own, rename it: %s" % (fname, no, l.strip()[:90]))
                    out.append(l)
                continue
            stmts = [s.strip() + ";" for s in code.split(";")[:-1] if s.strip()] if "{" not in code and "(" not in code else [code.strip()]
            top = not l[:1].isspace() or re.match(r"\s*extern\b", l)
            decl = [declaration(s, parts) for s in stmts] if top and code.rstrip().endswith(";") else [None]
            if fname.startswith("src/") and parts[hit.group(1)][0] == hit.group(1) and not code.lstrip().startswith("extern"):
                decl = [None]                   # the container's one definition stays (g_feFade: the link had none, every function still matched)
            if all(d is None for d in decl):
                if top and re.match(r"\s*(extern\b(?!\s*\"C\"\s*\{)|(?:static|const|struct|class|unsigned|int|float|bool|char|short)\b)", code) and \
                        not re.search(r"[={(]", code[:hit.start()]) and not re.match(r"\s*#", code):
                    why.append("%s:%d: not understood: %s" % (fname, no, l.strip()[:90]))
                if "__asm" in code:
                    why.append("%s:%d: in __asm: %s" % (fname, no, l.strip()[:90]))
            else:
                keep = [s if d is None else d for s, d in zip(stmts, decl)]
                keep = [k for k in keep if k]
                if fname.startswith("harness/") and any(d is not None and not s.startswith("extern") for s, d in zip(stmts, decl)):
                    cont = re.match(r"\w+", parts[hit.group(1)][0]).group(0)
                    if MARK + cont not in out:
                        out.append(MARK + cont)
                if not keep:
                    continue
                out.append(" ".join(keep) + "  " + rx.sub(lambda m: parts[m.group(1)][0], com))
                continue

            def sub(m):
                need.add(parts[m.group(1)][1])
                return parts[m.group(1)][0]
            bits = re.split(r'("(?:[^"\\]|\\.)*")', code)
            for k, b in enumerate(bits):
                if k % 2 == 0:
                    bits[k] = rx.sub(sub, b)
                elif rx.search(b):
                    why.append("%s:%d: in a string: %s" % (fname, no, l.strip()[:90]))
            code = "".join(bits)
        if not re.match(r"\s*//\s*FUNCTION:", com):
            com = rx.sub(lambda m: parts[m.group(1)][0], com)
        out.append(code + com)
    new = nl.join(out)
    # a generated data section that holds nothing any more
    new = re.sub(r"(?:\r?\n)*// ==== (?:data this file owns|datadefs)\b[^\n]*\n(?://[^\n=]*\n)*// ==== end (?:of data|datadefs) ====[^\n]*", "", new)
    return new, need


def declaration(s, parts):
    """None: not a declaration of a part. "" or the rest of the statement: the declaration without its parts."""
    ext = re.match(r'\s*extern\s+(?:"C"\s+)?(?![{])', s)
    body = s[ext.end():] if ext else s
    body = body.rstrip().rstrip(";")
    if re.match(r"\s*(return|typedef|using|goto|delete|#|static\s+__forceinline|if|else|for|while|case)\b", body):
        return None
    core = membername.Fix.strip_init(body)
    if not re.match(r"\s*[A-Za-z_][\w:<>\s\*&,\[\]\(\)+-]*$", core):
        return None
    p = membername.split_statement(core)
    if not p or not any(n in parts for _a, n, _b in p) or not re.search(r"[A-Za-z_]", p[0][0]):
        return None
    if len(p) > 1 and "=" in body:
        return None
    keep = [x for x in p if x[1] not in parts]
    if not keep:
        return ""
    b = re.sub(r"[\*&(].*$", "", keep[0][0], flags=re.S).rstrip()
    return ("extern " if ext else "") + b + " " + ", ".join(x[0][len(b):].strip() + x[1] + x[2] for x in keep) + ";"


def add_include(text, header):
    nl = "\r\n" if "\r\n" in text else "\n"
    lines = text.split(nl)
    at, depth = None, 0
    for i, l in enumerate(lines):
        if re.match(r"\s*#\s*if", l) and not re.match(r"\s*#\s*ifndef\s+\w+_H_?\w*\s*$", l):
            depth += 1
        elif re.match(r"\s*#\s*endif", l):
            depth -= 1
        elif depth <= 0 and re.match(r"\s*#\s*include\b", l) and ".cpp" not in l and ".inc" not in l:
            at = i
        elif at is not None and l.strip() and not re.match(r"\s*(//|/\*|#)", l):
            break
    if at is None:
        at = next((i for i, l in enumerate(lines) if re.match(r"\s*#\s*define\s+\w+_H_?\w*\s*$", l)), -1)
        if at < 0:
            at = next((i for i, l in enumerate(lines) if not l.startswith("//")), 0) - 1
    lines.insert(at + 1, '#include "%s"' % header)
    return nl.join(lines)


MARK = "// @partmember@ "


def builds(tree):
    """{src TU: files of its harness build} as tools/progress.py links them, with everything they include."""
    out = {}
    for f in tree.files:
        if f.startswith("src/") and f.endswith(".cpp"):
            stem = "harness/" + f[4:-4] + "."
            own = [f] + sorted(g for g in tree.files if g.startswith(stem) and g.endswith(".cpp"))
            out[f] = (own, set(own).union(*(tree.closure(g) for g in own)))
    return out


def define(tree, texts, containers, why):
    """Every harness build that lost the definition of a part and has none of the container gets one, with its address in an escape
    array (the game takes it; an object of the support library, compiled without /GL, would not count as escaped: o5x)."""
    text = lambda f: texts.get(f, tree.text[f])  # noqa: E731
    for cont, (typ, header, addr, *store) in containers.items():
        has = re.compile(r"^(?!extern\b)[A-Za-z_][\w:\s]*\b%s\s*(=[^\n]*)?;|(?i:alternatename):[^\n]*\b%s@@|^STORAGE\w*\(\w+,\s*%s\b" % (cont, cont, cont), re.M)
        mark = MARK + cont
        put = "%s %s;%s// 0x%08X (tools/partmember.py)" % (typ, cont, " " * max(1, 38 - len(typ) - len(cont)), addr)
        if store:
            put = ('__declspec(align(16)) char %sStorage[%s];   // 0x%08X (tools/partmember.py)\n'
                   '#pragma comment(linker, "/alternatename:%s=?%sStorage@@3PADA")') % (cont, store[0], addr, store[1], cont)
        put += "\nvoid *volatile harness_escape_%s[] = { &%s };" % (cont, cont)
        for heads in (True, False):
            for tu, (own, all_) in sorted(builds(tree).items()):
                lost = [f for f in sorted(all_) if f.startswith("harness/") and mark in text(f)]
                if not lost or any(has.search(text(f)) for f in all_):
                    continue
                pick = [f for f in lost if f.endswith((".h", ".inc"))] if heads else \
                    [f for f in own if f.endswith(".drv.cpp")] or [f for f in lost if ".nogl." not in f] or lost
                if not pick:
                    continue
                f = pick[0]
                t = text(f)
                nl = "\r\n" if "\r\n" in t else "\n"
                if "include/" + header not in tree.closure(f) and '#include "%s"' % header not in t:
                    put_h = add_include(t, header)
                    t = put_h
                if mark in t:
                    t = t.replace(mark, put.replace("\n", nl), 1)
                else:
                    t = add_include(t, "@@").replace('#include "@@"', put.replace("\n", nl), 1)
                texts[f] = t
                if ".nogl." in f:
                    why.append("%s: %s defined in a file compiled without /GL" % (f, cont))
                print("  %s defined in %s" % (cont, f))
    for f, t in list(texts.items()):
        texts[f] = re.sub(r"%s\w+\r?\n" % re.escape(MARK), "", t)


def config_rows(text, fname, parts):
    """The text of a config/*.csv with the parts' rows renamed (symbols.csv: `was g_x` goes into the notes) or dropped (the others)."""
    out = []
    for l in text.split("\n"):
        r = l.rstrip("\r").split(",")
        i = 0 if fname == "harness_objects.csv" else 1
        if len(r) <= i or r[i] not in parts:
            out.append(l)
        elif fname == "symbols.csv":
            expr = parts[r[i]][0]
            m = re.match(r"\(\([\w \*]+\)([\w.\[\]]+)\)$", expr)        # ((BYTE *)g_x.m_y): the member itself
            r[i] = m.group(1) if m else expr
            note = ",".join(r[6:])
            was = "was %s" % l.split(",")[1]
            r[6:] = ['"%s; %s' % (was, note[1:]) if note.startswith('"') else was + ("; " + note if note else "")]
            out.append(",".join(r) + ("\r" if l.endswith("\r") else ""))
    return "\n".join(out)


CONFIG = ("symbols.csv", "data_cppescape.csv", "data_noescape.csv", "harness_objects.csv")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("map")
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--not-file", nargs="*", default=[])
    ap.add_argument("--config", action="store_true", help="the rows of config/ instead: symbols.csv renamed, the others dropped")
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args()
    parts, containers = load(a.map)
    if a.config:
        own = {n: e for n, e in parts.items() if n != e[0] and re.fullmatch(r"\w+", n)}
        for f in CONFIG:
            p = os.path.join(ROOT, "config", f)
            old = open(p, encoding="utf-8", errors="surrogateescape", newline="").read()
            new = config_rows(old, f, own)
            a_, b_ = old.split("\n"), set(new.split("\n"))
            print("%s: %d rows" % (f, sum(l not in b_ for l in a_)))
            if a.v:
                print(*("    + " + l.strip()[:150] for l in new.split("\n") if l not in set(a_)), sep="\n")
            if a.apply and new != old:
                open(p, "w", encoding="utf-8", errors="surrogateescape", newline="").write(new)
        return
    tree = membername.Tree()
    why, changed, count, texts = [], [], collections.Counter(), {}
    for f in sorted(tree.files, key=lambda f: (not f.endswith(".h"), f)):
        if f in a.not_file:
            continue
        old = tree.text[f]
        new, need = rewrite(old, {n: e for n, e in parts.items() if n != e[0] or f != "include/" + str(e[1])}, why, f)
        for files, rx, to in RULES:
            if files.search(f):
                new = rx.sub(to, new)
        if new == old and not need:
            continue
        for h in sorted(x for x in need if x):
            if f != "include/" + h and "include/" + h not in tree.closure(f):
                new = add_include(new, h)
                print("  #include %s added to %s" % (h, f))
        texts[f] = new
    define(tree, texts, containers, why)
    for f, new in texts.items():
        old = tree.text[f]
        changed.append(f)
        count[f.split("/")[0]] += 1
        if a.v:
            was, now = set(old.splitlines()), set(new.splitlines())
            print("%s: %d lines replaced or deleted" % (f, sum(l not in now for l in old.splitlines())))
            for l in new.splitlines():
                if l not in was:
                    print("    + " + l.strip()[:150])
        if a.apply:
            open(os.path.join(ROOT, f), "w", encoding="utf-8", errors="surrogateescape", newline="").write(new)
    for w in why:
        print("left: " + w)
    print("%d parts, %s%s" % (len(parts), dict(count), " written" if a.apply else ""))
    for f in changed:
        print("  " + f)


if __name__ == "__main__":
    main()

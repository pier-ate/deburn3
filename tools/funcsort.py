"""Put the functions of a source file into the game's address order (p4x).

usage: python tools/funcsort.py FILE.cpp .. [--apply] [-v]

A native (non-/GL) object lays its functions out in source order, so a link of our objects gives the game's image only
when every file's functions stand in address order (src/eaonline, tools/ealink.py). The file is cut into its top-level
items: comments, declarations, preprocessor blocks, helpers, and functions with a `// FUNCTION: 0x..` annotation. The
functions are written in address order; every other item goes with the function it stood in front of, or, where an
earlier function needs it (it mentions a name the item declares), in front of that one, with whatever the item itself
needs. Relative order of the items in front of one function is kept. Nothing is rewritten: only whole items move.
Dry run without --apply (prints the number of functions that move). Compile afterwards: a function that is now called
before its definition may need a prototype. Tests: tools/test_funcsort.py.
"""
import re
import sys

ANN = re.compile(r"^// FUNCTION: (0x[0-9A-Fa-f]+)", re.M)
WORD = re.compile(r"[A-Za-z_]\w*")
KEY = set("if else for while do switch case default break continue return goto sizeof struct union enum typedef static "
          "const volatile extern inline unsigned signed int char short long float double void bool class public private "
          "__inline __forceinline __cdecl __stdcall __declspec __int64 noinline align register".split())


def strip(text):
    """text with comments, strings and character constants blanked, same length"""
    out, i, n = list(text), 0, len(text)
    while i < n:
        c, d = text[i], text[i:i + 2]
        if d == "//":
            j = text.find("\n", i)
            j = n if j < 0 else j
        elif d == "/*":
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            j += 1
        else:
            i += 1
            continue
        for k in range(i, min(j, n)):
            if out[k] != "\n":
                out[k] = " "
        i = j
    return "".join(out)


def items(text):
    """the top-level items of a file as texts whose concatenation is the file"""
    raw, code = text.splitlines(True), strip(text).splitlines(True)
    out, cur, depth, cond, seen, define = [], [], 0, 0, False, False
    levels = []
    for r, c in zip(raw, code):
        s = c.strip()
        cur.append(r)
        d = re.match(r"#\s*(if|el|endif)", s)               # `#if .. if (a) { #else if (b) { #endif`: one brace, not two
        if d and d.group(1) == "if":
            levels.append(depth)
        elif d and levels:
            depth = levels[-1] if d.group(1) == "el" else depth
            if d.group(1) == "endif":
                levels.pop()
        if define or re.match(r"#\s*define\b", s):          # a macro ends with its first line without a backslash
            define, seen = r.rstrip().endswith("\\"), True
            if not define and depth == 0 and cond == 0:
                out.append("".join(cur))
                cur, seen = [], False
            continue
        if s.startswith("#") and (depth == 0 or cond):
            if re.match(r"#\s*if", s):
                cond += 1
            elif re.match(r"#\s*endif", s):
                cond -= 1
            if cond == 0 and not r.rstrip().endswith("\\"):
                out.append("".join(cur))
                cur, seen = [], False
            else:
                seen = True
            continue
        if re.match(r'extern\s+\{\s*$', s) and 'extern "C"' in r and depth == 0:    # extern "C" { opens no level
            out.append("".join(cur))
            cur, seen = [], False
            continue
        if s == "}" and depth == 0:                                                 # .. and its end
            out.append("".join(cur))
            cur, seen = [], False
            continue
        depth += c.count("{") - c.count("}")
        seen = seen or bool(s)
        if seen and depth == 0 and cond == 0 and s.endswith(("}", ";")):
            out.append("".join(cur))
            cur, seen = [], False
    if cur:
        out.append("".join(cur))
    return out


def declares(item):
    """names an item gives to the code behind it"""
    code = strip(item)
    names = set(re.findall(r"#\s*define\s+(\w+)", code))
    body = re.sub(r"^\s*#.*$", "", code, flags=re.M)
    names |= set(re.findall(r"\b(?:struct|union|enum|class)\s+(\w+)\s*(?::[^{;()]*)?\{", body))
    for m in re.finditer(r"\benum\b[^{;]*\{([^}]*)\}", body):
        names |= set(re.findall(r"(\w+)\s*(?:=[^,}]*)?(?:,|$)", m.group(1).strip()))
    flat, depth = [], 0
    for ch in body:
        if ch == "}":
            depth -= 1
        if depth == 0:
            flat.append(ch)
        if ch == "{":
            depth += 1
    flat = "".join(flat)
    if "typedef" in flat:
        m = re.search(r"\(\s*(?:\w+\s*)?\*\s*(\w+)\s*\)", flat)
        names |= {m.group(1)} if m else set(re.findall(r"(\w+)\s*(?:\[[^\]]*\]\s*)*;", flat))
    elif "(" in flat and not re.search(r"=", flat.split("(")[0]):
        for st in re.split(r"[;}]", flat):
            m = re.search(r"(\w+)\s*\(", st)
            if m:
                names.add(m.group(1))
    else:
        names |= set(re.findall(r"(\w+)\s*(?:\[[^\]]*\]\s*)*(?:=|;|,)", flat))
    return names - KEY


def resort(text):
    """(new text, number of functions out of order)

    (q5x) An include that stood between two functions goes in front of the first one, with the switches (`#define`) right in front of it; a plain
    function that is now called before its definition gets a prototype."""
    from filesplit import Refused, pieces, prototype, seated
    v = [int(x, 16) for x in ANN.findall(text)]
    if v == sorted(v):
        return text, 0
    its = seated(pieces(text))
    fn = [i for i, t in enumerate(its) if ANN.search(t)]
    if not fn:
        return text, 0
    va = {i: int(ANN.search(its[i]).group(1), 16) for i in fn}
    want = sorted(fn, key=lambda i: va[i])
    if want == fn:
        return text, 0
    up = set()
    for i in range(fn[0] + 1, fn[-1]):
        if i not in va and re.search(r'^\s*#\s*include\s*["<][^">]*\.h[">]', its[i], re.M):
            up.add(i)
            j = i - 1
            while j > fn[0] and re.match(r"(\s*//[^\n]*\n|\s*\n)*\s*#\s*define\b", its[j]) and j not in va:
                up.add(j)
                j -= 1
    if up:
        its = its[:fn[0]] + [its[i] if its[i].endswith("\n") else its[i] + "\n" for i in sorted(up)] + [t for i, t in enumerate(its) if i >= fn[0] and i not in up]
        fn = [i for i, t in enumerate(its) if ANN.search(t)]
        va = {i: int(ANN.search(its[i]).group(1), 16) for i in fn}
        want = sorted(fn, key=lambda i: va[i])
    pos, words = {f: k for k, f in enumerate(want)}, {f: set(WORD.findall(strip(its[f]))) for f in fn}
    head, tail = its[:fn[0]], its[fn[-1] + 1:]
    # the first function's own helpers stay in the head: they stand in front of everything already
    other = [i for i in range(fn[0], fn[-1] + 1) if i not in va]
    owner = {i: next(f for f in fn if f > i) for i in other}
    decl = {i: declares(its[i]) for i in other}
    used = {i: set(WORD.findall(strip(its[i]))) for i in range(len(its))}
    done, out = set(), list(head)

    def need(i):
        r = {j for j in other if j not in done and j < 10 ** 9 and j != i and decl[j] & used[i]}
        for j in list(r):
            done.add(j)
        for j in list(r):
            r |= need(j)
        return r

    for f in want:
        mine = {i for i in other if owner[i] == f and i not in done}
        done |= mine
        r = set(mine)
        for i in sorted(mine) + [f]:
            r |= need(i)
        mine, talk = sorted(r), set(words[f]).union(*[used[i] for i in r] or [set()])
        for g in sorted(fn):                                # stood in front of f, stands behind it now, and f uses it
            if g < f and pos[g] > pos[f]:
                c = re.sub(r"__declspec\s*\([^)]*\)|CONV_\w+\([^)]*\)", "", strip(its[g]))
                m = re.search(r"([\w:~]+)\s*\(", re.sub(r"^\s*#[^\n]*", "", c, flags=re.M))
                if m and ":" not in m.group(1) and m.group(1) in talk and "HEADER_INLINE" not in m.group(1):
                    p = re.match(r"(?:\s*(?://[^\n]*|#[^\n]*)?\n)*", its[g]).end()
                    try:
                        t = prototype(its[g][p:])
                    except Refused:
                        continue
                    r = {j for j in other if (j not in done or j in mine) and decl[j] & set(WORD.findall(t)) - {m.group(1)}}      # the types it names
                    done |= r
                    for j in list(r):
                        r |= need(j) | {k for k in mine if k < j and decl[k] & used[j]}
                    out += [its[i] for i in sorted(r)] + [t]
                    mine = [i for i in mine if i not in r]
        out += [its[i] for i in mine] + [its[f]]
    moved = sum(1 for a, b in zip(fn, want) if a != b)
    return "".join(out + tail), moved


def main(argv):
    apply, verbose, files = "--apply" in argv, "-v" in argv, [a for a in argv if not a.startswith("-")]
    if not files:
        print(__doc__)
        return 2
    for p in files:
        with open(p, encoding="utf-8", newline="") as f:
            old = f.read()
        new, moved = resort(old.replace("\r\n", "\n"))
        if "\r\n" in old:
            new = new.replace("\n", "\r\n")
        print("%s: %d functions stand elsewhere in address order" % (p, moved))
        if verbose:
            for t in items(old.replace("\r\n", "\n")):
                if not ANN.search(t) and declares(t):
                    print("   item", sorted(declares(t)))
        if apply and moved:
            with open(p, "w", encoding="utf-8", newline="") as f:
                f.write(new)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

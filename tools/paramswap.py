#!/usr/bin/env python3
"""(esc656) Parameter names in another order between a function's declarations and its definition.

Two parameters of the same type can swap between a header declaration and the definition without any
compile or link error: the mangled name is the same. Callers then pass each argument for the *other*
role. The harness cannot see it (drivers and stand-ins follow the header; each side matches on its own);
only a build that links the real callers to the real body misbehaves. Found with SetupFlareA 0x32DC0:
header `(p, a, height, size)`, definition `(a, p, height, size)`: the MVP scaled the sun's direction by
128 as the flare colour (a blood red sun).

Text scan, no compile (~3 s): every free/member function *definition* in src/ against every other
prototype of the same name and the same parameter type list in src/, include/ and harness/. A row is
printed when a parameter name of one occurs at another position of the other (SWAP), sorted so that
definition-vs-header rows of src/ come first. Renamed parameters (no shared name at another position)
are not reported.

  python tools/paramswap.py [name-substr ..] [--all]     # --all: also harness-only pairs
Output: build/reports/paramswap.tsv
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIG = re.compile(r"^(?![ \t#/])(?:[\w:<>\*&~,\[\] ]|__\w+(?:\([^()]*\))?)*?\b((?:\w+::)*~?\w+)\s*\(([^()]*(?:\([^()]*\)[^()]*)*)\)"
                 r"\s*(const)?\s*(;|\{|$)", re.M)
KEYWORDS = {"if", "while", "for", "switch", "return", "sizeof", "defined", "PIN_METHOD", "PIN_FN", "typedef"}


def split_params(s):
    out, depth, cur = [], 0, ""
    for ch in s:
        if ch in "(<[":
            depth += 1
        elif ch in ")>]":
            depth -= 1
        if ch == "," and depth == 0:
            out.append(cur)
            cur = ""
        else:
            cur += ch
    if cur.strip():
        out.append(cur)
    return [p.strip() for p in out]


def parse_param(p):
    """-> (type, name) of one parameter; name '' when unnamed."""
    p = re.sub(r"/\*.*?\*/", "", p).split("=")[0].strip()
    m = re.match(r"(.*\(\s*[\w:]*\*\s*)(\w*)(\s*\).*)$", p)          # function pointer
    if m:
        return re.sub(r"\s+", "", m.group(1) + m.group(3)), m.group(2)
    m = re.match(r"(.*?)(\b[A-Za-z_]\w*)?\s*((?:\[[^\]]*\])*)$", p)
    typ, name, arr = m.group(1), m.group(2) or "", m.group(3)
    if not typ.strip() or typ.strip() in ("const", "unsigned", "signed", "struct", "class", "volatile"):
        typ, name = p, ""                                          # `int`, `unsigned int`: no name
    typ = re.sub(r"\b(struct|class)\s+", "", typ + arr)
    return re.sub(r"\s+", "", typ), name


def scan(path):
    try:
        text = open(path, encoding="utf-8", errors="replace").read()
    except OSError:
        return
    text_nc = re.sub(r"//[^\n]*", "", text)
    for m in SIG.finditer(text_nc):
        name, params, end = m.group(1), m.group(2), m.group(4)
        if name.split("::")[-1] in KEYWORDS or not params.strip() or params.strip() == "void":
            continue
        if end == "":                                              # definition with `{` on the next line?
            rest = text_nc[m.end():m.end() + 200].lstrip()
            if not rest.startswith("{"):
                continue
            end = "{"
        ps = [parse_param(p) for p in split_params(params)]
        if len(ps) < 2:
            continue
        line = text_nc.count("\n", 0, m.start()) + 1
        yield name, tuple(t for t, _ in ps), tuple(n for _, n in ps), end == "{", line


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    show_all = "--all" in sys.argv
    protos = {}                                                    # (short name, types) -> [(rel, line, names, isdef, full)]
    for top in ("src", "include", "harness"):
        for dp, _, fns in os.walk(os.path.join(ROOT, top)):
            for fn in fns:
                if not fn.endswith((".cpp", ".h")) or fn.startswith("_variant_"):
                    continue
                path = os.path.join(dp, fn)
                rel = os.path.relpath(path, ROOT).replace("\\", "/")
                for name, types, names, isdef, line in scan(path):
                    protos.setdefault((name.split("::")[-1], types), []).append((rel, line, names, isdef, name))
    rows = []
    for (short, types), occ in protos.items():
        if args and not any(a in short for a in args):
            continue
        defs = [o for o in occ if o[3] and o[0].startswith("src/")]
        if not defs and show_all:
            defs = [o for o in occ if o[3]]
        for d in defs:
            for o in occ:
                if o is d or o[2] == d[2]:
                    continue
                if not show_all and not (o[0].startswith(("include/", "src/")) or d[0].startswith("src/")):
                    continue
                # a qualified name on one side must agree with the other's qualification when both have one
                if "::" in d[4] and "::" in o[4] and d[4] != o[4]:
                    continue
                moved = [n for i, n in enumerate(d[2]) if n and n in o[2] and o[2].index(n) != i
                         and types[i] == types[o[2].index(n)]]
                if moved:
                    prio = 0 if o[0].startswith("include/") else 1 if o[0].startswith("src/") else 2
                    rows.append((prio, short, f"{d[0]}:{d[1]}", ",".join(d[2]), f"{o[0]}:{o[1]}", ",".join(o[2]),
                                 ",".join(moved)))
    rows = sorted(set(rows))
    out = os.path.join(ROOT, "build", "reports", "paramswap.tsv")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w", encoding="utf-8") as f:
        f.write("where\tfunction\tdefinition\tdef_names\tother\tother_names\tmoved\n")
        for prio, short, dl, dn, ol, on, mv in rows:
            f.write("\t".join((("header", "src", "harness")[prio], short, dl, dn, ol, on, mv)) + "\n")
            print(f"SWAP {('header', 'src', 'harness')[prio]:7s} {short}: {dl} ({dn})  vs  {ol} ({on})")
    print(f"{len(rows)} row(s) -> {os.path.relpath(out, ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

"""deburn3 web build: find code that reads a function's stack arguments as one block through the address of one
parameter (`(const CFeIdPair *)&type` reads `index` as the next dword). On x86 the arguments are consecutive on
the stack, so this works in the game and in the native port; on WebAssembly parameters are locals, and the bytes
after a spilled parameter are something else (docs/research/pc-port-web.md "Arguments as a block").

usage: python tools/webparamaddr.py [paths ..]   -> candidate lines (a parameter's address cast to another
pointer type, indexed, or offset); each needs a look, the fix is a web substitution (tools/webbuild.py WEB_SUBST)
"""
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEF_RE = re.compile(r"^[A-Za-z_][\w:<>,\s\*&~]*?\b([A-Za-z_]\w*(?:::~?[A-Za-z_]\w*)?)\s*\(([^;{}]*)\)\s*(?:const\s*)?\{",
                    re.M)


def params(plist):
    out = []
    for p in plist.split(","):
        p = re.sub(r"=.*$", "", p).strip()
        m = re.search(r"([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?$", p)
        if m and m.group(1) not in ("void", "int", "float", "char", "bool", "unsigned", "const"):
            out.append(m.group(1))
    return out


def body_end(text, i):
    depth = 0
    while i < len(text):
        c = text[i]
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return i


def main():
    paths = sys.argv[1:] or glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)
    hits = 0
    for p in sorted(paths):
        text = open(p, encoding="utf-8", errors="replace").read()
        for m in DEF_RE.finditer(text):
            ps = params(m.group(2))
            if not ps:
                continue
            start = m.end() - 1
            end = body_end(text, start)
            body = text[start:end]
            for name in ps:
                # (Struct *)&param (not a scalar reinterpretation), (&param)[k], &param + k: reads past the parameter
                rx = re.compile(r"\(\s*(?:const\s+)?(?!(?:unsigned\s+)?(?:int|float|bool|char|short|long|DWORD|BYTE|"
                                r"WORD|UINT|unsigned|signed|double|void)\b)[\w:]+\s*\*\s*\)\s*&" + name +
                                r"\b(?!\s*(?:->|\.|\[))|\(\s*&" + name + r"\s*\)\s*\[|\(\s*&" + name +
                                r"\s*\+|&" + name + r"\s*\+\s*\d")
                for mm in rx.finditer(body):
                    line = text.count("\n", 0, start + mm.start()) + 1
                    src = text.split("\n")[line - 1].strip()
                    print(f"{os.path.relpath(p, ROOT)}:{line}: {m.group(1)}({name}): {src[:150]}")
                    hits += 1
    print(f"{hits} candidates")


if __name__ == "__main__":
    main()

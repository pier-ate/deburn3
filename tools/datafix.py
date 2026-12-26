"""Rewrites the definitions tools/datalayout.py calls FORM into the form that puts them into the game's block (p9x).

    E  0x4A1C70-0x4A1F6F   `int g_x;`                          ->  `int g_x = 0;`
    F  0x4A1F70-0x4A438F   `CVec2 g_x;`                        ->  `CVec2 g_x(0.0f, 0.0f);`
    B  0x3F7CA0-0x41A7AB   `SVec2Init g_xData = { .. };` + macro  ->  `CVec2 g_x(..);`, `extern CVec2 g_x;`, macro removed (four numbers: CVec4F)
    G  0x4A4390-0x754797   `float g_x = 26.0f;`                ->  `float g_x = StartValue(26.0f);`

usage: python tools/datafix.py --tu physics/physics_002 .. [--blocks EFB] [--apply]        no compile; a dry run without --apply
Only one-line definitions with one declarator; everything else is printed as `by hand`. A definition of the same object in a harness file
is printed too: it must become `extern` or go. Afterwards: tools/progress.py and tools/tuscore.py --cmp per file, and a relink.
"""
import argparse
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import datalayout  # noqa: E402

ROOT = datalayout.ROOT
VEC = {"2": "CVec2", "4": "CVec4F"}                      # CVec4F: include/core/vec4init.h


def tail(line, code_len):
    """Keep the comment in its column."""
    k = line.find("//")
    return line if k < 0 else line[:k].rstrip().ljust(max(k, code_len)) + " " * (0 if len(line[:k].rstrip()) < k else 1) + line[k:]


def put(code, line):
    k = line.find("//")
    if k < 0:
        return code
    return code.ljust(k - 1) + " " + line[k:] if len(code) < k else code + " " + line[k:]


def zero_of(o, code):
    if "[" in code or not re.search(r"\b(?:float|int|bool|short|char|unsigned|long)\b|\*", code):
        return "{ 0 }"
    if "*" in code:
        return "0"
    return "0.0f" if re.search(r"\bfloat\b", code) else "false" if re.search(r"\bbool\b", code) else "0"


def fix(o, lines, blocks):
    """The new text of line o.line, or None."""
    line = lines[o.line - 1]
    code = line.split("//")[0].rstrip()
    if o.verdict != "FORM" or o.block not in blocks:
        return None
    if o.block == "E" and o.form == "D" and re.match(r"[\w\s*:]+(\[[^\]]*\]\s*)*;$", code):
        return put(code[:-1].rstrip() + " = " + zero_of(o, code) + ";", line)
    m = re.match(r"(CVec2)\s+(\w+)\s*;$", code)          # a CVec4 needs CVec4F, so also its declarations: by hand
    if o.block == "F" and m:
        return put("%s %s(%s);" % (m.group(1), m.group(2), ", ".join(["0.0f"] * int(m.group(1)[4]))), line)
    m = re.match(r"SVec([24])Init\s+(\w+)Data\s*=\s*\{\s*([^{}]*?)\s*\}\s*;$", code)
    if o.block == "B" and m and len(m.group(3).split(",")) == int(m.group(1)):
        return put("%s %s(%s);" % (VEC[m.group(1)], m.group(2), m.group(3)), line)
    m = re.match(r"(float|int)\s+(\w+)\s*=\s*([-\w.]+)\s*;$", code)
    if o.block == "G" and o.form in "AE" and m:
        return put("%s %s = StartValue(%s);" % m.groups(), line)
    return False


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--tu", nargs="+", required=True)
    ap.add_argument("--blocks", default="EFB")
    ap.add_argument("--apply", action="store_true")
    a = ap.parse_args(argv)
    objs, _none, order = datalayout.collect(None, False, print)
    datalayout.judge(objs, order, datalayout.readers())
    texts, macros = {}, {}
    n = 0

    def load(p):
        p = os.path.normpath(p)
        if p not in texts:
            texts[p] = open(p, encoding="utf-8", newline="").read().split("\n")
        return texts[p]
    files = glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True) + glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)
    for o in objs:
        if o.tu not in a.tu or o.verdict != "FORM" or o.block not in a.blocks:
            continue
        p = os.path.join(ROOT, "src", o.tu + ".cpp")
        lines = load(p)
        new = fix(o, lines, a.blocks)
        if not new:
            print("by hand  %s:%d %#x %s/%s  %s" % (o.tu, o.line, o.a, o.block, o.form, lines[o.line - 1].strip()[:110]))
            continue
        cr = "\r" if lines[o.line - 1].endswith("\r") else ""
        lines[o.line - 1] = new.rstrip("\r") + cr
        n += 1
        print("%s:%d  %s" % (o.tu, o.line, new.strip()))
        if o.name.endswith("Data") and o.block == "B":
            macros[o.name] = o
    if macros:
        rx = re.compile(r"\b(%s)\b" % "|".join(macros))
        for p in files + glob.glob(os.path.join(ROOT, "harness", "**", "*.*"), recursive=True):
            if not p.endswith((".h", ".cpp")):
                continue
            p = os.path.normpath(p)
            text = texts[p] if p in texts else open(p, encoding="utf-8", errors="replace", newline="").read().split("\n")
            if not any(rx.search(t) for t in text):
                continue
            out = []
            for t in text:
                m = rx.search(t)
                if m and re.match(r"\s*#define\s+%s\s+\(\((?:const )?CVec[24] &\)%s\)" % (m.group(1)[:-4], m.group(1)), t):
                    print("%s: - %s" % (os.path.relpath(p, ROOT), t.strip()))
                    continue
                m2 = re.match(r"extern SVec([24])Init (\w+)Data;(.*)$", t)
                if m and m2:
                    t = "extern %s %s;%s" % (VEC[m2.group(1)], m2.group(2), re.sub(r"\s*\(b4x\) static bytes in the game: core/vec4init\.h", "", m2.group(3)))
                    print("%s: %s" % (os.path.relpath(p, ROOT), t.strip()))
                elif m:
                    print("LEFT %s: %s" % (os.path.relpath(p, ROOT), t.strip()[:120]))
                out.append(t)
            texts[p] = out
    for p in glob.glob(os.path.join(ROOT, "harness", "**", "*.*"), recursive=True):
        if p.endswith((".h", ".cpp")):
            for i, t in enumerate(open(p, encoding="utf-8", errors="replace").read().split("\n"), 1):
                for k in macros:
                    if re.match(r"(?!extern)\w[\w\s]*\b%s\b" % k[:-4], t):
                        print("HARNESS %s:%d  %s" % (os.path.relpath(p, ROOT), i, t.strip()[:120]))
    print("%d definitions, %d files%s" % (n, len(texts), "" if a.apply else " (dry run)"))
    if a.apply:
        for p, l in texts.items():
            open(p, "w", encoding="utf-8", newline="").write("\n".join(l))


if __name__ == "__main__":
    main()

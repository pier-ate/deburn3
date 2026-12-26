"""(q21x) One name per object for constants that other files still read under an old name (header-constants.md, "q15x" merge items 3 and 4).

The owner defines `extern const T kNew(..)`; the readers declare `extern float g_fe_X;` (or SVec2Init g_fe_XData plus a #define) and somebody defines
g_fe_X a second time. The tool
  - drops the old definitions in src/ (one line, or up to `};`),
  - makes the readers' declarations `extern const T kNew;` and renames the uses,
  - gives the harness files that defined the old name `extern const T kNew` filled at start-up from a table (the value stays unknown to LTCG, as in the
    game for a constant with a start-up function; a constant of .data keeps the real value visible: see --visible),
  - adds `const` to `&g_fe_X` in escape arrays by a cast.
usage: python tools/crossname.py LIST.txt [--only NAME,..] [--apply]
LIST: lines `old new owner.cpp` (# comments).
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
FIELDS = {"float": 1, "CVec2": 2, "CVec4": 4, "CVec4F": 4, "CTexRect": 4}


def load():
    out = {}
    for b in ("src", "include", "harness"):
        for d, _s, fs in os.walk(os.path.join(ROOT, b)):
            for f in fs:
                if f.endswith((".cpp", ".h", ".inc")):
                    p = os.path.relpath(os.path.join(d, f), ROOT).replace("\\", "/")
                    out[p] = open(os.path.join(ROOT, p), encoding="utf-8", newline="").read()
    return out


def main():
    a = sys.argv[1:]
    only = a[a.index("--only") + 1].split(",") if "--only" in a else None
    rows = [l.split("#")[0].split() for l in open(a[0], encoding="utf-8")]
    rows = [r for r in rows if len(r) == 3 and (not only or r[0] in only)]
    T = load()
    old_t = dict(T)
    for old, new, owner in rows:
        m = re.search(r"^(?:extern )?const (\w+) %s(\[\d*\])?" % new, T[owner], re.M)
        if not m:
            print("%s: no definition of %s" % (owner, new))
            continue
        ty, arr = m.group(1), m.group(2) or ""
        T[owner] = re.sub(r"^const (\w+ %s\b)" % new, r"extern const \1", T[owner], flags=re.M)
        n = FIELDS[ty] * (int(arr[1:-1]) if arr else 1)
        any_ = r"\b%s(?:Data)?\b" % old
        for p, t in T.items():
            if not re.search(any_, t):
                continue
            nl = "\r\n" if "\r\n" in t else "\n"
            lines, out, k = t.replace("\r\n", "\n").split("\n"), [], 0
            decl = "extern const %s %s%s;" % (ty, new, arr)
            told = False
            while k < len(lines):
                l = lines[k]
                k += 1
                code, _s, note = l.partition("//")
                if not re.search(any_, code):
                    out.append(re.sub(any_, new, l) if "//" in l and re.search(any_, l) else l)
                    continue
                if re.match(r"\s*#define %s " % old, code):
                    continue
                parts = re.findall(r"[^;{]*(?:\{[^{}]*\})?[^;]*;", code)
                isdecl = re.match(r"\s*(extern )?(const )?(int|float|CVec\w+|SVec\w+|CTexRect\w*) +[^()=]*%s" % any_, code) or re.match(r"\s*\w+ %s\(" % old, code)
                if isdecl and "{" in code and ";" not in code:      # a table over several lines
                    while ";" not in lines[k]:
                        k += 1
                    k += 1
                    parts, code = [], ""
                if not isdecl:
                    c = re.sub(r"(&?)\b%s\b(?!\[)" % old, r"(void *)\1" + new, code) if re.search(r"void \*volatile", "".join(out[-3:]) + code) else code
                    out.append(re.sub(r"\b%s\b" % old, new, c) + _s + note)
                    continue
                keep = []
                for q in parts:
                    if not re.search(any_, q):
                        keep.append(q)
                        continue
                    head = re.match(r"\s*(extern )?(const )?\w+\s+", q)
                    body = q[head.end():].rstrip().rstrip(";")
                    items, deep = [""], 0
                    for c in body:
                        deep += (c in "({[") - (c in ")}]")
                        if c == "," and not deep:
                            items.append("")
                        else:
                            items[-1] += c
                    items = [i.strip() for i in items]
                    items = [i for i in items if not re.match(any_, i)]
                    if items:
                        keep.append(q[:head.end()] + ", ".join(items) + ";")
                    if p.startswith("harness/") and not head.group(1):
                        vals = "s_%s[%d]" % (new, n)
                        args = ", ".join("s_%s[%d]" % (new, i) for i in range(n))
                        keep.append("static volatile float %s; extern const %s %s%s%s;" % (
                            vals, ty, new, arr, " = { %s }" % args if arr else " = %s" % args if n == 1 else "(%s)" % args))
                        told = True
                    elif not told and head.group(1) and p != owner:
                        keep.append(decl)
                        told = True
                if keep and told and ty == "CVec4F" and "core/vec4init.h" not in "".join(out):
                    out.append('#include "core/vec4init.h"')
                if keep:
                    out.append(" ".join(x.strip() for x in keep) + ("  " + _s + note if note else ""))
            T[p] = nl.join(out)
            left = [i + 1 for i, l in enumerate(out) if re.search(any_, l)]
            print("%-26s %-28s %s%s" % (old, new, p, " LEFT %s" % left if left else ""))
    files = [p for p in T if T[p] != old_t[p]]
    if "--apply" in a:
        for p in files:
            with open(os.path.join(ROOT, p), "w", encoding="utf-8", newline="") as h:
                h.write(T[p])
    else:
        import difflib
        for p in files:
            print("\n".join(x[:190] for x in difflib.unified_diff(old_t[p].splitlines(), T[p].splitlines(), p, "", n=0, lineterm="") if x[:2] != "@@"))
    print("%d files%s" % (len(files), "" if "--apply" in a else " (dry run)"))


if __name__ == "__main__":
    main()

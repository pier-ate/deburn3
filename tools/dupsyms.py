"""Find functions defined (after a `// FUNCTION:` annotation) with the same name AND parameters in more than
one src/ TU, for different addresses.

usage: python tools/dupsyms.py

Two TUs that each define a non-static function with the same signature link fine in their own harnesses but
break the whole-program link (tools/ltcgfull.py: "fatal error LNK1179: duplicate COMDAT"). That is how two
different functions both named CompareByFloat4 (0x1A46B0, 0x1AAEE0) stopped ltcgfull. Overloads with different
parameter types mangle differently and are fine. Exit 1 if any clash is found.
"""
import collections
import glob
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
ANN = re.compile(r"//\s*FUNCTION:\s*(0x[0-9a-fA-F]+)[^\n]*\n((?:[ \t]*//[^\n]*\n)*)[ \t]*([^\n{;(]*)\(([^)]*)\)")


def param_types(params):
    """'const SEventKey *key, int n' -> 'const SEventKey *,int' (drop parameter names)."""
    out = []
    for p in params.split(","):
        p = re.sub(r"\s+", " ", p.strip())
        p = re.sub(r"\s*\b[A-Za-z_]\w*$", "", p) if re.search(r"[\w*&]\s+[A-Za-z_]\w*$|[*&][A-Za-z_]\w*$", p) else p
        out.append(p.replace(" *", "*").replace(" &", "&"))
    return ",".join(x for x in out if x and x != "void")


def main():
    seen = collections.defaultdict(list)
    for p in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        if os.path.basename(p).startswith("_variant_"):
            continue
        text = re.sub(r"^#if 0\b.*?^#endif", "", open(p, encoding="utf-8", errors="replace").read(), flags=re.S | re.M)
        for m in ANN.finditer(text):
            decl = m.group(3).strip()
            if not decl or decl.split()[-1].isupper() or re.search(r"\bstatic\b|\binline\b|__forceinline", decl):
                continue
            key = decl.split()[-1].lstrip("*&") + "(" + param_types(m.group(4)) + ")"
            seen[key].append((int(m.group(1), 16), os.path.relpath(p, ROOT).replace("\\", "/")))
    dups = {n: v for n, v in seen.items() if len({va for va, _ in v}) > 1 and len({f for _, f in v}) > 1}
    for n, v in sorted(dups.items()):
        print(f"{n}: " + ", ".join(f"{va:#x} {f}" for va, f in sorted(v)))
    print(f"{len(dups)} signatures defined for different addresses in different TUs", file=sys.stderr)
    sys.exit(1 if dups else 0)


if __name__ == "__main__":
    main()

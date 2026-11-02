"""deadscan.py (esc349, promoted in esc360): heuristic scan of src/ function bodies for behaviour-bug source forms.

Since the 2026-11-01 MVP relink (RULES.md): a store to a dead copy of a local (`T tmp = x; tmp.f = 0;` never read
again) is a behaviour bug unless our build is byte-identical without the store, and so is `a[(bool)3]`. Four such
bodies came from the decompdecomp import (0x2F380, 0x35A80, 0x86E70, 0x109190) plus 0x10EFB0's `row[(bool)3]`.
This lists candidates; read each one, most are fine:
  UNUSED     a non-scalar local that is never mentioned again (often a ctor/dtor or an RAII object: fine)
  DEAD-COPY  a non-scalar local that is only ever stored into (`tmp.f = v`), never read: the classic bug
  TAIL-STORE a non-scalar local whose LAST use is a member store (the store may be dead)
  BOOLIDX    an index cast `[(bool)...]`
Scalar locals, keywords and comments are ignored. Pure text heuristics: it does not parse C++, so a use inside a
macro, a lambda or a nested block can hide or fake a finding.

usage:
    python tools/deadscan.py                         # every annotated function in src/
    python tools/deadscan.py render/ game/gameobj    # only TUs whose path (rel to src/, no .cpp) contains one of these
    python tools/deadscan.py --va 0x2F380 0x35A80
    python tools/deadscan.py --vas-from build/agent_esc349/imported.json   # VAs = keys of a JSON object / list
    python tools/deadscan.py --kinds all             # also UNUSED (default: DEAD-COPY,TAIL-STORE,BOOLIDX)
Prints `va  tu  kind  detail` rows and the count on stderr. Read-only (src/ only, no builds).
"""
import argparse
import glob
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
ANN = re.compile(r"^\s*//\s*FUNCTION:\s*0x([0-9A-Fa-f]+)")
KW = {"return", "else", "case", "goto", "delete", "new", "const", "unsigned", "signed", "static", "volatile",
      "struct", "class", "register", "sizeof", "typedef", "if", "while", "for", "do", "switch", "throw", "using",
      "namespace", "template", "typename", "inline", "extern"}
SCALAR = {"int", "float", "char", "short", "long", "bool", "double", "void", "unsigned", "BOOL", "DWORD", "WORD",
          "BYTE", "UINT", "u8", "u16", "u32", "s32", "f32", "__int64", "size_t", "uintptr_t", "intptr_t"}
DECL = re.compile(r"(?:^[ \t]*|(?<=[;{}])\s*)(?:const\s+|static\s+)?([A-Za-z_]\w*(?:\s*::\s*\w+)?)\s+(\w+)\s*"
                  r"(?:\[\w*\])?\s*(=[^;]*|\([^;]*\))?;", re.M)
MEMBER_STORE = re.compile(r"\s*(\.\s*\w+(?:\s*\[[^\]]*\])?(?:\s*\.\s*\w+)*)\s*([-+*/|&^]?=)(?!=)")


def strip_comments(s):
    s = re.sub(r"/\*.*?\*/", " ", s, flags=re.S)
    return re.sub(r"//[^\n]*", " ", s)


def scan_body(body):
    """[(kind, detail)] for one comment-stripped function body."""
    out = []
    for m in DECL.finditer(body):
        ty, name = m.group(1), m.group(2)
        if ty in KW or ty in SCALAR or name in KW:
            continue
        rest = body[m.end():]
        uses = list(re.finditer(r"(?<![\w.>])" + re.escape(name) + r"\b", rest))
        if not uses:
            if name.startswith("m_"):   # a member of a struct/class defined between two annotations, not a local
                continue
            out.append(("UNUSED", "%s %s" % (ty, name)))
            continue
        stores = sum(1 for u in uses if MEMBER_STORE.match(rest[u.end():u.end() + 80]))
        if stores == len(uses):
            out.append(("DEAD-COPY", "%s %s: %d member stores, no read" % (ty, name, stores)))
            continue
        u = uses[-1]
        mm = MEMBER_STORE.match(rest[u.end():u.end() + 80])
        if mm and "{" not in rest[max(0, u.start() - 200):u.start()].split(";")[-1]:
            out.append(("TAIL-STORE", "%s %s: last use is a store %s%s" % (ty, name, name, mm.group(1))))
    for m in re.finditer(r"\[\s*\(bool\)", body):
        out.append(("BOOLIDX", body[m.start():m.start() + 30].replace("\n", " ")))
    return out


def scan_text(text):
    """[(va, kind, detail)] for every annotated function of a source file's text."""
    lines = text.split("\n")
    starts = [(i, int(ANN.match(l).group(1), 16)) for i, l in enumerate(lines) if ANN.match(l)]
    out = []
    for k, (i, va) in enumerate(starts):
        end = starts[k + 1][0] if k + 1 < len(starts) else len(lines)
        out += [(va, kind, det) for kind, det in scan_body(strip_comments("\n".join(lines[i:end])))]
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("tus", nargs="*", help="TU path substrings (rel to src/, forward slashes)")
    ap.add_argument("--va", nargs="*", default=[], help="only these function VAs")
    ap.add_argument("--vas-from", help="JSON file whose keys (object) or items (list) are VAs")
    ap.add_argument("--kinds", default="DEAD-COPY,TAIL-STORE,BOOLIDX",
                    help="comma-separated kinds to keep, or `all` (default DEAD-COPY,TAIL-STORE,BOOLIDX: UNUSED is "
                         "~400 rows of mostly harmless ctor/RAII locals)")
    a = ap.parse_args()
    want = {int(v, 16) for v in a.va}
    if a.vas_from:
        j = json.load(open(a.vas_from, encoding="utf-8"))
        want |= {int(k, 16) for k in (j if isinstance(j, list) else j.keys())}
    kinds = None if a.kinds == "all" else set(a.kinds.split(","))
    n = 0
    src = os.path.join(ROOT, "src")
    for p in sorted(glob.glob(os.path.join(src, "**", "*.cpp"), recursive=True)):
        tu = os.path.relpath(p, src)[:-4].replace("\\", "/")
        if a.tus and not any(s in tu for s in a.tus):
            continue
        for va, kind, det in scan_text(open(p, encoding="utf-8", errors="replace").read()):
            if (want and va not in want) or (kinds and kind not in kinds):
                continue
            print("0x%X\t%s\t%s\t%s" % (va, tu, kind, det))
            n += 1
    print(n, "findings", file=sys.stderr)


if __name__ == "__main__":
    main()

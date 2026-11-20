"""Alias callees in a finished ltcgfull link (g1/g3: the whole-program link calls a trap with the wrong convention).

usage: python tools/unresalias.py [LINK.LOG] [--members] [--tsv FILE]      (default LINK.LOG: $B3_LTCGFULL_OUT/link.log,
       else build/ltcgfull/link.log; run it before the output dir is deleted)

Reads the `LNK2001: unresolved external symbol` rows of ltcgfull's link.log. For every unresolved FREE function (class
members are vtable noise: --members adds them) whose declaration line carries a `// 0x<va>` comment naming a VA that a
`// FUNCTION: 0x<va>` annotation in src/ defines, prints
    ALIAS   0x<va> <unresolved name> | declared file:line | defined as <name> (file)       the names differ: rename
    MANGLE  ...                                                                              same name, other
                                                                                             signature/class: align types
One name per game function (RULES.md (g1)): rename the declaration/calls (tools/wordrename.py OLD NEW for the whole-word
rename, then the harness stand-ins) so the call resolves to the real body. Sorted by VA; --tsv also writes the rows.
"""
import collections
import glob
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
CALLCONV = re.compile(r"__(?:cdecl|stdcall|fastcall|thiscall) ")


def read_lines(path):
    return open(path, encoding="utf-8", errors="replace").read().split("\n")


def defined_functions():
    """va -> (file, name of the next definition line)."""
    out = {}
    for f in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        if "_variant_" in f:
            continue
        lines = read_lines(f)
        rel = os.path.relpath(f, ROOT).replace("\\", "/")
        for i, l in enumerate(lines):
            m = re.match(r"\s*// FUNCTION: 0x([0-9a-fA-F]+)", l)
            if not m:
                continue
            decl = ""
            for j in range(i + 1, min(i + 40, len(lines))):
                s = lines[j].strip()
                if s and not s.startswith("//") and not s.startswith("#"):
                    decl = s
                    break
            nm = re.search(r"([A-Za-z_0-9:~]+)\s*\(", decl)
            out[int(m.group(1), 16)] = (rel, nm.group(1) if nm else "?", decl)
    return out


def unresolved(log, members):
    seen = {}
    for l in open(log, encoding="utf-8", errors="replace"):
        m = re.match(r'(\S+) : error LNK2001: unresolved external symbol "(.*)" \((\?[^)]*)\)', l)
        if not m:
            continue
        obj, und, dec = m.groups()
        if "(" not in und:
            continue                                    # data
        und_clean = CALLCONV.sub("", und).replace("public: ", "").replace("private: ", "").replace("protected: ", "")
        nm = re.search(r"([A-Za-z_0-9:~]+)\(", und_clean)
        if not nm:
            continue
        full = nm.group(1)
        if "::" in full and not members:
            continue
        seen.setdefault((full.split("::")[-1], und), set()).add(obj)
    return seen


def main(argv):
    args = [a for a in argv if not a.startswith("--")]
    members = "--members" in argv
    tsv = argv[argv.index("--tsv") + 1] if "--tsv" in argv else None
    if tsv and tsv in args:
        args.remove(tsv)
    if args:
        log = args[0]
    else:
        out = os.environ.get("B3_LTCGFULL_OUT", "build/ltcgfull")
        log = os.path.join(ROOT, out, "link.log") if not os.path.isabs(out) else os.path.join(out, "link.log")
    if not os.path.exists(log):
        print("no link.log: %s" % log)
        return 2
    fns = defined_functions()
    files = [f for pat in ("src/**/*.cpp", "src/**/*.h", "include/**/*.h") for f in glob.glob(os.path.join(ROOT, pat), recursive=True)
             if "_variant_" not in f]
    texts = {f: read_lines(f) for f in files}
    unres = unresolved(log, members)
    rows = []
    for (name, und), objs in sorted(unres.items()):
        pat = re.compile(r"\b" + re.escape(name) + r"\s*\(")
        hit = {}
        for f, lines in texts.items():
            for i, l in enumerate(lines):
                if ";" in l and "//" in l and pat.search(l.split("//", 1)[0]):
                    m = re.search(r"0x([0-9A-Fa-f]{5,8})\b", l.split("//", 1)[1])
                    if m and int(m.group(1), 16) in fns:
                        hit.setdefault(int(m.group(1), 16), "%s:%d" % (os.path.relpath(f, ROOT).replace("\\", "/"), i + 1))
        for va, where in sorted(hit.items()):
            dfile, dname, _ = fns[va]
            kind = "MANGLE" if dname.split("::")[-1] == name else "ALIAS"
            rows.append("%s\t0x%X\t%s\t%s\t%s\t%s (%s)\t%s" % (kind, va, name, und[:90], where, dname, dfile,
                                                                ",".join(sorted(objs))[:60]))
    rows.sort(key=lambda r: (r.split("\t")[0], int(r.split("\t")[1], 16)))
    for r in rows:
        print(r)
    print("%d row(s) (ALIAS: another name for a defined game function; MANGLE: same name, other signature) of %d unresolved %s"
          % (len(rows), len(unres), "functions" if members else "free functions"))
    if tsv:
        with open(tsv, "w", encoding="utf-8") as fh:
            fh.write("\n".join(rows) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

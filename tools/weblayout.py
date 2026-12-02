"""deburn3 web build: find the classes whose layout differs between MSVC (the game's and the native port's ABI) and
the WebAssembly C++ ABI (Itanium rules), from clang's record-layout dumps of every src/ TU and port/ source
(docs/research/pc-port-web.md "Class layout").

usage: python tools/weblayout.py [--jobs 12] [filter ..]   -> build/reports/weblayout.tsv

The difference that matters for this game: Itanium reuses the tail padding of a base class that is not POD (a
user-declared constructor, a vtable, ..) for the derived class's first members; MSVC never does (its members start
at sizeof(base)). A static size check in the source catches some (SBoardIconCtx +0x40); this finds all of them.
Each row: record, base, its sizeof, the first member placed inside the base's tail padding, clang's offset, the
MSVC offset. The fix is a web-build substitution (tools/webbuild.py WEB_SUBST) giving that member
`alignas(<base alignment>)`, which moves it to sizeof(base) as on MSVC.
"""
import concurrent.futures
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import portbuild  # noqa: E402
import portnoasm  # noqa: E402
import webbuild  # noqa: E402

ROOT = webbuild.ROOT
LINE_RE = re.compile(r"^\s*(\d+)?(?::\d+-\d+)? \| (\s*)(.*)$")
SIZE_RE = re.compile(r"\[sizeof=(\d+), (?:dsize=(\d+), )?align=(\d+)")


def strip_kind(s):
    s = re.sub(r"\s*\((?:primary )?(?:virtual )?base\)$", "", s)
    return re.sub(r"^(?:struct|class|union)\s+", "", s).strip()


def parse(text):
    """{record: (sizeof, align, [(depth-1 entry, offset, is_base)])}"""
    out = {}
    blocks = text.split("*** Dumping AST Record Layout")
    for b in blocks[1:]:
        lines = b.strip("\n").split("\n")
        name = None
        entries = []
        size = align = None
        for ln in lines:
            m = LINE_RE.match(ln)
            if not m:
                continue
            off, ind, rest = m.groups()
            if rest.startswith("[sizeof"):
                sm = SIZE_RE.search(rest)
                if sm:
                    size, align = int(sm.group(1)), int(sm.group(3))
                continue
            if off is None:
                continue
            depth = len(ind) // 2
            if name is None:
                name = strip_kind(rest)
                continue
            if depth == 1:
                is_base = rest.endswith("base)")
                entries.append((strip_kind(rest) if is_base else rest, int(off), is_base))
        if name and size is not None:
            out[name] = (size, align, entries)
    return out


def dump(item):
    path, name, extra, port_side = item
    cmd = [webbuild.clang(), *webbuild.base_cflags(), *webbuild.COMMON, *(webbuild.PORT_FLAGS if port_side
                                                                         else webbuild.SRC_FLAGS),
           *webbuild.include_flags(port_side), *extra, "-fsyntax-only", "-Xclang", "-fdump-record-layouts", path]
    r = subprocess.run(cmd, env=webbuild.emenv(), capture_output=True, text=True, timeout=600,
                       encoding="utf-8", errors="replace")
    return name, parse(r.stdout)


def main():
    args = sys.argv[1:]
    jobs = 12
    if "--jobs" in args:
        k = args.index("--jobs")
        jobs = int(args[k + 1])
        del args[k:k + 2]
    portbuild.set_noasm()
    portbuild.XSRC = webbuild.XSRC
    webbuild.install_transforms()
    items = []
    for rel in portbuild.tus(args):
        p, n, e = webbuild.src_unit(rel)
        items.append((p, n, e, False))
    items += [(p, n, e, True) for p, n, e in webbuild.port_units() if not args or any(a in p for a in args)]
    records = {}
    where = {}
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for name, recs in ex.map(dump, items):
            for r, v in recs.items():
                records.setdefault(r, v)
                where.setdefault(r, name)
    rows = []
    for r, (size, align, entries) in sorted(records.items()):
        # MSVC rounds a record's own vfptr up to the record's alignment (CB3AICar: CVec4 members, the first field
        # at +0x10); Itanium puts the first field right after the 4-byte vptr
        if entries and entries[0][0].endswith("vtable pointer)") and entries[0][1] == 0 and align > 4:
            first = next((e for e in entries[1:] if not e[0].startswith("(")), None)
            if first and first[1] < align:
                rows.append((r, "(vfptr)", 4, align, first[0] + (" [base]" if first[2] else ""), first[1], align,
                             where[r]))
        last_base = None
        for ent, off, is_base in entries:
            if is_base:
                bs = records.get(ent)
                if bs:
                    last_base = (ent, off, bs[0], bs[1])
                continue
            if ent.startswith("(") or last_base is None:
                continue
            bname, boff, bsize, balign = last_base
            if off < boff + bsize:
                rows.append((r, bname, bsize, balign, ent, off, boff + bsize, where[r]))
            last_base = None
    out = os.path.join(ROOT, "build", "reports", "weblayout.tsv")
    with open(out, "w", encoding="utf-8") as f:
        f.write("record\tbase\tbase_sizeof\tbase_align\tfirst_member\tclang_offset\tmsvc_offset\tseen_in\n")
        for row in rows:
            f.write("\t".join(str(x) for x in row) + "\n")
    print(f"weblayout: {len(records)} records, {len(rows)} with a member in a base's tail padding -> {out}")
    for row in rows:
        print("  " + "  ".join(str(x) for x in row))
    return 0


if __name__ == "__main__":
    sys.exit(main())

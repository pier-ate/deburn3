"""PC port: data definitions for every global the port link leaves unresolved (docs/research/pc-port.md "Port data").

usage: python tools/portdata.py [--log build/port/link.log] [--out build/port/data]

1. Definitions: tools/datadefs.py's standin() (the ltcgfull data stand-ins) run on the port link's log, without
   ltcgfull's escape exports: one TU per declaring header, plus one per src .cpp for externs declared only there
   (built from that .cpp's own declarations so local types mangle the same).
2. Fill entries: each definition with a known Xbox address in .rdata / .data gets a `PortDataEntry` in the `.b3pd$m`
   section (port/include/port/xbedata.h); port/platform/xbedata.cpp copies its initial bytes from the user's
   default.xbe at start-up. .bss globals need none (zero).
3. Relocations: every pointer in initialised data (config/port_pointers.csv) -> portdata_relocs.cpp, so the start-up
   fill can redirect the pointers stored in data.

Everything goes to build/port/data/ and is never committed (no game data in git: only addresses are generated,
the values come from the user's XBE at run time).
"""
import argparse
import collections
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import datadefs  # noqa: E402
import portpointers  # noqa: E402

ROOT = datadefs.ROOT
INIT = (datadefs.RDATA[0], datadefs.DATA_INIT[1])   # initialised data: .rdata .. end of .data
IDENT = (0x2CC000, 0x76C000)   # the Xbox data range the exe image reserves (port/platform/xbedata.cpp)


def port_declarations():
    """{identifier: [dict(addr=..)]} from single-line `extern` data declarations under port/ with an address comment
    (`extern "C" RwUInt32 g_rwXbRenderStateNumDirty;  // 0x0075DB60`): port code declares the Xbox-addressed globals
    it shares with the game this way instead of defining them, and they become absolute symbols too."""
    out = collections.defaultdict(list)
    for f in glob.glob(os.path.join(ROOT, "port", "**", "*.*"), recursive=True):
        if not f.endswith((".h", ".cpp")):
            continue
        for line in open(f, encoding="utf-8", errors="replace"):
            m = re.match(r'\s*extern\s+(?:"C"\s+)?([^;{}()]*\S)\s*;\s*//.*?\b0x0*([0-9A-Fa-f]{6})\b', line)
            if not m:
                continue
            spec, ds = datadefs._declarators(m.group(1))
            if spec and len(ds) == 1:
                out[ds[0][0].split("::")[-1]].append(dict(addr=int(m.group(2), 16)))
    # src/ definitions of addressed globals that tools/portbuild.py's transform turned into `extern` declarations
    # (build/port/xsrc/<tu>.addressed: `extern <ident> <addr> <line>` rows); those of a file that src/ no longer has are stale
    xsrc = os.path.join(ROOT, "build", "port", "xsrc")
    for f in glob.glob(os.path.join(xsrc, "**", "*.addressed"), recursive=True):
        rel = os.path.relpath(f, xsrc)[:-len(".addressed")].replace(".orig.c", ".c")
        if not os.path.exists(os.path.join(ROOT, "src", rel)):
            continue
        for line in open(f, encoding="utf-8"):
            p = line.rstrip("\n").split("\t")
            if p[0] == "extern":
                out[p[1]].append(dict(addr=int(p[2], 16)))
    return out


def absolute_symbols(log):
    """{symbol: address} for every unresolved data symbol whose Xbox address is known and in the identity range:
    these become absolute symbols (no port storage), so aliases of one object share it. C++ globals (@@3) and C
    names (`_g_x`); an identifier whose declarations disagree on the address keeps generated storage."""
    decls = datadefs.declarations()
    for ident, ds in port_declarations().items():
        decls.setdefault(ident, []).extend(ds)
    syms = datadefs.symbols_csv()
    out = {}

    def addr_of(ident):
        ds = decls.get(ident, [])
        addrs = {d["addr"] for d in ds if d["addr"]}
        if len(addrs) > 1:
            return None
        a, _ = datadefs.address_of(ident, ds, syms)
        if not a:
            # names that carry their address as a hex suffix after letters (g_ps3E8288, g_vs3E8828,
            # g_vsDecl387558, g_k3B168C): datadefs.address_of only reads `g_<x>_<hex>` forms; port only, and only
            # inside the identity range (a suffix there starts with a digit 2..7)
            m = re.match(r"^g_[A-Za-z]*[A-Za-z]([2-7][0-9A-Fa-f]{5})$", ident)
            if m:
                a = int(m.group(1), 16)
        return a if a and IDENT[0] <= a < IDENT[1] else None

    # A name that src/ aliases with /alternatename (g_vecOrigin = g_vecOriginData) is left out by unresolved_data. Here it
    # becomes an absolute symbol of its own when its address is known: the object it stands for is an absolute symbol too,
    # and the linker takes no alias of a symbol that nothing else refers to.
    aliased, datadefs._alternatename_sources = datadefs._alternatename_sources, set
    unresolved = datadefs.unresolved_data(log)
    datadefs._alternatename_sources = aliased
    for mg, (qual, ident, dem, member) in unresolved.items():
        if member or len(mg) > 240:          # MASM's name limit
            continue
        a = addr_of(ident)
        if a:
            out[mg] = a
    # C names (no @N: not stdcall functions); addr_of only knows data declarations and symbols.csv data rows
    for m in re.finditer(r"unresolved external symbol (_[A-Za-z_]\w*)(?![\w@])", open(log, errors="replace").read()):
        a = addr_of(m.group(1)[1:])
        if a:
            out[m.group(1)] = a
    return out


def strip_absolute(path, idents):
    """Drop the generated definitions of identifiers that became absolute symbols."""
    keep = []
    for line in open(path, encoding="utf-8", errors="replace").read().splitlines():
        # any definition of an absolute identifier goes, with or without an address comment (an identifier that
        # only the hex-suffix fallback places has none)
        m = re.match(r"^(?P<code>(?:[^/]|/(?!/))*;)\s*(?://.*)?$", line)
        if m and not line.lstrip().startswith(("typedef ", "#")) and ("{" not in m.group("code") or re.search(r"//\s*0x[0-9a-fA-F]{8}\s*$", line)):
            # the definition is the last statement (`extern T x[]; T x[(..)];`, `extern const T x = v;`)
            stmt = [s for s in datadefs._split_top(m.group("code"), ";") if s.strip()][-1]
            has_addr = re.search(r"//\s*0x[0-9a-fA-F]{8}\s*$", line)
            if re.match(r"\s*extern\b", stmt) and "=" not in stmt and not has_addr:
                keep.append(line)                 # a plain declaration
                continue
            stmt = re.sub(r"^\s*extern\s+", "", stmt)
            stmt = datadefs._split_top(stmt, "=")[0]
            spec, decls = datadefs._declarators(stmt.strip())
            if spec and decls and decls[0][0].split("::")[-1] in idents:
                continue
        keep.append(line)
    open(path, "w", encoding="utf-8").write("\n".join(keep) + "\n")


def defines_nothing(path):
    """True when nothing but leftovers of removed definitions follows the declarations of a generated file: such a file is
    dropped, as its declarations alone need not compile (code of the source file that uses a header not copied)."""
    text = open(path, encoding="utf-8", errors="replace").read()
    if not text.startswith("// Generated by tools/datadefs.py") or "\n\n" not in text:
        return False
    tail = text.rsplit("\n\n", 1)[1]
    return all(not s.strip() or s.startswith(("#pragma bss_seg", "char standin_end_")) for s in tail.splitlines())


def declarations_only(lines):
    """datadefs' copied declarations of a source file, with `extern const CVec2 k(0.5f, 0.0f);` (a definition: the file's own
    object has it, LNK2005) turned into a declaration."""
    out = []
    for line in lines:
        m = re.match(r"^(extern\s+[^()=]*?\b\w+)\s*\((.*)\);$", line, re.S)
        if m and "(" not in m.group(1) and re.search(r"(?:^|,)\s*-?(?:\d|k[A-Z]|kr[A-Z])", m.group(2)):
            line = m.group(1) + ";"
        out.append(line)
    return out


DEF_RE = re.compile(r"^(?!extern\b)(?P<stmt>[^/;]+?);\s*//\s*0x(?P<addr>[0-9a-fA-F]{8})")
VALUED_RE = re.compile(r"^extern\b.*=")


def entries_for(path):
    """(identifier, address) of each fillable definition in one generated stand-in file."""
    out = []
    for line in open(path, encoding="utf-8", errors="replace").read().splitlines():
        if VALUED_RE.match(line):
            continue                      # a const with its value written out (datadefs esc595)
        # `extern T x[]; T x[(..)];  // 0x..` (an unsized array given a bound): the definition is the second part
        line = re.sub(r"^extern [^;]*;\s*", "", line)
        m = DEF_RE.match(line)
        if not m:
            continue
        addr = int(m.group("addr"), 16)
        if not INIT[0] <= addr < INIT[1]:
            continue                      # .bss: zero already
        spec, decls = datadefs._declarators(m.group("stmt"))
        if spec and decls:
            out.append((decls[0][0], addr))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--log", default=os.path.join(ROOT, "build", "port", "link.log"))
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "port", "data"))
    a = ap.parse_args()

    os.environ["DATADEFS_NOESCAPE"] = "1"       # no /EXPORT pragmas: that is an LTCG escape device, not port code
    context = datadefs._cpp_context
    datadefs._cpp_context = lambda cpp: declarations_only(context(cpp))
    n, _ = datadefs.standin(a.out, log=a.log)
    files = sorted(glob.glob(os.path.join(a.out, "standin_*.cpp")) + glob.glob(os.path.join(a.out, "native_*.cpp")))
    absolute = absolute_symbols(a.log)
    abs_idents = set()
    for mg in absolute:
        mm = re.match(r"\?([A-Za-z_]\w*)", mg)
        abs_idents.add(mm.group(1) if mm else mg[1:])
    for f in files:
        strip_absolute(f, abs_idents)
        if defines_nothing(f):
            os.remove(f)
    files = [f for f in files if os.path.exists(f)]
    lines = ["; tools/portdata.py: game globals as absolute symbols at their Xbox addresses (the exe image reserves",
             "; the range: port/platform/xbedata.cpp). Generated; build/ only.", ".386", ".model flat"]
    for mg, addr in sorted(absolute.items(), key=lambda kv: kv[1]):
        lines += [f"PUBLIC {mg}", f"{mg} EQU 0{addr:08X}h"]
    lines.append("END")
    with open(os.path.join(a.out, "portdata_abs.asm"), "w") as fh:
        fh.write("\n".join(lines) + "\n")
    total = 0
    for f in files:
        ents = entries_for(f)
        if not ents:
            continue
        lines = ["", "// tools/portdata.py: start-up fill entries (port/platform/xbedata.cpp)",
                 "#include <port/xbedata.h>", '#pragma section(".b3pd$m", read)']
        # external linkage: the compiler drops an unreferenced `static const` before it reaches its section
        tag = re.sub(r"\W", "_", os.path.basename(f)[:-4])
        for k, (ident, addr) in enumerate(ents):
            lines.append(f'extern const PortDataEntry pd_{tag}_{k};')
            lines.append(f'__declspec(allocate(".b3pd$m")) const PortDataEntry pd_{tag}_{k} = '
                         f"{{(void *)&{ident}, {addr:#010x}u, sizeof({ident})}};")
        with open(f, "a", encoding="utf-8") as fh:
            fh.write("\n".join(lines) + "\n")
        total += len(ents)

    sites = [s for s, _certain in portpointers.sites()]
    body = ",\n".join(", ".join(f"{s:#x}" for s in sites[i:i + 8]) for i in range(0, len(sites), 8))
    target = dict(portpointers.code_pointers())
    code = ",\n".join(", ".join(f"{target.get(s, 0):#x}" for s in sites[i:i + 8]) for i in range(0, len(sites), 8))
    with open(os.path.join(a.out, "portdata_relocs.cpp"), "w") as fh:
        fh.write("// tools/portdata.py: pointer slots in the XBE's initialised data (config/port_pointers.csv)\n"
                 f"extern const unsigned g_portDataStart = {INIT[0]:#x};\n"
                 f"extern const unsigned g_portRelocSiteCount = {len(sites)};\n"
                 f"extern const unsigned g_portRelocSites[] = {{\n{body}\n}};\n"
                 "// the function that each slot points to, or 0 (port/platform/palxbe.cpp: another release's functions lie elsewhere)\n"
                 f"extern const unsigned g_portRelocCode[] = {{\n{code}\n}};\n")
    print(f"portdata: {len(absolute)} absolute symbols at Xbox addresses; {n} stand-in definitions in {len(files)} "
          f"files ({total} filled from the XBE after stripping the absolute ones); {len(sites)} pointer slots "
          f"-> {os.path.relpath(a.out, ROOT)}")


if __name__ == "__main__":
    sys.exit(main())

"""PC port: data definitions for every global the port link leaves unresolved (docs/research/pc-port.md "Port data").

usage: python tools/portdata.py [--log build/port/link.log] [--out build/port/data]

1. Definitions: tools/datadefs.py's standin() (the ltcgfull data stand-ins) run on the port link's log, without
   ltcgfull's escape exports: one TU per declaring header, plus one per src .cpp for externs declared only there
   (built from that .cpp's own declarations so local types mangle the same).
2. Fill entries: each definition with a known Xbox address in .rdata / .data gets a `PortDataEntry` in the `.b3pd$m`
   section (port/include/port/xbedata.h); port/platform/xbedata.cpp copies its initial bytes from the user's
   default.xbe at start-up. .bss globals need none (zero).
3. Relocations: every DIR32 site in initialised data (build/map/relocs.csv) -> portdata_relocs.cpp, so the start-up
   fill can redirect the pointers stored in data.

Everything goes to build/port/data/ and is never committed (no game data in git: only addresses are generated,
the values come from the user's XBE at run time).
"""
import argparse
import csv
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import datadefs  # noqa: E402

ROOT = datadefs.ROOT
INIT = (datadefs.RDATA[0], datadefs.DATA_INIT[1])   # initialised data: .rdata .. end of .data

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
    n, _ = datadefs.standin(a.out, log=a.log)
    files = sorted(glob.glob(os.path.join(a.out, "standin_*.cpp")) + glob.glob(os.path.join(a.out, "native_*.cpp")))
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

    sites = []
    with open(os.path.join(ROOT, "build", "map", "relocs.csv"), newline="") as fh:
        for r in csv.DictReader(fh):
            if r["type"] == "DIR32" and r["kind"] == "data":
                s = int(r["site_va"], 16)
                if INIT[0] <= s < INIT[1]:
                    sites.append(s)
    sites.sort()
    body = ",\n".join(", ".join(f"{s:#x}" for s in sites[i:i + 8]) for i in range(0, len(sites), 8))
    with open(os.path.join(a.out, "portdata_relocs.cpp"), "w") as fh:
        fh.write("// tools/portdata.py: DIR32 pointer slots in the XBE's initialised data (build/map/relocs.csv)\n"
                 f"extern const unsigned g_portDataStart = {INIT[0]:#x};\n"
                 f"extern const unsigned g_portRelocSiteCount = {len(sites)};\n"
                 f"extern const unsigned g_portRelocSites[] = {{\n{body}\n}};\n")
    print(f"portdata: {n} definitions in {len(files)} files, {total} filled from the XBE, "
          f"{len(sites)} pointer slots -> {os.path.relpath(a.out, ROOT)}")


if __name__ == "__main__":
    sys.exit(main())

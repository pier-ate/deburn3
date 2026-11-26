"""What the PC port (deburn3) still does not implement in its own code (docs/research/pc-port-gaps.md).

usage: python tools/portgaps.py [--list]

Reads the last port build's generated files (build/port/data/portcode.asm, portcode_alt.cpp, porttraps.cpp; run
`python tools/portbuild.py --data` first) plus src/ and port/:
  1. link traps: functions the code references that nothing defines (porttraps.cpp), grouped
  2. code-pointer traps: XBE code addresses the game's data points at with no port function (portcode kinds 3/4/5)
  3. XBE leaves: small x86 functions the data points at; kind 6 = no C version yet (port/xbeleaves has the rest)
  4. inline assembly in src/ and include/ (`__asm`), per file
  5. port/gamegaps stand-in definitions
--list prints every entry instead of a summary."""
import collections
import csv
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA = os.path.join(ROOT, "build", "port", "data")
LIST = "--list" in sys.argv


def read(path):
    with open(path, encoding="utf-8", errors="replace") as f:
        return f.read()


def symbols():
    out = {}
    with open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8") as f:
        for row in csv.reader(f):
            if row and row[0].startswith("0x"):
                try:
                    out[int(row[0], 16)] = row[1]
                except ValueError:
                    pass
    return out


def region(va):
    # .text: game code, then the C runtime and RenderWare tail (the XDK libraries live in later sections)
    if va < 0x1D2000:
        return "game"
    if va < 0x2CC200:
        return "crt+renderware"
    return "xdk"


LINK_GROUPS = [("buddy", r"Buddy"), ("rank", r"Rank"), ("voip", r"Voip"), ("http", r"ProtoHttp"),
               ("lobby/net/online", r"Lobby|Net|Online|XOnline|Xnet"), ("screen slot", r"::Slot\d"),
               ("crt", r"\bCrt_")]


def main():
    syms = symbols()
    asm = read(os.path.join(DATA, "portcode.asm"))
    alt = read(os.path.join(DATA, "portcode_alt.cpp"))
    link = re.findall(r'Trap\("([^"]+)"', read(os.path.join(DATA, "porttraps.cpp")))

    print(f"1. link traps: {len(link)}")
    groups = collections.defaultdict(list)
    for t in link:
        g = next((name for name, rx in LINK_GROUPS if re.search(rx, t)), "other")
        groups[g].append(t)
    for g, items in sorted(groups.items(), key=lambda kv: -len(kv[1])):
        print(f"   {g:18s} {len(items)}")
        if LIST or g == "other":
            for t in items:
                print(f"      {t[:140]}")

    entries = re.findall(r"DD 0*([0-9A-Fa-f]+)h, (\S+), ([345])\b", asm)
    kinds = collections.Counter(k for _, _, k in entries)
    vas = sorted({int(v, 16) for v, _, _ in entries})
    print(f"\n2. code-pointer traps: {len(vas)} distinct targets ({len(entries)} table rows): "
          f"game {kinds['3']}, RenderWare {kinds['4']}, other {kinds['5']}")
    for va in vas if LIST else [v for v in vas if region(v) == "game"]:
        print(f"      0x{va:06X} {region(va):15s} {syms.get(va, '')}")

    # kind 6 = an XBE leaf without a C version (port/xbeleaves): start-up refuses to run
    k6 = {int(v, 16) for v, _ in re.findall(r"DD 0*([0-9A-Fa-f]+)h, (\S+), 6\b", asm)}
    leaves = [(int(v, 16), int(s)) for v, s in
              re.findall(r"\{0x([0-9a-f]+)u, (\d+)u, \d+u, \{", alt[alt.find("g_portCodeLeaves"):])]
    nc = [(va, s) for va, s in leaves if va not in k6]
    print(f"\n3. XBE leaves run as x86: {len(k6)} (no C version); {len(nc)} leaves ({sum(s for _, s in nc)} bytes) "
          f"have C versions in port/xbeleaves")
    for va, size in sorted(((va, s) for va, s in leaves if va in k6 or LIST), key=lambda c: -c[1]):
        print(f"      0x{va:06X} {size:4d} B {'NO C VERSION ' if va in k6 else ''}{syms.get(va, '')}")

    grep = subprocess.run(["git", "grep", "-c", "__asm", "--", "src", "include"], cwd=ROOT, capture_output=True,
                          text=True).stdout.split()
    counts = sorted(((f.rsplit(":", 1)[0], int(f.rsplit(":", 1)[1])) for f in grep), key=lambda c: -c[1])
    print(f"\n4. inline assembly: {len(counts)} files, {sum(c for _, c in counts)} `__asm` lines")
    for f, c in counts[: None if LIST else 12]:
        print(f"      {c:4d} {f}")
    # the no-asm configuration (agent 40): what tools/portnoasm.py's transform leaves (0 = portbuild --noasm is asm-free)
    import portnoasm
    nfiles, norig, live, _odd = portnoasm.scan()
    print(f"   (comment mentions included; {norig} live lines in {nfiles} files; after the no-asm transform "
          f"(portbuild.py --noasm): {len(live)})")

    gg = os.path.join(ROOT, "port", "gamegaps")
    print("\n5. port/gamegaps stand-ins:")
    for name in sorted(os.listdir(gg)):
        n = len(re.findall(r"^[A-Za-z][^;\n]*\)\s*(?:const\s*)?\{", read(os.path.join(gg, name)), re.M))
        print(f"      {n:4d} {name}")


if __name__ == "__main__":
    main()

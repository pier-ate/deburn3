"""PC port: the XBE's code pointers in data -> the port's functions (docs/research/pc-port.md "Port data").

usage: python tools/portcode.py [--obj build/port/obj] [--out build/port/data] [-v]

The XBE's initialised data holds pointers to code (vtables, callback and state tables; build/map/relocs.csv DIR32
sites). The port's start-up (port/platform/xbedata.cpp) rewrites each slot with the port's function for that XBE
address:
- src/ `// FUNCTION: 0x<va>` annotations, bound to the definition that follows (tools/callsiteaudit.py annotated());
- port/ `// RW 0x<va> Name` and `// PORT 0x<va> Name` comments (port/rw RenderWare, port/online stubs, ..), bound to
  the definition of Name;
the name is resolved to its decorated symbol through the objects' symbol tables (dumpbin /symbols), preferring the
TU's own object. A target with no port function gets a trap thunk that names the address and stops.

Output (build/port/data/, never committed; addresses only, no game data):
- portcode.asm: `g_portCodeTable` {xbox va, port address, kind} sorted by va, `g_portCodeCount`, the trap thunks;
- portcode_alt.cpp: `/alternatename` from every referenced symbol to its address's trap thunk (a bound name the
  compiler did not emit, e.g. an unused inline, links to the trap), and the trap names (config/symbols.csv).
Kinds: 1 src function, 2 port function, 3 trap (game), 4 trap (RenderWare), 5 trap (other code).
Statics cannot be referenced from another object: they are reported (kind static) and trapped.
"""
import argparse
import collections
import concurrent.futures
import csv
import glob
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import callsiteaudit  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IDENT = (0x2CC000, 0x76C000)
CODE = (0x11000, 0x2CC000)
XCU_TABLE = (0x3B2390, 0x3BFDB0)      # .CRT$XCU: replayed by tools/portxcu.py, not redirected
XCU_CODE = 0x257580                   # the initialiser bodies at the end of .text
RW = (0x1D7030, 0x20F9AE)

SYM_RE = re.compile(r"^[0-9A-F]+ [0-9A-F]+ (SECT[0-9A-F]+|UNDEF)\s+\w+ \(\)\s+(External|Static)\s+\| (\S+)(?: \((.*)\))?$")
PORT_ANN = re.compile(r"//\s*(?:RW|PORT) 0x([0-9A-Fa-f]{5,8}) ([A-Za-z_~][\w:~]*)\s*$", re.M)


def xbe_reader():
    """read(va, n) over the user's default.xbe (repo_paths.orig), or None."""
    import struct
    try:
        import repo_paths
        d = open(repo_paths.orig("default.xbe"), "rb").read()
    except Exception:
        return None
    base = struct.unpack_from("<I", d, 0x104)[0]
    nsec, secha = struct.unpack_from("<II", d, 0x11C)
    secs = [struct.unpack_from("<IIIII", d, secha - base + i * 56)[1:] for i in range(nsec)]

    def read(va, n):
        for sva, vsz, raw, rsz in secs:
            if sva <= va < sva + rsz:
                o = raw + va - sva
                return d[o:o + min(n, sva + rsz - va)]
        return b""
    return read


def copyable_leaf(read, va, limit=96):
    """Length of the XBE function at va if the port can run a copy of its bytes as they are, else 0: a leaf that
    ends in ret within `limit` bytes, with no call, no indirect or outward jump, and no operand naming a code
    address (data addresses are fine: the port keeps the Xbox data at its own addresses). Mostly ICF-folded tiny
    bodies (`mov eax,1; ret` serves game and RenderWare tables alike), which no src / port function names."""
    import capstone
    code = read(va, limit)
    if not code:
        return 0
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    end = 0
    branches = []
    for ins in md.disasm(code, va):
        m = ins.mnemonic
        if m.startswith("call") or m in ("int3", "hlt", "int", "into", "ljmp", "lcall", "iret", "iretd"):
            return 0
        for op in ins.operands:
            if op.type == capstone.x86.X86_OP_IMM:
                v = op.imm & 0xFFFFFFFF
                if CODE[0] <= v < CODE[1] and not (m.startswith("j") or m == "loop"):
                    return 0
            elif op.type == capstone.x86.X86_OP_MEM:
                if op.mem.base == 0 and op.mem.index == 0 and CODE[0] <= (op.mem.disp & 0xFFFFFFFF) < CODE[1]:
                    return 0
        if m.startswith("j") or m.startswith("loop"):
            op = ins.operands[0]
            if op.type != capstone.x86.X86_OP_IMM:
                return 0
            branches.append(op.imm)
        if m in ("ret", "retn"):
            end = ins.address + ins.size
            if all(va <= b < end for b in branches) and not any(b > ins.address for b in branches):
                return end - va
            # a branch past this ret: keep decoding (a later ret closes the function)
        if ins.address + ins.size - va >= limit:
            break
    if end and all(va <= b < end for b in branches):
        return end - va
    return 0


def dumpbin():
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import portbuild
    env, cl, _ = portbuild.find_vs()
    return env, os.path.join(os.path.dirname(cl), "dumpbin.exe")


def qual_name(sym, dem):
    """Qualified function name of a symbol: `CNetSession::Func_FC420` from dumpbin's demangled text."""
    if not dem:
        s = sym
        if s.startswith("@"):
            s = s[1:]
        elif s.startswith("_"):
            s = s[1:]
        return re.sub(r"@\d+$", "", s)
    depth = 0
    for i, ch in enumerate(dem):
        if ch == "<":
            depth += 1
        elif ch == ">":
            depth -= 1
        elif ch == "(" and depth == 0:
            head = dem[:i].rstrip()
            # the name is the last token not inside <>: walk back to a space at depth 0
            d = 0
            for j in range(len(head) - 1, -1, -1):
                c = head[j]
                if c == ">":
                    d += 1
                elif c == "<":
                    d -= 1
                elif c in " *&" and d == 0:
                    return head[j + 1:]
            return head
    return None


def obj_symbols(objs):
    """{obj basename: [(symbol, qualified name, storage)]} of the functions each object defines."""
    env, db = dumpbin()

    def one(o):
        r = subprocess.run([db, "/nologo", "/symbols", o], env=env, capture_output=True, text=True, timeout=300,
                           errors="replace")
        out = []
        for line in r.stdout.splitlines():
            m = SYM_RE.match(line.strip())
            if m and m.group(1) != "UNDEF":
                q = qual_name(m.group(3), m.group(4))
                if q:
                    out.append((m.group(3), q, m.group(2)))
        return os.path.basename(o).lower(), out

    with concurrent.futures.ThreadPoolExecutor(12) as ex:
        return dict(ex.map(one, objs))


def code_targets():
    """{target va: slot count} of the code pointers in initialised data (outside the .CRT$XCU table)."""
    out = collections.Counter()
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import repo_paths                            # build/map/ of the main checkout from a worktree too
    with open(repo_paths.build_map("relocs.csv"), newline="") as fh:
        for r in csv.DictReader(fh):
            # low confidence = a value that only looks like a code address (all 2,401 of them: shader microcode
            # words 0x3E8288.., 0xA000D-style pairs): left as they are
            if r["type"] != "DIR32" or r["kind"] != "data" or r["confidence"] != "high":
                continue
            s, t = int(r["site_va"], 16), int(r["target_va"], 16)
            if IDENT[0] <= s < IDENT[1] and CODE[0] <= t < CODE[1] and not XCU_TABLE[0] <= s < XCU_TABLE[1]:
                out[t] += 1
    return out


def annotations():
    """[(va, name, obj basename, kind)]: src/ FUNCTION annotations and port/ RW / PORT comments."""
    out = []
    for p in sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)):
        rel = os.path.relpath(p, os.path.join(ROOT, "src")).replace("\\", "/")
        if os.path.basename(p).startswith("_variant_"):
            continue
        obj = rel[:-4].replace("/", "__").lower() + ".obj"
        for va, _deco, name, _nm in callsiteaudit.annotated(rel):
            if name:
                out.append((va, name, obj, 1))
    for p in sorted(glob.glob(os.path.join(ROOT, "port", "**", "*.cpp"), recursive=True)):
        rel = os.path.relpath(p, os.path.join(ROOT, "port")).replace("\\", "/")
        obj = "port__" + rel[:-4].replace("/", "__").lower() + ".obj"
        for m in PORT_ANN.finditer(open(p, encoding="utf-8", errors="replace").read()):
            out.append((int(m.group(1), 16), m.group(2), obj, 2))
    return out


def symbol_names():
    names = {}
    with open(os.path.join(ROOT, "config", "symbols.csv"), newline="", encoding="utf-8") as fh:
        for r in csv.DictReader(fh):
            try:
                names.setdefault(int(r["address"], 16), r["name"])
            except (ValueError, KeyError):
                pass
    return names


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--obj", default=os.path.join(ROOT, "build", "port", "obj"))
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "port", "data"))
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)

    targets = code_targets()
    objs = [o for o in glob.glob(os.path.join(a.obj, "*.obj"))
            if not os.path.basename(o).lower().startswith(("data__", "agent"))]
    syms = obj_symbols(objs)
    by_name = collections.defaultdict(list)    # qualified name -> [(obj, sym, storage)]
    for obj, rows in syms.items():
        for sym, q, st in rows:
            by_name[q].append((obj, sym, st))

    bound = {}                                  # va -> (sym, kind)
    why = collections.Counter()
    statics = []
    ambiguous = []
    for va, name, obj, kind in annotations():
        if va not in targets or va in bound:
            continue
        cands = by_name.get(name, [])
        own = [c for c in cands if c[0] == obj]
        pick = own or cands
        ext = sorted({c[1] for c in pick if c[2] == "External"})
        if len(ext) == 1:
            bound[va] = (ext[0], kind)
        elif len(ext) > 1:
            ambiguous.append((va, name, ext))
            why["ambiguous"] += 1
        elif any(c[2] == "Static" for c in pick):
            statics.append((va, name, obj))
            why["static"] += 1
        else:
            why["no symbol"] += 1
            if a.v:
                print(f"  no symbol: {va:#x} {name} ({obj})")
    names = symbol_names()

    rows = []                                   # (va, symbol, kind)
    traps = []
    copies = []                                 # (va, length): leaves the port runs as copies of the XBE's bytes
    read = xbe_reader()
    for va in sorted(targets):
        if va in bound:
            sym, kind = bound[va]
            rows.append((va, sym, kind))
        else:
            n = copyable_leaf(read, va) if read else 0
            if n:
                kind = 6      # the start-up copies the bytes (port/platform/xbedata.cpp); the thunk is the fallback
                copies.append((va, n))
            else:
                kind = 4 if RW[0] <= va < RW[1] else 3 if va < RW[0] else 5
            traps.append(va)
            rows.append((va, f"_pct_{va:06X}", kind))
    lines = ["; tools/portcode.py: XBE code pointers -> port functions (generated; build/ only)", ".386",
             ".model flat", "EXTERN _PortCodeTrap:PROC"]
    for sym in sorted({s for _, s, k in rows if k in (1, 2)}):
        lines.append(f"EXTERN {sym}:PROC")
    lines += ["PUBLIC _g_portCodeTable", "PUBLIC _g_portCodeCount", ".const", "_g_portCodeCount DD %d" % len(rows),
              "_g_portCodeTable LABEL DWORD"]
    for va, sym, kind in rows:
        lines.append(f"DD 0{va:08X}h, {sym}, {kind}")
    lines.append(".code")
    for va in traps:
        lines += [f"_pct_{va:06X} PROC", f"push 0{va:08X}h", "call _PortCodeTrap", f"_pct_{va:06X} ENDP"]
    # thunks for bound symbols the compiler may not have emitted (alternatename targets)
    for va, sym, kind in rows:
        if kind in (1, 2):
            lines += [f"_pcx_{va:06X} PROC", f"push 0{va:08X}h", "call _PortCodeTrap", f"_pcx_{va:06X} ENDP"]
    lines.append("END")
    with open(os.path.join(a.out, "portcode.asm"), "w") as fh:
        fh.write("\n".join(lines) + "\n")

    cl = ["// tools/portcode.py: fallbacks and names for the code-pointer traps (generated; build/ only)",
          "struct PortCodeName { unsigned va; const char *name; };"]
    for va, sym, kind in rows:
        if kind in (1, 2):
            cl.append(f'#pragma comment(linker, "/alternatename:{sym}=_pcx_{va:06X}")')
    cl.append('extern "C" const PortCodeName g_portCodeNames[] = {')
    for va in sorted(set(traps) | {va for va, _, k in rows if k in (1, 2)}):
        nm = names.get(va, "").replace("\\", "\\\\").replace('"', '\\"')
        cl.append(f'    {{{va:#x}u, "{nm}"}},')
    cl += ["    {0u, 0}", "};"]
    # kind 6: (va, length) of the self-contained leaves start-up copies out of the user's XBE (no bytes here)
    cl.append("struct PortCodeCopy { unsigned va, size; };")
    cl.append('extern "C" const PortCodeCopy g_portCodeCopies[] = {')
    cl += [f"    {{{va:#x}u, {n}u}}," for va, n in copies]
    cl += ["    {0u, 0u}", "};"]
    with open(os.path.join(a.out, "portcode_alt.cpp"), "w") as fh:
        fh.write("\n".join(cl) + "\n")

    slots = collections.Counter()
    for va, _, kind in rows:
        slots[kind] += targets[va]
    kinds = {1: "src", 2: "port", 3: "trap-game", 4: "trap-rw", 5: "trap-other", 6: "xbe-copy"}
    print("portcode: %d code targets (%d slots): " % (len(rows), sum(targets.values())) +
          ", ".join(f"{kinds[k]} {sum(1 for r in rows if r[2] == k)} ({slots[k]} slots)" for k in kinds) +
          "; unbound annotations: " + ", ".join(f"{k} {n}" for k, n in why.items()))
    with open(os.path.join(a.out, "portcode_report.tsv"), "w") as fh:
        for va, name, obj in statics:
            fh.write(f"static\t{va:#x}\t{name}\t{obj}\n")
        for va, name, ext in ambiguous:
            fh.write(f"ambiguous\t{va:#x}\t{name}\t{' '.join(ext)}\n")
    if a.v:
        for va, name, obj in statics:
            print(f"  static: {va:#x} {name} ({obj})")
        for va, name, ext in ambiguous:
            print(f"  ambiguous: {va:#x} {name}: {ext}")


if __name__ == "__main__":
    sys.exit(main())

"""Check that every `func` row of config/symbols.csv names a function START in orig/default.xbe.

    python tools/symstarts.py [--all] [--tsv build/reports/symstarts.tsv]

A row is checked against the known starts (Ghidra's build/map/functions.csv, config/function_starts_vtable_agent.csv
and every `// FUNCTION: 0x..` annotation in src/). An address that is no known start is classified:

  MISALIGNED  inside a known function and NOT an instruction boundary of its linear disassembly: always wrong
  MID         an instruction boundary inside a known function, not after padding/ret/jmp: almost always wrong
              (a ps2map row that sits mid-function, esc406's 0xA1C90 inside 0xA1AC0)
  MERGED      a boundary inside a known function right after int3/nop padding or a ret/jmp: probably a real
              start Ghidra merged into its neighbour (fine; check by hand)
  GAP         outside every known function (fine if after padding: GAP-PAD, or right after a ret/jmp: GAP-RET;
              library code such as DSOUND is packed without padding)
  NOSECTION   not inside any XBE section

Prints only the suspicious rows (MISALIGNED/MID) unless --all; every row goes to the TSV (ltcg-matching.md esc408).
"""
import argparse, bisect, csv, glob, os, re, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))


def load_xbe(path):
    d = open(path, "rb").read()
    base = struct.unpack_from("<I", d, 0x104)[0]
    nsec, secha = struct.unpack_from("<II", d, 0x11C)
    secs = []
    for i in range(nsec):
        fl, va, vsz, raw, rsz = struct.unpack_from("<IIIII", d, secha - base + i * 56)
        secs.append((va, vsz, raw, rsz))
    return d, secs


def reader(d, secs):
    def read(va, n):
        for sva, vsz, raw, rsz in secs:
            if sva <= va < sva + rsz:
                o = raw + va - sva
                return d[o:o + min(n, sva + rsz - va)]
        return None
    return read


def src_starts(root):
    pat = re.compile(r"//\s*FUNCTION:\s*0x([0-9A-Fa-f]+)")
    out = {}
    for f in glob.glob(os.path.join(root, "src", "**", "*.cpp"), recursive=True):
        if os.path.basename(f).startswith("_variant"):
            continue
        with open(f, encoding="utf-8", errors="replace") as fh:
            for line in fh:
                m = pat.search(line)
                if m:
                    out[int(m.group(1), 16)] = os.path.relpath(f, root).replace("\\", "/")
    return out


def classify(addr, starts, funcs, fvas, read, md, strong=frozenset()):
    """-> (class, container_va or None, offset, prev-instruction text)"""
    if addr in starts:
        # a start only Ghidra knows, right where the previous function falls through into it, is likely a
        # false split of one function (Ghidra followed a symbol): FALLIN
        i = bisect.bisect_left(fvas, addr) - 1
        if i >= 0 and addr not in strong:
            va, size = funcs[i]
            if va + size == addr:
                code = read(va, size) or b""
                last = None
                for ins in md.disasm(code, va):
                    last = ins
                if last is not None and last.address + last.size == addr and not (
                        last.mnemonic in ("jmp", "int3", "nop") or last.mnemonic.startswith("ret")
                        or (last.mnemonic == "call" and size > 0)):
                    return "FALLIN", va, addr - va, f"{last.mnemonic} {last.op_str}".strip()
        return "START", None, 0, ""
    head = read(addr, 1)
    if head is None:
        return "NOSECTION", None, 0, ""
    i = bisect.bisect_right(fvas, addr) - 1
    cont = None
    while i >= 0 and fvas[i] > addr - 0x20000:
        va, size = funcs[i]
        if va < addr < va + size:
            cont = va
            break
        i -= 1
    prev_ok = False
    prev_txt = ""
    pb = read(addr - 1, 1)
    if pb in (b"\xcc", b"\x90"):
        prev_ok, prev_txt = True, "pad"
    if cont is None:
        if not prev_ok:  # byte heuristics for a ret/jmp right before (no function to disassemble from)
            p = read(addr - 5, 5) or b""
            if len(p) == 5 and (p[4] == 0xC3 or p[2] == 0xC2 or p[0] == 0xE9 or p[3] == 0xEB):
                return "GAP-RET", None, 0, p.hex()
        return ("GAP-PAD" if prev_ok else "GAP"), None, 0, prev_txt
    code = read(cont, addr - cont + 16) or b""
    last = None
    boundary = False
    for ins in md.disasm(code, cont):
        if ins.address == addr:
            boundary = True
            break
        if ins.address > addr:
            break
        last = ins
    if not boundary:
        return "MISALIGNED", cont, addr - cont, last.mnemonic if last else ""
    if last is not None:
        prev_txt = prev_txt or f"{last.mnemonic} {last.op_str}".strip()
        if last.mnemonic in ("ret", "jmp", "int3", "nop") or last.mnemonic.startswith("ret"):
            prev_ok = True
    return ("MERGED" if prev_ok else "MID"), cont, addr - cont, prev_txt


def main(argv=None):
    import capstone
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--all", action="store_true", help="print every non-START row, not only MISALIGNED/MID")
    ap.add_argument("--tsv", default=os.path.join(ROOT, "build", "reports", "symstarts.tsv"))
    ap.add_argument("--symbols", default=os.path.join(ROOT, "config", "symbols.csv"))
    a = ap.parse_args(argv)
    import repo_paths  # orig/ and build/map/ may live in the main checkout
    d, secs = load_xbe(repo_paths.orig("default.xbe"))
    read = reader(d, secs)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    funcs = []
    with open(repo_paths.build_map("functions.csv"), newline="") as fh:
        for r in csv.DictReader(fh):
            funcs.append((int(r["va"], 16), int(r["size"])))
    funcs.sort()
    fvas = [f[0] for f in funcs]
    starts = set(fvas)
    vt = os.path.join(ROOT, "config", "function_starts_vtable_agent.csv")
    if os.path.exists(vt):
        with open(vt) as fh:
            for line in fh:
                if line.startswith("0x"):
                    starts.add(int(line.split(",")[0], 16))
    srcs = src_starts(ROOT)
    starts |= set(srcs)
    rows = []
    with open(a.symbols, newline="", encoding="utf-8") as fh:
        for r in csv.DictReader(fh):
            if r.get("kind") != "func":
                continue
            try:
                addr = int(r["address"], 16)
            except ValueError:
                continue
            cls, cont, off, prev = classify(addr, starts, funcs, fvas, read, md, set(srcs))
            rows.append((addr, r["name"], r.get("source", ""), cls, cont, off, prev,
                         srcs.get(cont, "") if cont else ""))
    os.makedirs(os.path.dirname(a.tsv), exist_ok=True)
    with open(a.tsv, "w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t")
        w.writerow(["address", "name", "source", "class", "container", "offset", "prev", "container_src"])
        for addr, name, src, cls, cont, off, prev, csrc in rows:
            w.writerow([f"0x{addr:08X}", name, src, cls, f"0x{cont:08X}" if cont else "", hex(off), prev, csrc])
    show = {"MISALIGNED", "MID", "FALLIN"} | ({"MERGED", "GAP", "GAP-PAD", "NOSECTION"} if a.all else set())
    counts = {}
    for addr, name, src, cls, cont, off, prev, csrc in rows:
        counts[cls] = counts.get(cls, 0) + 1
        if cls in show:
            where = f" in 0x{cont:08X}+{off:#x} {csrc}" if cont else ""
            print(f"0x{addr:08X} {cls:10} {name} [{src}]{where} prev={prev}")
    print("counts:", ", ".join(f"{k} {v}" for k, v in sorted(counts.items())), "->", os.path.relpath(a.tsv, ROOT))
    return 1 if counts.get("MISALIGNED") or counts.get("MID") else 0


if __name__ == "__main__":
    sys.exit(main())

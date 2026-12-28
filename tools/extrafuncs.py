"""Functions our link emits and the game does not have, and callees that are not the game's (q4x).

usage: python tools/extrafuncs.py [--dir build/finallink] [--all] [--tsv FILE]

--dir: a finished tools/finallink.py link (default.exe, default.map, src_va.csv) or a whole-program DLL link (game.dll,
game.map, ltcgfull.json of ltcgfull.py / relink.py; the addresses then come from the annotations in src/).
A function that matches has its calls at the same offsets as the game's, so each call says which game address our callee
stands for. tools/harness.py masks these addresses. Printed:
  EXTRA   an emitted function without a game address: who calls it, and what the game calls at the same places
          (another name: a wrapper or second body that was not expanded; nothing: called by start-up code or a vtable)
  CALLEE  a function with a game address that a matching caller calls where the game calls another one
Only plain calls / jumps between functions (E8, E9) are read; --all also lists the extra functions nobody calls.
Output also: build/reports/extrafuncs.tsv. No compile, no link; about 10 s. Exit code 1 if there is a CALLEE row.
"""
import argparse
import bisect
import csv
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone  # noqa: E402
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = repo_paths.ROOT
GAME = (0x11000, 0x1CF05E)
NOT_OURS = re.compile(r"^(xapilib|xmv|dsound|xboxkrnl|b3\w*|xonlines|xvoice|libc\w*|d3d8ltcg|xgraphicsltcg):|^obj__i386__|"
                      r"^(g|code|qfe)_[0-9a-z_]+\.obj$|^(rdata|data|bss|xcu_init|mvp_traps|mvp_stubs|fillers)\.obj$", re.I)


def read_map(path):
    """[(address, name, object, is function)]"""
    out = []
    for l in open(path, errors="replace"):
        m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+(f )?\s*(?:i )?\s*(\S+)", l)
        if m:
            out.append((int(m.group(2), 16), m.group(1), m.group(4), bool(m.group(3))))
    return sorted(out)


def text_of(exe):
    """(address, bytes) of the PE's .text"""
    d = open(exe, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    n, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
    base = struct.unpack_from("<I", d, pe + 52)[0]
    for i in range(n):
        nm, _vs, va, rs, rp = struct.unpack_from("<8s4I", d, pe + 24 + opt + 40 * i)
        if nm.rstrip(b"\0") == b".text":
            return base + va, d[rp:rp + rs]
    sys.exit("no .text in " + exe)


def calls(code, va, md):
    """{offset: (mnemonic, target)} of the calls and jumps that leave the function, and its instruction starts"""
    out, ops = {}, []
    for ins in md.disasm(code, va):
        ops.append((ins.address - va, ins.mnemonic))
        if ins.bytes[0] in (0xE8, 0xE9) and ins.size == 5:
            t = ins.address + 5 + struct.unpack("<i", bytes(ins.bytes[1:5]))[0]
            if not va <= t < va + len(code):
                out[ins.address - va] = (ins.mnemonic, t)
    return out, ops


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--dir", default=os.path.join(ROOT, "build", "finallink"))
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--tsv", default=os.path.join(ROOT, "build", "reports", "extrafuncs.tsv"))
    ap.add_argument("--library", metavar="CSV", help="also write the library functions the game's code calls, with their addresses")
    a = ap.parse_args()
    dll = os.path.exists(os.path.join(a.dir, "game.dll"))
    tva, text = text_of(os.path.join(a.dir, "game.dll" if dll else "default.exe"))
    rows = [r for r in read_map(os.path.join(a.dir, "game.map" if dll else "default.map")) if tva <= r[0] < tva + len(text)]
    src_va = {}
    p = os.path.join(a.dir, "src_va.csv")
    if os.path.exists(p):
        src_va = {r["symbol"]: int(r["va"], 16) for r in csv.DictReader(open(p))}
    else:
        import finallink
        import glob
        objs = [(s, "") for s in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)
                if not os.path.basename(s).startswith("_")]
        src_va = {n: va for va, n in finallink.src_va_map(objs, os.path.join(a.dir, "game.map")).items()}
    x = Xbe(repo_paths.orig("default.xbe"))
    import finallink
    ends = dict(finallink.game_functions())
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    at, starts = {}, sorted({r[0] for r in rows})
    for va, n, o, f in rows:
        at.setdefault(va, []).append((n, o, f))
    known = {va: [src_va[n] for n, _o, _f in ns if n in src_va] for va, ns in at.items()}
    ours = lambda va: any(not NOT_OURS.search(o) for _n, o, _f in at.get(va, []))
    seen, matching = {}, 0                      # our callee -> {game callee: [caller address + offset]}
    for va, gs in known.items():
        g = next((q for q in gs if q in ends), None)
        if g is None:
            continue
        end = starts[bisect.bisect_right(starts, va)] if va != starts[-1] else tva + len(text)
        o, op = calls(x.read_va(g, ends[g] - g).rstrip(b"\xcc"), g, md)
        n, np = calls(text[va - tva:end - tva].rstrip(b"\xcc"), va, md)
        if op != np or set(o) != set(n):
            continue
        matching += 1
        for k in n:
            seen.setdefault(n[k][1], {}).setdefault(o[k][1], []).append((g, k))
    # callers of any kind, for the extra functions
    table, nextra, bad = [], 0, 0
    names = {}
    for r in csv.reader(open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8", errors="replace")):
        if r and r[0].startswith("0x"):
            names.setdefault(int(r[0], 16), r[1])
    for va in starts:
        ns = at[va]
        if known[va] or not ours(va) or not any(f for _n, _o, f in ns):
            continue
        n, o, _f = ns[0]
        if n.startswith(("_$E", "_f_", "__E", "??__E", "??__F", "_$F")):
            continue                                                    # start-up functions: the game has its own
        nextra += 1
        g = seen.get(va, {})
        if g or a.all:
            size = starts[bisect.bisect_right(starts, va)] - va if va != starts[-1] else 0
            print(f"EXTRA  {n[:88]} [{o}] {size:#x} bytes")
        for t, w in sorted(g.items()):
            print(f"         the game calls 0x{t:06X} {names.get(t, '')[:50]} at {len(w)} place(s), first 0x{w[0][0]:06X}+{w[0][1]:#x}")
        table.append(("EXTRA", n, o, " ".join(f"0x{t:06X}" for t in sorted(g)), " ".join(f"0x{w[0][0]:06X}" for w in g.values())))
    for va, g in sorted(seen.items()):
        if not known.get(va):
            continue
        for t, w in sorted(g.items()):
            if t not in known[va] and t in ends and not (t in src_va.values() and va in at and
                                                         any(src_va.get(n) == t for n, _o, _f in at[va])):
                bad += 1
                n = next(n for n, _o, _f in at[va] if n in src_va)
                print(f"CALLEE {n[:88]} (0x{known[va][0]:06X}): the game calls 0x{t:06X} {names.get(t, '')[:50]} at {len(w)} "
                      f"place(s), first 0x{w[0][0]:06X}+{w[0][1]:#x}")
                table.append(("CALLEE", n, f"0x{known[va][0]:06X}", f"0x{t:06X}", f"0x{w[0][0]:06X}"))
    if a.library:
        # the library functions our source calls, at the game's address of the same call: a check of tools/libplace.py's names
        rows_, traps = [], {n for va in at for n, o, _f in at[va] if "mvp_traps" in o}
        for va, g in seen.items():
            ns = [n for n, o, _f in at.get(va, []) if n not in traps or not n.startswith("_f_")]
            if known.get(va) or ours(va) or len(ns) != 1 or len(g) != 1:    # folded or ambiguous: says nothing
                continue
            t = next(iter(g))
            if t >= GAME[1] and not ns[0].startswith("_f_"):
                rows_.append((t, ns[0], len(g[t])))
        with open(a.library, "w", newline="", encoding="utf-8") as f:
            f.write("# written by tools/extrafuncs.py --library (q4x): library functions the game's own code calls, from the calls of\n"
                    "# matching functions\nva,symbol,calls\n")
            for t, n, k in sorted(rows_):
                f.write(f"0x{t:08X},{n},{k}\n")
        print(f"{a.library}: {len(rows_)} library functions")
    with open(a.tsv, "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        w.writerow(["kind", "our_symbol", "object_or_address", "game_calls", "first_caller"])
        w.writerows(table)
    print(f"{matching} functions with the game's instruction sequence read; {nextra} extra functions "
          f"({nextra - sum(1 for r in table if r[0] == 'EXTRA' and r[3])} that no such function calls), {bad} CALLEE rows")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()

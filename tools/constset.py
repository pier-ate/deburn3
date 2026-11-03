"""constset.py (esc349, promoted in esc360): float constants a NONMATCHING function reads, game vs our last harness
build, compared as multisets of VALUES regardless of alignment.

Every float-class instruction (x87 f*, SSE *ss/*sd/*ps, cvt*, comis*, movss/movsd) whose memory operand is an
absolute address is resolved to the value stored there: on the game side only in .rdata (0x380000-0x3B2360: the LTCG
float pool plus named const objects; .data globals are mutable, so they are skipped), on our side only in a read-only
section of the harness DLL. A value only the game reads usually means a wrong literal, a folded expression the game
keeps apart (`1.0f - 1.3f`), or a missing pool read (g_k<addr>); a value only ours reads, the reverse. `count-diff`
lists values both read, a different number of times.

Read-only: uses the last progress.py / tryfn.py builds (build/harness/src__<tu>/case.dll + case.map) and
build/progress.json; never compiles. Re-run it on current builds before chasing a constant (esc351: all three esc349
leads were stale or products of a reordered expression).

usage:
    python tools/constset.py                      # every NONMATCHING function with a harness build
    python tools/constset.py 0x1A1000 0xBAB00     # only these function VAs
    python tools/constset.py --tu world/ --tu race_00
    python tools/constset.py --vas-from build/agent_esc349/imported.json   # VAs = the keys of a JSON object/list
Writes build/reports/constset.tsv (va, tu, game_only, ours_only, count_diff) and prints the same rows.
"""
import argparse
import json
import os
import re
import struct
import sys
from collections import Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
FOP = re.compile(r"^(f\w+|\w+s[sd]|cvt\w+|comis\w|ucomis\w|movs[sd]|\w+ps)$")
NUM = re.compile(r"\[(0x[0-9a-f]+)\]")
RDATA = (0x380000, 0x3B2360)   # game .rdata range read as constants (pool + named const objects)


def const_values(insns, readf):
    """Counter of float values (rounded to 6 significant digits) that float instructions read from absolute
    addresses. insns: objects with .mnemonic and .op_str (capstone); readf(addr, size) -> bytes or None."""
    c = Counter()
    for ins in insns:
        if not FOP.match(ins.mnemonic):
            continue
        m = NUM.search(ins.op_str)
        if not m:          # [reg + disp], [reg*4 + table]: not an absolute constant
            continue
        a = int(m.group(1), 16)
        size = 8 if "qword" in ins.op_str else 4
        b = readf(a, size)
        if not b or len(b) != size:
            continue
        v = struct.unpack("<f" if size == 4 else "<d", b)[0]
        if v != v:         # NaN masks etc. (andps with a sign mask): keep the bits
            c["0x" + b[::-1].hex()] += 1
            continue
        c[float("%.6g" % v)] += 1
    return c


HEX = re.compile(r"\b0x[0-9a-f]+\b")


def _cstr(b):
    """The NUL-terminated printable ASCII (or UTF-16LE: 'L"..."') string at the start of b, else None."""
    if not b:
        return None
    z = b.find(b"\0")
    if z >= 2 and all(32 <= c < 127 or c in (9, 10, 13) for c in b[:z]):
        return b[:z].decode("ascii")
    if len(b) >= 6 and b[1] == 0 and 32 <= b[0] < 127:      # wide: c,0,c,0,...,0,0
        out = []
        for k in range(0, len(b) - 1, 2):
            ch = b[k] | b[k + 1] << 8
            if ch == 0:
                return 'L"%s"' % "".join(out) if len(out) >= 2 else None
            if not 32 <= ch < 127:
                return None
            out.append(chr(ch))
    return None


def str_values(insns, readf):
    """(esc391) Counter of string literals any instruction addresses absolutely (`push 0x..`, `mov edx, 0x..`,
    `[0x..]`): a game-only / ours-only string is a wrong or missing literal regardless of alignment (datacheck's STR
    rows pair by alignment and mispair in long registration lists). readf(addr, n) -> bytes or None."""
    c = Counter()
    for ins in insns:
        if ins.mnemonic.startswith("j") or ins.mnemonic == "call" or FOP.match(ins.mnemonic):
            continue
        for h in HEX.findall(ins.op_str):
            a = int(h, 16)
            if a < 0x10000:
                continue
            s = _cstr(readf(a, 160))
            if s is not None:
                c[s] += 1
    return c


def compare(go, gn):
    """(game_only, ours_only, count_diff) of two value Counters."""
    key = lambda v: (isinstance(v, str), v if not isinstance(v, str) else 0, str(v))
    onlyg = sorted(set(go) - set(gn), key=key)
    onlyn = sorted(set(gn) - set(go), key=key)
    cnt = {k: (go[k], gn[k]) for k in sorted(set(go) & set(gn), key=key) if go[k] != gn[k]}
    return onlyg, onlyn, cnt


def harness_dir(rel):
    return os.path.join(ROOT, "build", "harness",
                        "src__" + os.path.splitext(rel)[0].replace("\\", "__").replace("/", "__"))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("vas", nargs="*", help="only these function VAs")
    ap.add_argument("--tu", action="append", default=[], help="only TUs whose path contains this (repeatable)")
    ap.add_argument("--vas-from", help="JSON file whose keys (object) or items (list) are VAs to check")
    ap.add_argument("--str", action="store_true",
                    help="(esc391) compare string literals instead of float constants -> constset_str.tsv")
    ap.add_argument("--out")
    a = ap.parse_args()
    if not a.out:
        a.out = os.path.join(ROOT, "build", "reports", "constset_str.tsv" if a.str else "constset.tsv")

    import datacheck as dc
    import harness
    from xbe import Xbe

    want = {int(v, 16) for v in a.vas}
    if a.vas_from:
        j = json.load(open(a.vas_from, encoding="utf-8"))
        want |= {int(k, 16) for k in (j if isinstance(j, list) else j.keys())}
    ledger = json.load(open(os.path.join(ROOT, "build", "progress.json"), encoding="utf-8"))
    tus = ledger.get("files") or ledger
    orig = Xbe(repo_paths.orig("default.xbe"))
    starts = harness.original_function_starts()

    def oread(addr, n):
        if not RDATA[0] <= addr < RDATA[1]:
            return None
        try:
            return orig.read_va(addr, n)
        except ValueError:
            return None

    def sread(addr, n):          # strings: game .rdata + initialised .data
        if not dc.DATA_RANGE[0] <= addr < dc.DATA_RANGE[1]:
            return None
        for k in (n, 32, 8):
            try:
                return orig.read_va(addr, k)
            except Exception:  # noqa: BLE001
                continue
        return None

    rows = []
    for rel, entry in sorted(tus.items()):
        if not isinstance(entry, dict) or "results" not in entry:
            continue
        if a.tu and not any(s.replace("/", "\\") in rel or s in rel for s in a.tu):
            continue
        bad = {int(k, 16) for k, v in entry["results"].items() if v == "differs"}
        if want:
            bad &= want
        if not bad:
            continue
        d = harness_dir(rel)
        dll, mapf = os.path.join(d, "case.dll"), os.path.join(d, "case.map")
        if not (os.path.exists(dll) and os.path.exists(mapf)):
            continue
        try:   # a build may be in progress in another process: skip a half-written DLL or map
            img = dc.Image(dll, mapf)
            _, targets = dc.tu_targets(rel)
            syms = harness.map_symbols(mapf)
            _, tva, text = harness.pe_text(dll)
        except Exception as e:  # noqa: BLE001
            print("skip %s: %s" % (rel, e), file=sys.stderr)
            continue
        new_starts = sorted(set(syms.values()))

        def nread(addr, n):
            return img.read(addr, n) if img.readonly(addr) else None

        def nread_s(addr, n):
            if not img.readonly(addr):
                return None
            for k in (n, 32, 8):
                try:
                    b = img.read(addr, k)
                except Exception:  # noqa: BLE001
                    continue
                if b:
                    return b
            return None

        for va_s, name in targets:
            va = int(va_s, 16)
            if va not in bad:
                continue
            cand = [s for s in syms if name in s]
            if len(cand) > 1 and name in syms:
                cand = [name]
            if len(cand) != 1:
                continue
            sva = syms[cand[0]]
            o_end = next((f for f in starts if f > va), None)
            o = harness.func_insns(harness.orig_code(orig, va, o_end), va, o_end)
            n = harness.func_insns(text[sva - tva:], sva, next((v for v in new_starts if v > sva), None))
            if a.str:
                onlyg, onlyn, cnt = compare(str_values(o, sread), str_values(n, nread_s))
            else:
                onlyg, onlyn, cnt = compare(const_values(o, oread), const_values(n, nread))
            if onlyg or onlyn:
                rows.append((va, rel.replace("\\", "/"), onlyg, onlyn, cnt))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        f.write("va\ttu\tgame_only\tours_only\tcount_diff\n")
        for va, rel, g, n, c in rows:
            line = "0x%X\t%s\t%s\t%s\t%s" % (va, rel, g, n, c)
            f.write(line + "\n")
            print(line)
    print("%d functions with a game-only or ours-only constant -> %s" % (len(rows), os.path.relpath(a.out, ROOT)),
          file=sys.stderr)


if __name__ == "__main__":
    main()

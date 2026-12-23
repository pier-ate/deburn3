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
    python tools/constset.py --signpairs          # (esc435) fold pairs only: neg / neg~ / ulp / recip / prod / sum
    python tools/constset.py --tunables           # (esc630) literal where the game reads a .data global (refs > 1 =
                                                  # registered/written elsewhere: a real tunable) -> constset_tunables.tsv
    python tools/constset.py --cmpimm             # (esc630) cmp immediates as multisets (noisy) -> constset_cmpimm.tsv
Writes build/reports/constset.tsv (va, tu, game_only, ours_only, count_diff) and prints the same rows;
--signpairs writes build/reports/constset_signpairs.tsv (va, tu, kind, game, ours), exact values (see sign_pairs).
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
RDATA = (0x2CC200, 0x3B2360)   # i3n: from the library sections on (64.0 at 0x35BF1C in D3D is read by 0xB1660,
                               # 0x837F0, 0xC5B20: were false ours-only rows). .rdata itself starts at 0x36B7C0,
                               # read as constants (pool + named const objects); esc632: the
                               # whole section (was 0x380000: 0x372B18 = 1.15 read by 0x186E70/0x49FD0/0xF1160
                               # showed as ours-only and as a false --tunables row)


def const_values(insns, readf, exact=False):
    """Counter of float values (rounded to 6 significant digits; exact=True: the exact stored value, so a folded
    `0.85f - 1.0f` = -0.14999998 stays apart from -0.15f) that float instructions read from absolute addresses.
    insns: objects with .mnemonic and .op_str (capstone); readf(addr, size) -> bytes or None."""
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
        c[v if exact else float("%.6g" % v)] += 1
    return c


HEX = re.compile(r"\b0x[0-9a-f]+\b")


CMPIMM = re.compile(r",\s*(-?0x[0-9a-f]+|-?\d+)$")


def cmp_values(insns):
    """(esc630) Counter of the immediates of `cmp x, imm` (|imm| < 0x10000, so addresses stay out)."""
    c = Counter()
    for ins in insns:
        if ins.mnemonic != "cmp":
            continue
        m = CMPIMM.search(ins.op_str)
        if not m:
            continue
        v = int(m.group(1), 0)
        if v >= 0x80000000:
            v -= 0x100000000
        if abs(v) < 0x10000:
            c[v] += 1
    return c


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


def _close(a, b):
    return abs(a - b) <= 2e-6 * max(abs(a), abs(b), 1e-30)


def sign_pairs(go, gn):
    """(esc435) Sign, reciprocal and near-value pairs between the two value Counters (best with exact values): a
    value the game reads more often than ours whose negation, reciprocal or 1-ulp neighbour ours reads more often
    than the game. List of (kind, game_value, ours_value), kind:
      'neg'   g == -n: `0 - a*K` folded to `a * -K` (esc433) or `x + a*-K` rewritten as `x - a*K` (esc435);
      'neg~'  g ~ -n but not exactly: the same fold over a folded literal (`v * (0.85f - 1.0f)`, 0x136610);
      'ulp'   g ~ n, same sign, other bits: a folded literal (esc208: `1.0f - 1.3f`) or a rounded one;
      'recip' g ~ +-1/n: `a / K` vs `a * (1/K)` (esc208), often two unrelated uses of 0.5 and 2;
      'prod'  n ~ +-g1*g2 (game value given as 'g1*g2'), n not in another pair: our compiler folds the constants of
              `a * K1 * K2` into one (0x19F560's m_00 * 0.44704f * 0.55f); the game multiplies twice: name a * K1.
      'sum'   n ~ g1+g2 or |g1-g2| (no prod pair): the same for `a + K1 + K2`; noisy (1+1=2), read the source.
    0 and NaN-mask keys are skipped."""
    gs = [v for v in go if not isinstance(v, str) and v != 0 and go[v] > gn.get(v, 0)]
    ns = [v for v in gn if not isinstance(v, str) and v != 0 and gn[v] > go.get(v, 0)]
    out = []
    for g in gs:
        for n in ns:
            if g == -n:
                out.append(("neg", g, n))
            elif _close(g, -n):
                out.append(("neg~", g, n))
            elif _close(g, n):
                out.append(("ulp", g, n))
            elif _close(g, 1.0 / n) or _close(g, -1.0 / n):
                out.append(("recip", g, n))
    paired = {n for _, _, n in out}
    for n in ns:               # 'prod': ours reads K1*K2 where the game reads K1 and K2 (a*K1*K2 folded, esc435)
        if n in paired:
            continue
        for i, g1 in enumerate(gs):
            hit = next((g2 for g2 in gs[i:] if _close(n, g1 * g2) or _close(n, -g1 * g2)), None)
            if hit is not None:
                out.append(("prod", "%r*%r" % (g1, hit), n))
                break
        else:
            for i, g1 in enumerate(gs):   # 'sum': ours reads K1+K2 / K1-K2 (`a + K1 + K2`, `a - K1 - K2` folded)
                hit = next((g2 for g2 in gs[i:] if _close(n, g1 + g2) or _close(abs(n), abs(g1 - g2))), None)
                if hit is not None:
                    out.append(("sum", "%r,%r" % (g1, hit), n))
                    break
    return out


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
    ap.add_argument("--signpairs", action="store_true",
                    help="(esc435) only sign (K vs -K: esc433's folded `0 - a*K`) and reciprocal (K vs 1/K) pairs "
                         "between game and ours -> constset_signpairs.tsv")
    ap.add_argument("--tunables", action="store_true",
                    help="(esc630) literals in place of mutable globals: the game reads value V from a .data global "
                         "(a registered tunable, g_score3F741C) where ours reads V as a literal -> constset_tunables.tsv")
    ap.add_argument("--cmpimm", action="store_true",
                    help="(esc630) integer cmp immediates (branch thresholds) game vs ours as multisets "
                         "-> constset_cmpimm.tsv; noisy (strength-reduced loop counters, `> 7` vs `>= 8`)")
    ap.add_argument("--matches", action="store_true",
                    help="(esc632) also check MATCH functions (the harness masks addresses, so a MATCH can read a "
                         "literal where the game reads a tunable: use with --tunables)")
    ap.add_argument("--out")
    a = ap.parse_args()
    if a.cmpimm and not a.out:
        a.out = os.path.join(ROOT, "build", "reports", "constset_cmpimm.tsv")
    if not a.out:
        a.out = os.path.join(ROOT, "build", "reports", "constset_tunables.tsv" if a.tunables else
                             "constset_str.tsv" if a.str else
                             "constset_signpairs.tsv" if a.signpairs else "constset.tsv")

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

    _code = []

    def code_refs(addr):         # (esc630) code locations holding the address: 1 = read here only (a constant in
        if not _code:            # practice); more = registered/written elsewhere (a real tunable: g_score3F741C 3)
            _code.append(orig.read_va(0x11000, 0x2CC200 - 0x11000))
        return _code[0].count(struct.pack("<I", addr))

    def dread(addr, n):          # (esc630) game mutable data: .data outside the .rdata range
        if RDATA[0] <= addr < RDATA[1] or not dc.DATA_RANGE[0] <= addr < dc.DATA_RANGE[1]:
            return None
        try:
            return orig.read_va(addr, n)
        except Exception:  # noqa: BLE001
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
        bad = {int(k, 16) for k, v in entry["results"].items()
               if v == "differs" or (a.matches and v == "MATCH")}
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
            if a.cmpimm:
                # (esc630) small integer immediates of cmp/test instructions (branch thresholds, enum tests),
                # as multisets: a threshold only one side compares against (`> 7` vs `>= 8` shows up as a 7/8 pair)
                onlyg, onlyn, cnt = compare(cmp_values(o), cmp_values(n))
                if onlyg or onlyn:
                    rows.append((va, rel.replace("\\", "/"), onlyg, onlyn, cnt))
                continue
            if a.tunables:
                # (esc630) game float reads of a mutable .data global whose value ours reads as a literal (read-only)
                # more often than the game reads that value from .rdata: a literal in place of a tunable
                gd = const_values(o, dread)
                go = const_values(o, oread)
                gn = const_values(n, nread)
                hits = []
                for v, k in gd.items():
                    if isinstance(v, str) or gn.get(v, 0) <= go.get(v, 0):
                        continue
                    addrs = sorted({int(m.group(1), 16) for ins in o if FOP.match(ins.mnemonic)
                                    for m in [NUM.search(ins.op_str)] if m and dread(int(m.group(1), 16), 4)
                                    and float("%.6g" % struct.unpack("<f", dread(int(m.group(1), 16), 4))[0]) == v})
                    hits.append((v, k, gn[v] - go.get(v, 0),
                                 " ".join("0x%X(refs %d)" % (x, code_refs(x)) for x in addrs)))
                if hits:
                    rows.append((va, rel.replace("\\", "/"), hits))
                continue
            if a.str:
                onlyg, onlyn, cnt = compare(str_values(o, sread), str_values(n, nread_s))
            else:
                go = const_values(o, oread, exact=a.signpairs)
                gn = const_values(n, nread, exact=a.signpairs)
                if a.signpairs:
                    sp = sign_pairs(go, gn)
                    if sp:
                        rows.append((va, rel.replace("\\", "/"), sp))
                    continue
                onlyg, onlyn, cnt = compare(go, gn)
            if onlyg or onlyn:
                rows.append((va, rel.replace("\\", "/"), onlyg, onlyn, cnt))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        if a.tunables:
            f.write("va\ttu\tvalue\tgame_data_reads\tours_extra_literal_reads\tgame_data_addrs\n")
            for va, rel, hits in rows:
                for v, k, extra, addrs in hits:
                    line = "0x%X\t%s\t%s\t%d\t%d\t%s" % (va, rel, v, k, extra, addrs)
                    f.write(line + "\n")
                    print(line)
        elif a.signpairs:
            f.write("va\ttu\tkind\tgame\tours\n")
            for va, rel, sp in rows:
                for kind, g, n in sp:
                    line = "0x%X\t%s\t%s\t%s\t%s" % (va, rel, kind, g, n)
                    f.write(line + "\n")
                    print(line)
        else:
            f.write("va\ttu\tgame_only\tours_only\tcount_diff\n")
            for va, rel, g, n, c in rows:
                line = "0x%X\t%s\t%s\t%s\t%s" % (va, rel, g, n, c)
                f.write(line + "\n")
                print(line)
    print("%d functions with %s -> %s" % (len(rows), "a sign/reciprocal pair" if a.signpairs
                                          else "a game-only or ours-only constant", os.path.relpath(a.out, ROOT)),
          file=sys.stderr)


if __name__ == "__main__":
    main()

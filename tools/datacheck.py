"""Data-operand check for harness MATCHes (esc62): does our function address the SAME data object as the game?

tools/harness.py masks every image address, so a function that reads the wrong global, a neighbouring struct member,
or a float literal whose bits differ from the game's constant still "MATCHES" (esc61 found 13 such functions and 21
rounded literals with the final link). This check needs no final link. For every address pair (original operand,
our operand) that the instruction compare matched, with the original operand in the game's data (.rdata/.data/.bss):

  1. ours is resolved to `symbol + offset` through the harness map (nearest public symbol at or below it, outside
     .text);
  2. the symbol says what the original operand must be:
       __real@<8 hex>  / __real@<16 hex>   float / double literal: the original's dword/qword at its operand must
                                           have the same bits                                     -> FLOAT
       ??_C@...                            string literal: the original's bytes at its operand must be our string
                                           (with its NUL)                                         -> STR
       a named global (`?g_x@@3HA`, `_g_x`) with a known original address (config/symbols.csv, `// 0x...` comments on
                                           declarations and definitions in src/ and include/): address + offset must
                                           equal the original operand                             -> WRONG
     vtables (??_7), unknown names and harness-only objects are not checked;
  3. LIT (information only): ours is a float literal with the right bits but the game reads it outside the LTCG
     float pool 0x3B1684-0x3B2354, i.e. from a named const object (esc61: "literal vs const object").

The map lists no statics (LTCG maps never do), so `symbol + offset` can be a static placed after a global: WRONG with a
large offset into a symbol is reported as WRONG? (low confidence). Only FLOAT, STR and WRONG are errors.

Usage:
    python tools/datacheck.py [--all | TU-substring ...] [--verbose]
        re-checks the harness MATCHes of src TUs from their last harness build (build/harness/src__*/case.dll + map,
        build/progress.json results); no compile. Prints one line per flagged function and a summary.
tools/harness.py runs the same check on every MATCH and prints `  0x<va> DATA? <kind> ...` lines under it;
tools/progress.py records them per TU as "data" in build/progress.json (MATCH still counts as MATCH).

    python tools/datacheck.py --report [--report-out F]
        (esc578) both modes over every TU's last harness build (no compile, ~35 s) -> build/reports/datawrong.tsv
        (class, va, tu, status, conf, kind, detail), one class per finding (classify()): ORDER = the same objects
        in another order (in a MATCH: a commutative sum written in the wrong operand order, esc576), WRONG =
        another object (behaviour lead), ORDER? = a NONMATCHING swap row, ALIGN = NONMATCHING row whose game
        string/global/address occurs in the TU source (mis-paired diff rows), LOW = WRONG? / lo, INFO = STATIC/LIT.
        STATIC (esc578, information only, both modes): ours is read-only data past a named object holding the game's
        non-zero value (function-local `static const` objects the map does not list; audio/trackaudio's CgsIDs).

    python tools/datacheck.py --nonmatching [--all | TU-substring ...] [--va 0x.. ...] [--min-conf hi] [--verbose]
        (esc308) the same check on the NONMATCHING ("differs") functions of the last harness builds. Their listings
        do not pair 1:1, so the address pairs come from harness.diff_rows' alignment (difflib over mnemonics): only
        pairs of the SAME mnemonic inside an aligned block, whose texts have the same shape once registers and
        numbers are masked (row kinds equal / regalloc / stack-slot / operand), are used; pairs from mis-aligned
        stretches (different mnemonics) are never paired. Each finding carries a confidence:
          hi   the row is equal / regalloc / stack-slot and a neighbouring row (before or after) is too;
          lo   an operand row (`!i`), or no aligned neighbour (read these with `harness.py --show` open).
        One extra kind, nonmatching mode only:
          FVAL a float op (SSE ss/sd, x87) whose game operand is in initialised .rdata/.data and ours in a READ-ONLY
               section of our DLL that the checks above cannot name (a static const, a const object past a literal):
               the two values differ. Our writable data is never compared (harness stand-in values are arbitrary).
        Writes build/reports/datacheck_nm.tsv (va, tu, conf, kind, offset, game, ours, detail) unless --out is given.
        esc306 is the case it exists for: 0xE3F20 stored k*19 and k*38 to each other's field; the game reads 19 from
        0x3A5594 and 38 from 0x399654 (outside the LTCG pool) on rows the diff calls equal, so the score was the same.
"""
import argparse
import bisect
import glob
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA_RANGE = (0x36B7C0, 0x76B940)      # the original .rdata + .data (with its zero-fill tail)
FLOAT_POOL = (0x3B1684, 0x3B2354)      # the LTCG float/double literal pool of the game
MAPLINE = re.compile(r"\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s")
ERRORS = ("FLOAT", "STR", "WRONG")
BIG_OFFSET = 0x400                     # beyond this into a symbol, the operand may be an unlisted static

_expected = None


def expected_addresses():
    """{identifier: original va} of every src global with a known address (memoised; ~0.7 s)."""
    global _expected
    if _expected is None:
        import datadefs
        import finaldata
        m = dict(datadefs.data_address_map())
        for k, v in finaldata.definition_addresses().items():
            m.setdefault(k, v)
        _expected = m
    return _expected


def ident(sym):
    """Identifier of a data symbol: `?g_x@@3HA` -> g_x, `?m@C@@2HA` -> m, `_g_x` -> g_x; None for special names."""
    if sym.startswith("?"):
        if sym.startswith("??"):
            return None
        m = re.match(r"\?([^@?]+)@", sym)
        return m.group(1) if m else None
    if sym.startswith("_") and not sym.startswith("__"):
        return sym[1:]
    return None


class Image:
    """A harness DLL: section bytes by VA and its map's data symbols (outside .text), sorted."""

    def __init__(self, dll, mapf):
        d = open(dll, "rb").read()
        pe = struct.unpack_from("<I", d, 0x3C)[0]
        nsec, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
        self.base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
        self.secs, self.text, self.ro = [], (0, 0), []
        sh = pe + 24 + opt
        for i in range(nsec):
            name = d[sh + i * 40:sh + i * 40 + 8].rstrip(b"\0")
            vsz, va, rsz, raw = struct.unpack_from("<4I", d, sh + i * 40 + 8)
            self.secs.append((self.base + va, max(vsz, rsz), d[raw:raw + rsz]))
            if not struct.unpack_from("<I", d, sh + i * 40 + 36)[0] & 0x80000000:   # not IMAGE_SCN_MEM_WRITE
                self.ro.append((self.base + va, self.base + va + max(vsz, rsz)))
            if name == b".text":
                self.text = (self.base + va, self.base + va + vsz)
        syms = []
        for line in open(mapf, errors="replace"):
            m = MAPLINE.match(line)
            if m:
                a = int(m.group(4), 16)
                if not self.text[0] <= a < self.text[1] and a >= self.base and m.group(3) != "___ImageBase":
                    syms.append((a, m.group(3)))
        syms.sort()
        self.syms, self.addrs = syms, [a for a, _ in syms]
        self.names = {ident(s) for _, s in syms} - {None}

    def read(self, va, n):
        for s, size, data in self.secs:
            if s <= va < s + size:
                o = va - s
                return (data[o:o + n] + b"\0" * n)[:n]
        return None

    def readonly(self, va):
        return any(s <= va < e for s, e in self.ro) and not self.text[0] <= va < self.text[1]

    def before(self, va, n):
        """The n symbols at or before va (nearest first)."""
        i = bisect.bisect_right(self.addrs, va)
        return self.syms[max(0, i - n):i][::-1]

    def next_symbol(self, va):
        i = bisect.bisect_right(self.addrs, va)
        return self.syms[i] if i < len(self.syms) else None

    def resolve(self, va):
        i = bisect.bisect_right(self.addrs, va) - 1
        if i < 0:
            return None, 0
        return self.syms[i][1], va - self.syms[i][0]


def same_const(a, b, orig, img):
    """True when our operand b is read-only data whose 4 bytes equal the game's at a (and are not all zero)."""
    if not img.readonly(b):
        return False
    ours = img.read(b, 4)
    try:
        theirs = orig.read_va(a, 4)
    except ValueError:
        return False
    return ours is not None and ours == theirs and ours != b"\0\0\0\0"


def check(pairs, orig, img):
    """Findings for one function: [(kind, text)] over its (original, ours) address pairs."""
    exp = expected_addresses()
    out, seen = [], set()
    for a, b in pairs:
        if not DATA_RANGE[0] <= a < DATA_RANGE[1] or (a, b) in seen:
            continue
        seen.add((a, b))
        if img.text[0] <= b < img.text[1]:
            continue
        sym, off = img.resolve(b)
        if sym is None:
            continue
        if (sym.startswith("__real@") or sym.startswith("??_C@")) and off >= 8:
            continue            # past the literal: an unlisted static that LTCG placed after it
        if sym.startswith("__real@"):
            if off:
                continue
            bits = sym[7:]
            n = len(bits) // 2
            try:
                want = int(bits, 16)
            except ValueError:
                continue
            try:
                got = int.from_bytes(orig.read_va(a - off, n), "little")
            except ValueError:          # .bss: the game reads a variable where we read a literal
                out.append(("FLOAT", f"orig {a:#x} is uninitialised data; ours {sym}"))
                continue
            if off == 0 and got != want:
                fmt = "<f" if n == 4 else "<d"
                gv = struct.unpack(fmt, got.to_bytes(n, "little"))[0]
                wv = struct.unpack(fmt, want.to_bytes(n, "little"))[0]
                out.append(("FLOAT", f"orig {a:#x} = {got:0{2 * n}x} ({gv:.9g}); ours {sym} ({wv:.9g})"))
            elif off == 0 and not FLOAT_POOL[0] <= a < FLOAT_POOL[1]:
                out.append(("LIT", f"orig {a:#x} (a const object outside the float pool); ours {sym}"))
            continue
        if sym.startswith("??_C@"):
            s0 = img.read(b - off, 4096) or b""
            z = s0.find(b"\0\0" if sym.startswith("??_C@_1") else b"\0")
            ours = s0[:z + (2 if sym.startswith("??_C@_1") else 1)] if z >= 0 else s0
            try:
                theirs = orig.read_va(a - off, len(ours))
            except ValueError:
                theirs = b"<.bss>"
            if theirs != ours:
                out.append(("STR", f"orig {a:#x} = {theirs[:24]!r}; ours {sym} = {ours[:24]!r}"))
            continue
        nxt = img.next_symbol(b)
        if nxt and nxt[0] - b <= 0x20 and ident(nxt[1]) in exp and exp[ident(nxt[1])] - (nxt[0] - b) == a:
            continue        # `array - k` displacement of the next object (strength-reduced loops: [esi + g_x - 1])
        if any(exp.get(ident(s)) is not None and exp[ident(s)] + (b - sa) == a for sa, s in img.before(b, 8)):
            continue        # an earlier object + offset: a harness stand-in array declared smaller than the game's
                            # (g_onlinePlayers[4] ran into the next harness global)
        name = ident(sym)
        if name is None or name not in exp:
            continue
        want = exp[name] + off
        if want != a:
            size = sizes().get(name)
            if size and off >= size:
                continue        # past our object: an unlisted static that LTCG placed after it
            if off and same_const(a, b, orig, img):
                # esc578: read-only data past a named object with the game's (non-zero) value at the game's operand:
                # a function-local `static const` the map does not list (audio/trackaudio's CgsID statics behind
                # kTrkLoopId39CB80): the same value, so no behaviour difference -- information only
                out.append(("STATIC", f"orig {a:#x} = ours {name}+{off:#x} (unlisted read-only static, same value)"))
                continue
            other = reverse().get(a)
            sure = off == 0 or (size and off < size) or abs(a - want) <= 0x100 or other in img.names
            kind = "WRONG" if sure else "WRONG?"
            out.append((kind, f"orig {a:#x}{' (' + other + ')' if other else ''}; ours {name}+{off:#x} = {want:#x}"))
    return out


OK_ROWS = (" ", "e", "r", "s")
_SHAPE_REG = re.compile(r"\b(e?[abcd]x|[abcd][lh]|e?[sd]il?|e?[sb]pl?|xmm\d|mm\d|st\(\d\))\b")
FLOAT_OP = re.compile(r"^(f(?!i|st|ld[cz1lp]|xch|chs|abs|sqrt)\w*|\w+s[sd]|cvtss2sd|cvtsd2ss|cvtsi2s[sd]|"
                      r"cvtt?s[sd]2si|movss|movsd|movaps|movups)$")
DATA_INIT = (0x36B7C0, 0x3B2360 + 0x6844C)  # .rdata + the initialised part of .data (no zero-fill tail)


def aligned_pairs(o, n, orig_img, new_img):
    """(esc308) Address pairs of a NONMATCHING function, from harness.diff_rows' alignment: [(game addr, our addr,
    conf, row kind, game insn index, our insn index)]. Only same-mnemonic pairs of an aligned block whose texts have
    the same shape with registers and numbers masked; conf 'hi' for an OK row (equal/encoding/regalloc/stack-slot)
    with an OK neighbour, else 'lo'."""
    import harness
    from difflib import SequenceMatcher
    o_lo, o_hi = o[0].address, o[-1].address + o[-1].size
    n_lo, n_hi = n[0].address, n[-1].address + n[-1].size
    a = [harness.text(i, o_lo, o_hi) for i in o]
    b = [harness.text(i, n_lo, n_hi) for i in n]
    sm = SequenceMatcher(None, [i.mnemonic for i in o], [i.mnemonic for i in n], autojunk=False)
    rows = []
    for op, a0, a1, b0, b1 in sm.get_opcodes():
        if op == "equal":
            for i, j in zip(range(a0, a1), range(b0, b1)):
                rows.append((i, j, harness._kind(a[i], b[j], o[i].size, n[j].size, orig_img, new_img)))
        else:
            for k in range(max(a1 - a0, b1 - b0)):
                rows.append((a0 + k if a0 + k < a1 else None, b0 + k if b0 + k < b1 else None, "x"))
    shape = lambda t: harness.NUM.sub("#", _SHAPE_REG.sub("R", t))
    out = []
    for r, (i, j, kd) in enumerate(rows):
        if i is None or j is None or kd == "x" or o[i].mnemonic != n[j].mnemonic:
            continue
        if o[i].mnemonic == "call" or o[i].mnemonic.startswith("j"):
            continue
        if shape(a[i]) != shape(b[j]):
            continue
        nb = any(0 <= x < len(rows) and rows[x][0] is not None and rows[x][1] is not None and rows[x][2] in OK_ROWS
                 for x in (r - 1, r + 1))
        conf = "hi" if kd in OK_ROWS and nb else "lo"
        for x, y in zip(harness.NUM.findall(a[i]), harness.NUM.findall(b[j])):
            va, vb = int(x, 0), int(y, 0)
            if orig_img[0] <= va < orig_img[1] and new_img[0] <= vb < new_img[1]:
                out.append((va, vb, conf, kd, i, j))
    return out


def fval(oi, a, b, orig, img):
    """(esc308) FVAL: a float op reading initialised game data and our read-only data whose values differ."""
    if not FLOAT_OP.match(oi.mnemonic) or not DATA_INIT[0] <= a < DATA_INIT[1] or not img.readonly(b):
        return None
    import capstone
    mem = [x for x in oi.operands if x.type == capstone.x86.X86_OP_MEM]
    size = mem[0].size if mem else 0
    if size not in (4, 8):
        return None
    try:
        og = orig.read_va(a, size)
    except ValueError:
        return None
    ng = img.read(b, size)
    if not ng or len(og) != size or og == ng:
        return None
    f = "<f" if size == 4 else "<d"
    sym, off = img.resolve(b)
    return ("FVAL", f"orig {a:#x} = {struct.unpack(f, og)[0]:.9g}; ours {b:#x} ({sym}+{off:#x}) = "
                    f"{struct.unpack(f, ng)[0]:.9g}")


def _keys_orig(a, orig):
    ks = {("A", a)}
    try:
        v = orig.read_va(a, 64)
    except ValueError:
        return ks
    return ks | _value_keys(v)


def _value_keys(v):
    """("V", first dword) unless zero, ("S", text up to the NUL) when it is at least 2 bytes."""
    ks = set()
    if v[:4] != b"\0\0\0\0":
        ks.add(("V", v[:4]))
    if b"\0" in v and v.index(b"\0") >= 2:
        ks.add(("S", v[:v.index(b"\0")]))
    return ks


def _keys_ours(b, img):
    ks = set()
    sym, off = img.resolve(b)
    name = ident(sym) if sym else None
    exp = expected_addresses()
    if name in exp:
        ks.add(("A", exp[name] + off))
    v = img.read(b, 64)
    if v:
        ks |= _value_keys(v)
    return ks


def _all_keys(insns, side, img_range, keyf):
    ks = set()
    for ins in insns:
        if ins.mnemonic == "call" or ins.mnemonic.startswith("j"):
            continue
        for x in harness_num().findall(f"{ins.mnemonic} {ins.op_str}"):
            v = int(x, 0)
            if img_range[0] <= v < img_range[1]:
                ks |= keyf(v)
    return ks


def harness_num():
    import harness
    return harness.NUM


def check_nonmatching(o, n, orig, img, orig_img, new_img):
    """[(conf, kind, game insn offset, game text, our text, detail)] for one NONMATCHING function. conf 'swap'
    (instead of hi/lo) when the game's object/value/string at this row is used elsewhere in our function and ours
    elsewhere in the game's: two loads exchanged by the scheduler, OR two constants exchanged in the source (0xE3F20's
    k*19/k*38 looks exactly like this), so swap rows are kept but listed last."""
    out, seen = [], set()
    gk = ok = None
    swapcand = {}       # game insn index -> destination operand, for keyed swaps on identical-register rows
    for va, vb, conf, kd, i, j in aligned_pairs(o, n, orig_img, new_img):
        if (va, vb) in seen:
            continue
        seen.add((va, vb))
        fs = check([(va, vb)], orig, img)
        if not fs and DATA_RANGE[0] <= va < DATA_RANGE[1] and not img.text[0] <= vb < img.text[1]:
            sym, _ = img.resolve(vb)
            if not (sym or "").startswith("__real@"):
                f = fval(o[i], va, vb, orig, img)
                fs = [f] if f else []
        if fs and any(k != "LIT" for k, _ in fs):
            if gk is None:
                gk = _all_keys(o, "o", DATA_RANGE, lambda v: _keys_orig(v, orig))
                ok = _all_keys(n, "n", (img.base, img.base + 0x1000000),
                               lambda v: set() if img.text[0] <= v < img.text[1] else _keys_ours(v, img))
            # identical registers (row kind ' '/'e'): the exchanged value lands in the same register as the game's,
            # so the data flow differs -- a source swap (0xE3F20), not a scheduler one; keep its confidence
            if _keys_orig(va, orig) & ok and _keys_ours(vb, img) & gk:
                if kd not in (" ", "e"):
                    conf = "swap"
                else:
                    swapcand[i] = o[i].op_str.split(",")[0]
        for k, t in fs:
            out.append((conf, k, o[i].address - o[0].address, f"{o[i].mnemonic} {o[i].op_str}",
                        f"{n[j].mnemonic} {n[j].op_str}", t, i))
    # two keyed-swap rows within 3 instructions that write the SAME destination (`movss xmm0,[A]; mulss xmm0,[B]`
    # against `movss xmm0,[B]; mulss xmm0,[A]`; `mov eax,[A]; add eax,[B]`) are a commutative operand order, not a
    # behaviour difference: swap. Different destinations (0xE3F20: xmm0 = k*19 and xmm7 = k*38 exchanged) stay.
    comm = {i for i in swapcand for i2 in swapcand if i2 != i and abs(i2 - i) <= 3 and swapcand[i2] == swapcand[i]}
    return [("swap" if f[6] in comm else f[0],) + f[1:6] for f in out]


def main_nonmatching(a):
    """--nonmatching: check_nonmatching over the "differs" functions of the selected TUs' last harness builds."""
    import harness
    from xbe import Xbe
    import repo_paths
    ledger = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    tus = ledger.get("files") or ledger
    orig = Xbe(repo_paths.orig("default.xbe"))
    orig_img = (orig.base, orig.base + orig.hdr["size_image"])
    starts = harness.original_function_starts()
    want = {int(v, 0) for v in a.va}
    rows, nfun, counts = [], 0, {}
    jobs = []
    if a.dir:       # one function of an arbitrary harness build (a variants.py build): --dir D --src TU --va VA
        jobs.append((a.src.replace("/", os.sep), a.dir, want))
    for rel, entry in sorted(tus.items()) if not a.dir else ():
        if not isinstance(entry, dict) or "results" not in entry:
            continue
        if not a.all and a.filters and not any(f in rel.replace("\\", "/") for f in a.filters):
            continue
        if not a.all and not a.filters and not want:
            continue
        bad = {int(k, 16) for k, v in entry["results"].items() if v == "differs"}
        if want:
            bad &= want
        if not bad:
            continue
        jobs.append((rel, os.path.join(ROOT, "build", "harness", "src__" + os.path.splitext(rel)[0].replace("\\", "__").replace("/", "__")), bad))
    for rel, outdir, bad in jobs:
        dll, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
        if not os.path.exists(dll) or not os.path.exists(mapf):
            continue
        img = Image(dll, mapf)
        try:
            _, targets = tu_targets(rel)
        except (SystemExit, Exception):  # noqa: BLE001
            continue
        syms = harness.map_symbols(mapf)
        new_starts = sorted(set(syms.values()))
        _, tva, text = harness.pe_text(dll)
        new_img = (img.base, img.base + 0x1000000)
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
            if not o or not n:
                continue
            nfun += 1
            for conf, k, off, t1, t2, det in check_nonmatching(o, n, orig, img, orig_img, new_img):
                counts[(k, conf)] = counts.get((k, conf), 0) + 1
                if k == "LIT" and not a.verbose:
                    continue
                if a.min_conf == "hi" and conf != "hi":
                    continue
                rows.append((va, rel, conf, k, off, t1, t2, det))
    out = a.out or os.path.join(ROOT, "build", "reports", "datacheck_nm.tsv")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w", encoding="utf-8") as fh:
        fh.write("va\ttu\tconf\tkind\toffset\tgame\tours\tdetail\n")
        for va, rel, conf, k, off, t1, t2, det in rows:
            fh.write(f"{va:#x}\t{rel}\t{conf}\t{k}\t+{off:#x}\t{t1}\t{t2}\t{det}\n")
    for va, rel, conf, k, off, t1, t2, det in rows:
        print(f"{va:#010x} {rel} [{conf}] {k} +{off:#x} {t1} | {t2}  ({det})")
    print(f"{nfun} NONMATCHING functions checked; {len({r[0] for r in rows})} flagged; findings by (kind, conf): "
          f"{dict(sorted(counts.items()))}; wrote {os.path.relpath(out, ROOT)}")
    return rows


_ADDRS = re.compile(r"orig (0x[0-9a-f]+).*= (0x[0-9a-f]+)\)?$")


def classify(rows):
    """esc578 --report: one class per finding row (va, tu, status, conf, kind, ...detail last).
    ORDER    a WRONG whose game address is one of OUR operands elsewhere in the same function and whose own address
             one of the GAME's: the same objects in another order -- in a MATCH, a commutative sum/product written in
             the wrong operand order (esc576: VC loads `a + b + c` as b, c, a); fix: reorder the operands
    WRONG    another object that the function never reads on the other side: a behaviour lead (or a stand-in
             global at the wrong address); read the source
    ALIGN    NONMATCHING only: the game's string / named global occurs in the TU's source, so the diff most likely
             paired the wrong rows (a RegisterFloat name list shifted by one) or the code sits in another function
    LOW      WRONG? (ours far into a symbol: maybe an unlisted static) or a lo-confidence NONMATCHING row
    INFO     STATIC / LIT: the same value at another address, no behaviour difference"""
    by_fn = {}
    for r in rows:
        m = _ADDRS.search(r[-1])
        if r[4] in ("WRONG", "WRONG?") and m:
            g, w = by_fn.setdefault(r[0], (set(), set()))
            g.add(int(m.group(1), 16))
            w.add(int(m.group(2), 16))
    out = []
    for r in rows:
        va, kind, conf, det = r[0], r[4], r[3], r[-1]
        m = _ADDRS.search(det)
        if kind in ("STATIC", "LIT"):
            cls = "INFO"
        elif kind in ("WRONG", "WRONG?") and m and va in by_fn and \
                int(m.group(1), 16) in by_fn[va][1] and int(m.group(2), 16) in by_fn[va][0]:
            cls = "ORDER"
        elif kind == "WRONG?" or conf in ("lo",):
            cls = "LOW"
        elif conf == "swap":
            cls = "ORDER?"
        elif r[2] != "MATCH" and in_source(r[1], kind, det):
            cls = "ALIGN"
        else:
            cls = "WRONG"
        out.append((cls,) + tuple(r))
    return out


_src_cache = {}
_GAMESTR = re.compile(r"orig 0x[0-9a-f]+ = b(['\"])(.*?)\1; ours")
_GAMENAME = re.compile(r"orig 0x[0-9a-f]+ \((\w+)\)")


def in_source(rel, kind, det):
    """NONMATCHING rows: the game's string / named global occurs in the TU's own source, so the row is most likely a
    mis-paired diff row (a list of RegisterFloat names shifted by one, a helper inlined elsewhere) -> ALIGN."""
    if rel not in _src_cache:
        try:
            _src_cache[rel] = open(os.path.join(ROOT, "src", rel), encoding="utf-8", errors="replace").read()
        except OSError:
            _src_cache[rel] = ""
    src = _src_cache[rel]
    if kind.startswith("WRONG"):
        a = _ADDRS.search(det)
        if a:       # the game's address in a `// 0x41A510` declaration comment of this TU (names may differ)
            v = int(a.group(1), 16)
            low = src.lower()
            if f"0x{v:x}" in low or f"0x{v:08x}" in low:
                return True
    m = _GAMESTR.search(det) if kind == "STR" else _GAMENAME.search(det) if kind.startswith("WRONG") else None
    if not m:
        return False
    key = m.group(m.lastindex)
    if kind == "STR":
        key = key.split("\\x00")[0]
        if len(key) < 4 or "\\" in key:
            return False
    return key in src


def main_report(a):
    """--report: MATCH and NONMATCHING findings of every TU's last harness build -> build/reports/datawrong.tsv."""
    import contextlib
    import io
    a.all, a.verbose = True, False
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        found = main_match(a)
        a.out = os.path.join(ROOT, "build", "reports", "datacheck_nm.tsv")
        nm = main_nonmatching(a)
    rows = []
    for va_s, f in sorted(found.items()):
        for k, t in f["findings"]:
            if k != "LIT":
                rows.append((int(va_s, 16), f["tu"], "MATCH", "", k, t))
    for va, rel, conf, k, off, t1, t2, det in nm:
        rows.append((va, rel, "differs", conf, k, f"+{off:#x} {t1} | {t2} :: {det}"))
    rows = classify(rows)
    order = {"ORDER": 0, "WRONG": 1, "ORDER?": 2, "ALIGN": 3, "LOW": 4, "INFO": 5}
    rows.sort(key=lambda r: (r[3] != "MATCH", order[r[0]], r[2], r[1]))
    out = a.report_out or os.path.join(ROOT, "build", "reports", "datawrong.tsv")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w", encoding="utf-8") as fh:
        fh.write("class\tva\ttu\tstatus\tconf\tkind\tdetail\n")
        for cls, va, rel, st, conf, k, det in rows:
            fh.write(f"{cls}\t{va:#x}\t{rel}\t{st}\t{conf}\t{k}\t{det}\n")
    summ = {}
    for cls, va, rel, st, *_ in rows:
        summ.setdefault((st, cls), set()).add(va)
    for (st, cls), vas in sorted(summ.items()):
        print(f"{st:8} {cls:7} {len(vas):4} functions")
    for cls, va, rel, st, conf, k, det in rows:
        if st == "MATCH" and cls != "INFO":
            print(f"{cls:6} {va:#010x} {rel}: {k} {det}")
    print(f"wrote {os.path.relpath(out, ROOT)}")


_sizes, _reverse = None, None


def sizes():
    """{global: sizeof} from build/map/sizeof_cache.json (mvplink's size probes); {} if absent."""
    global _sizes
    if _sizes is None:
        try:
            import mvplink
            _sizes = mvplink.known_sizes()
        except Exception:   # noqa: BLE001 - a bound only
            _sizes = {}
    return _sizes


def reverse():
    """{original va: identifier} of the known globals (the first name per address)."""
    global _reverse
    if _reverse is None:
        _reverse = {}
        for k, v in sorted(expected_addresses().items()):
            _reverse.setdefault(v, k)
    return _reverse


def tu_targets(rel):
    """(files, targets) of a src TU, as progress.py hands them to harness.py."""
    import harness
    import progress
    _, files = progress.tu_files(os.path.join(ROOT, "src", rel))
    return files, harness.find_targets(files)


def main():
    import harness
    from xbe import Xbe
    import repo_paths
    ap = argparse.ArgumentParser()
    ap.add_argument("filters", nargs="*")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--verbose", action="store_true", help="also print LIT findings")
    ap.add_argument("--json", help="write the findings here")
    ap.add_argument("--nonmatching", action="store_true", help="check NONMATCHING functions (esc308; see the doc)")
    ap.add_argument("--va", nargs="*", default=[], help="--nonmatching: only these function VAs")
    ap.add_argument("--min-conf", choices=("lo", "hi"), default="lo", help="--nonmatching: drop lo findings")
    ap.add_argument("--out", help="--nonmatching: the TSV (default build/reports/datacheck_nm.tsv)")
    ap.add_argument("--dir", help="--nonmatching: an arbitrary harness build dir (with --src TU.cpp and --va)")
    ap.add_argument("--src", help="--nonmatching --dir: the src file (rel to src/) whose targets to look up")
    ap.add_argument("--report", action="store_true",
                    help="(esc578) MATCH + NONMATCHING findings of every TU, classed ORDER/WRONG/ORDER?/LOW/INFO "
                         "-> build/reports/datawrong.tsv")
    ap.add_argument("--report-out", help="--report: the TSV (default build/reports/datawrong.tsv)")
    a = ap.parse_args()
    if a.report:
        return main_report(a)
    if a.nonmatching:
        return main_nonmatching(a)
    main_match(a)


def main_match(a):
    import harness
    from xbe import Xbe
    import repo_paths
    ledger = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    tus = ledger.get("files") or ledger
    orig = Xbe(repo_paths.orig("default.xbe"))
    orig_img = (orig.base, orig.base + orig.hdr["size_image"])
    starts = harness.original_function_starts()
    counts, found, nmatch = {}, {}, 0
    for rel, entry in sorted(tus.items()):
        if not isinstance(entry, dict) or "results" not in entry:
            continue
        if not a.all and not any(f in rel.replace("\\", "/") for f in a.filters):
            continue
        matched = {int(k, 16) for k, v in entry["results"].items() if v == "MATCH"}
        if not matched:
            continue
        outdir = os.path.join(ROOT, "build", "harness", "src__" + os.path.splitext(rel)[0].replace("\\", "__").replace("/", "__"))
        dll, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
        if not os.path.exists(dll) or not os.path.exists(mapf):
            continue
        img = Image(dll, mapf)
        try:
            _, targets = tu_targets(rel)
        except SystemExit:
            continue
        syms = harness.map_symbols(mapf)
        new_starts = sorted(set(syms.values()))
        _, tva, text = harness.pe_text(dll)
        new_img = (img.base, img.base + 0x1000000)
        for va_s, name in targets:
            va = int(va_s, 16)
            if va not in matched:
                continue
            cand = [s for s in syms if name in s]
            if len(cand) > 1 and name in syms:
                cand = [name]
            if len(cand) != 1:
                continue
            nmatch += 1
            sva = syms[cand[0]]
            o_end = next((f for f in starts if f > va), None)
            o = harness.func_insns(harness.orig_code(orig, va, o_end), va, o_end)
            n = harness.func_insns(text[sva - tva:], sva, next((v for v in new_starts if v > sva), None))
            pairs = []
            for x, y in zip(o, n):
                harness.same(harness.text(x, o[0].address, o[-1].address + o[-1].size),
                             harness.text(y, n[0].address, n[-1].address + n[-1].size), orig_img, new_img, pairs)
            fs = check(pairs, orig, img)
            for k, _ in fs:
                counts[k] = counts.get(k, 0) + 1
            shown = [f for f in fs if a.verbose or f[0] != "LIT"]
            if shown:
                found[f"{va:#010x}"] = dict(tu=rel, findings=fs)
                for k, t in shown:
                    print(f"{va:#010x} {rel}: {k} {t}")
    errs = {va for va, f in found.items() if any(k in ERRORS for k, _ in f["findings"])}
    print(f"{nmatch} harness MATCHes checked; {len(errs)} with a data-operand error (FLOAT/STR/WRONG); "
          f"findings by kind: {dict(sorted(counts.items()))}")
    if a.json:
        json.dump(found, open(a.json, "w"), indent=1)
    return found


if __name__ == "__main__":
    main()

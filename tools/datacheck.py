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
        self.secs, self.text = [], (0, 0)
        sh = pe + 24 + opt
        for i in range(nsec):
            name = d[sh + i * 40:sh + i * 40 + 8].rstrip(b"\0")
            vsz, va, rsz, raw = struct.unpack_from("<4I", d, sh + i * 40 + 8)
            self.secs.append((self.base + va, max(vsz, rsz), d[raw:raw + rsz]))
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
            other = reverse().get(a)
            sure = off == 0 or (size and off < size) or abs(a - want) <= 0x100 or other in img.names
            kind = "WRONG" if sure else "WRONG?"
            out.append((kind, f"orig {a:#x}{' (' + other + ')' if other else ''}; ours {name}+{off:#x} = {want:#x}"))
    return out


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
    a = ap.parse_args()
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


if __name__ == "__main__":
    main()

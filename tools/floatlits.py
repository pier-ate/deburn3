#!/usr/bin/env python3
"""floatlits.py - find float literals in src/ and include/ that the game cannot contain.

The game's float constants live in .rdata (the float pool 0x3B1684-0x3B2354 plus the odd named object) and are
emitted by the compiler from the exact single-precision value of each literal.  A literal whose exact f32 bits
occur nowhere in .rdata/.data, but whose neighbour does, is almost always wrong (esc204: 5/12, esc208: 1/65, 13/12):

  ROUNDED  a pool value within the literal's printed precision (or a few ULPs) of the literal: write the exact
           value (9 significant digits, or the rational: 1.0f/65.0f).  The report names the rational it recognises.
  FOLDED   a pool value 1-2 ULPs off a short decimal: the game folded an expression, e.g. -0.29999995 =
           1.0f - 1.3f, -0.99999994 = 0.3f - 1.3f.  Write the subtraction instead of the literal.

  python tools/floatlits.py                 # scan, write build/reports/floatlits.tsv, print a summary
  python tools/floatlits.py --ulps 8 --all-rdata   # wider net: any .rdata value, not only the float pool
  python tools/floatlits.py --degrad        # also list positive deg->rad multiplies (see below)
  python tools/floatlits.py ai/ hud/        # only files whose path contains one of the substrings

--degrad: the float pool holds only -pi/180 (0x3B1E7C); every positive degree-to-radian multiply in the game
reads the .rdata object 0x3A1248 (g_k3A1248, include/core/rdataconst.h).  A literal `0.017453292f` (or
`3.14159265f / 180.0f`) in the source is therefore wrong unless the game folded it too (check the disassembly,
e.g. cameratuning.cpp:985 `0.5f * 0.017453292f`).  For each such site the tool prints the enclosing
`// FUNCTION:` and the memory operand the original function actually uses, and lists per TU whether it already
uses g_k3A1248 (needs a non-/GL definition: harness/<tu>.rdata.nogl.cpp, esc203).

Suppress a deliberate literal with a `// floatlits-ok` comment on the line.
"""
import argparse
import csv
import math
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import constalias  # noqa: E402
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = repo_paths.ROOT
POOL_LO, POOL_HI = 0x3B1684, 0x3B2354
DEG2RAD_VA = 0x3A1248
DEG2RAD_BITS = 0x3C8EFA35            # 0.017453292f
DEG2RAD_NAME = "g_k3A1248"

LIT = re.compile(r"(?<![\w.])(\d+\.\d*(?:[eE][-+]?\d+)?|\.\d+)f\b")
PI180_EXPR = re.compile(r"(?:3\.14159\d*f?|M_PI|PI|k?Pi)\s*/\s*180(?:\.0*)?f?\b")
FUNC = re.compile(r"//\s*FUNCTION:\s*(0x[0-9a-fA-F]+)")
SRC_EXT = (".cpp", ".h", ".hpp", ".inl")


def f32(v):
    try:
        return struct.unpack("<f", struct.pack("<f", v))[0]
    except (OverflowError, struct.error):
        return float("inf")


def bits(v):
    return struct.unpack("<I", struct.pack("<f", v))[0]


def from_bits(u):
    return struct.unpack("<f", struct.pack("<I", u))[0]


def ulp_dist(a, b):
    """Distance in ULPs between two f32 bit patterns of the same sign (huge if signs differ)."""
    if (a ^ b) & 0x80000000:
        return 1 << 30
    return abs((a & 0x7FFFFFFF) - (b & 0x7FFFFFFF))


def sig_digits(s):
    mant = re.split(r"[eE]", s)[0].replace(".", "").lstrip("0")
    return max(1, len(mant.rstrip("0")) if mant.rstrip("0") else 1)


def rational_name(target_bits):
    """Name a simple expression whose f32 value is exactly target_bits, or ''."""
    t = from_bits(target_bits)
    sign = -1 if t < 0 else 1
    a = abs(t)
    if a == 0:
        return ""
    for q in range(1, 1001):
        p = round(a * q)
        if p and bits(f32(p / q)) == bits(a):
            return f"{'-' if sign < 0 else ''}{p}/{q}" if q > 1 else ""
    for k in range(1, 41):
        for q in range(1, 361):
            if bits(f32(k * math.pi / q)) == bits(a):
                s = "pi" if k == 1 else f"{k}pi"
                return f"{'-' if sign < 0 else ''}{s}" + (f"/{q}" if q > 1 else "")
    return ""


def folded_expr(v, target_bits):
    """Find a-b (or a+b) of short decimals whose f32 arithmetic gives exactly target_bits and is ~v."""
    for step, nd in ((0.1, 1), (0.01, 2)):
        n = int(20 / step)
        for i in range(-n, n + 1):
            a = round(i * step, nd)
            b = round(a - v, nd)
            if abs(b) > 20 or a == 0 or b == 0:
                continue
            if bits(f32(f32(a) - f32(b))) == target_bits:
                return f"{a!r}f - {b!r}f"
            if bits(f32(f32(a) + f32(-b))) == target_bits and b < 0:
                return f"{a!r}f + {-b!r}f"
    return ""


class Game:
    def __init__(self, all_rdata):
        x = Xbe(repo_paths.orig("default.xbe"))
        self.x = x
        rd = x.section(".rdata")
        rb = x.section_bytes(".rdata")
        self.allbits = {}
        self.pool = []
        for o in range(0, len(rb) - 3, 4):
            (u,) = struct.unpack_from("<I", rb, o)
            va = rd["va"] + o
            self.allbits.setdefault(u, va)
            if all_rdata or POOL_LO <= va < POOL_HI:
                if u & 0x7FFFFFFF:
                    self.pool.append((va, u))
        db = x.section_bytes(".data")
        dd = x.section(".data")["va"]
        for o in range(0, len(db) - 3, 4):
            (u,) = struct.unpack_from("<I", db, o)
            self.allbits.setdefault(u, dd + o)

    def has(self, b):
        return b in self.allbits or (b ^ 0x80000000) in self.allbits


def iter_sources(filters):
    for top in ("src", "include"):
        for dp, dn, fn in os.walk(os.path.join(ROOT, top)):
            for f in sorted(fn):
                if f.endswith(SRC_EXT):
                    p = os.path.join(dp, f)
                    rel = os.path.relpath(p, ROOT).replace("\\", "/")
                    if not filters or any(s in rel for s in filters):
                        yield p, rel


def code_part(line, in_block):
    """Strip comments; returns (code, still_in_block_comment)."""
    out = []
    i = 0
    while i < len(line):
        if in_block:
            j = line.find("*/", i)
            if j < 0:
                return "".join(out), True
            i = j + 2
            in_block = False
            out.append(" ")
            continue
        if line.startswith("//", i):
            break
        if line.startswith("/*", i):
            in_block = True
            i += 2
            continue
        out.append(line[i])
        i += 1
    return "".join(out), in_block


def scan_rounded(game, filters, ulps):
    rows = []
    for p, rel in iter_sources(filters):
        in_block = False
        with open(p, encoding="utf-8", errors="replace") as fh:
            for ln, line in enumerate(fh, 1):
                code, in_block = code_part(line, in_block)
                if "floatlits-ok" in line:
                    continue
                for m in LIT.finditer(code):
                    s = m.group(1)
                    try:
                        v = float(s)
                    except ValueError:
                        continue
                    if v == 0 or not math.isfinite(f32(v)):
                        continue
                    b = bits(f32(v))
                    if game.has(b):
                        continue
                    digits = sig_digits(s)
                    cands = []
                    for va, u in game.pool:
                        pv = abs(from_bits(u))
                        if pv == 0 or u in (b, b ^ 0x80000000):
                            continue
                        d = ulp_dist(u & 0x7FFFFFFF, b)
                        rel_err = abs(pv - f32(v)) / f32(v)
                        by_digits = digits >= 4 and rel_err < 0.5 * 10 ** (1 - digits)
                        if d <= ulps or by_digits:
                            cands.append((d, va, u))
                    if not cands:
                        continue
                    cands.sort()
                    d, va, u = cands[0]
                    gv = from_bits(u)
                    sign_neg = u & 0x80000000
                    kind = "ROUNDED"
                    hint = rational_name(u) if kind == "ROUNDED" else ""
                    if d <= 2 and digits <= 3:
                        fe = folded_expr(float(("-" if sign_neg else "") + s), u)
                        if fe:
                            kind, hint = "FOLDED", fe
                    rows.append(dict(kind=kind, file=rel, line=ln, literal=s + "f", lit_bits=f"{b:#010x}",
                                     game_value=repr(gv), game_bits=f"{u:#010x}", va=f"{va:#x}", ulps=d,
                                     hint=hint, exact9=f"{gv:.9g}f"))
    return rows


def load_sizes():
    sizes = {}
    path = repo_paths.build_map("functions.csv")
    if os.path.exists(path):
        with open(path, newline="") as fh:
            for r in csv.DictReader(fh):
                sizes[int(r["va"], 16)] = int(r["size"])
    return sizes


def degrad_refs(game, sizes, va):
    """Memory operands >= 0x380000 (rdata) the game function at va reads that hold +-pi/180."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    text = game.x.section(".text")
    tb = game.x.section_bytes(".text")
    rd = game.x.section(".rdata")
    rb = game.x.section_bytes(".rdata")
    n = sizes.get(va, 0x400)
    code = tb[va - text["va"]: va - text["va"] + n]
    out = []
    for i in md.disasm(code, va):
        m = re.search(r"\[0x([0-9a-f]+)\]", i.op_str)
        if not m:
            continue
        a = int(m.group(1), 16)
        if rd["va"] <= a < rd["va"] + len(rb) - 3:
            (u,) = struct.unpack_from("<I", rb, a - rd["va"])
            if u & 0x7FFFFFFF == DEG2RAD_BITS & 0x7FFFFFFF:
                out.append(f"{i.address:#x}:[{a:#x}]{'(neg)' if u >> 31 else ''}")
    return out


def scan_degrad(game, filters):
    sizes = load_sizes()
    sites, uses = [], {}
    for p, rel in iter_sources(filters):
        if not rel.endswith(".cpp"):
            continue
        cur = None
        in_block = False
        with open(p, encoding="utf-8", errors="replace") as fh:
            for ln, line in enumerate(fh, 1):
                m = FUNC.search(line)
                if m:
                    cur = int(m.group(1), 16)
                code, in_block = code_part(line, in_block)
                if DEG2RAD_NAME in constalias.expand(code):
                    uses[rel] = uses.get(rel, 0) + 1
                if "floatlits-ok" in line:
                    continue
                hit = False
                for lm in LIT.finditer(code):
                    try:
                        v = float(lm.group(1))
                    except ValueError:
                        continue
                    pre = code[:lm.start()].rstrip()
                    if v > 0 and abs(v - math.pi / 180) / v < 1e-5 and not pre.endswith("-"):
                        hit = True
                if PI180_EXPR.search(code):
                    hit = True
                if hit:
                    refs = degrad_refs(game, sizes, cur) if cur else None
                    sites.append(dict(file=rel, line=ln, func=hex(cur) if cur else "?", refs=refs,
                                      text=code.strip()[:100]))
    return sites, uses


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("filters", nargs="*", help="only files whose repo path contains one of these substrings")
    ap.add_argument("--ulps", type=int, default=4, help="neighbour distance in ULPs (default 4)")
    ap.add_argument("--all-rdata", action="store_true", help="neighbours from all of .rdata, not just the float pool")
    ap.add_argument("--degrad", action="store_true", help="also list positive deg->rad multiplies (g_k3A1248)")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "floatlits.tsv"))
    a = ap.parse_args()

    game = Game(a.all_rdata)
    rows = scan_rounded(game, a.filters, a.ulps)
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    cols = ["kind", "file", "line", "literal", "lit_bits", "game_value", "game_bits", "va", "ulps", "hint", "exact9"]
    with open(a.out, "w", encoding="utf-8", newline="") as fh:
        w = csv.DictWriter(fh, fieldnames=cols, delimiter="\t")
        w.writeheader()
        w.writerows(rows)

    nfiles = len({r["file"] for r in rows})
    print(f"floatlits: {len(rows)} suspect literals in {nfiles} files "
          f"({sum(r['kind'] == 'ROUNDED' for r in rows)} ROUNDED, {sum(r['kind'] == 'FOLDED' for r in rows)} FOLDED) "
          f"-> {os.path.relpath(a.out, ROOT)}")
    for r in rows:
        extra = f"  = {r['hint']}" if r["hint"] else ""
        print(f"  {r['kind']:7} {r['file']}:{r['line']}: {r['literal']} ({r['lit_bits']}) -> game {r['game_value']} "
              f"@{r['va']} ({r['game_bits']}, {r['ulps']} ulp){extra}  use {r['exact9']}")

    if a.degrad:
        sites, uses = scan_degrad(game, a.filters)
        print(f"\ndegrad: {len(sites)} positive pi/180 sites in "
              f"{len({s['file'] for s in sites})} TUs (the game reads .rdata {DEG2RAD_VA:#x} = {DEG2RAD_NAME})")
        for s in sites:
            refs = "?" if s["refs"] is None else (", ".join(s["refs"]) or "no pi/180 operand (folded in the game?)")
            print(f"  {s['file']}:{s['line']} fn={s['func']} game={refs}\n      {s['text']}")
        site_files = {}
        for s in sites:
            site_files.setdefault(s["file"], []).append(s["line"])
        print("\nTUs with literal sites:")
        for f, lns in sorted(site_files.items()):
            print(f"  {f}: {len(lns)} site(s), uses {DEG2RAD_NAME}: {'yes' if f in uses else 'no'}")
        print("TUs already using " + DEG2RAD_NAME + ": " + (", ".join(sorted(uses)) or "none"))
    return 0


if __name__ == "__main__":
    sys.exit(main())

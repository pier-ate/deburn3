"""Folded / split harness callees and globals in NONMATCHING functions (esc330).

esc326 (0x74C60: three virtual Release stand-ins with no definition, so /FORCE:UNRESOLVED sent them all to the image
base) and esc328 (0x71000: two stand-ins with the same body `{ g_ssClob(); }`, merged by the linker's identical-COMDAT
folding) found the same hidden cost: two DIFFERENT game callees or globals map to ONE address in our harness DLL.
tools/harness.py masks image addresses and only insists on a 1:1 mapping (mapping_conflicts), and only prints the
conflict when every instruction already agrees, so in a near-miss it is invisible; harness.score still charges
SCORE_MAPPING per conflict, and the folded stand-in also changes the code around it (one callee where the game has
two: different register reuse, a CSE'd address, a shared call result).

For every NONMATCHING function (build/progress.json) this reads the last harness build progress.py left
(build/harness/src__*/case.dll + case.map; no compile), aligns the game's and our instructions exactly as
harness.score does (the weighted Levenshtein traceback; difflib over mnemonics for functions over 4M cells), and
collects the (game, ours) image-address pairs of the aligned zero-cost rows (the pairs the score's mapping check
sees). Then, per function and separately for call/jmp targets (CALL) and data operands (DATA):

  FOLD   two or more distinct game addresses -> one of our addresses. `unres` = ours lies in the /FORCE:UNRESOLVED
         range (the image base .. +0x1000: a symbol with no definition: give it one); `icf` = our map lists two or
         more symbols at that address (identical bodies folded: give each stand-in a distinct body); else `-` (one
         of our symbols really is used for two game objects: a wrong callee/global in the source or stand-in).
  SPLIT  one game address -> two or more of ours (two stand-ins / globals where the game has one; an original
         vtable reused for several classes is the game's own ICF fold and is skipped, as in mapping_conflicts).

Each side is named: the game side from config/symbols.csv (data: nearest preceding symbol + offset), ours from the
map (every symbol at that address). `other` = aligned rows that differ beyond registers/stack slots (indel,
mnemonic, operand); rows are sorted so functions whose fold/split is the only non-register difference come first
(other == 0: the fix is the stand-in alone), then by score.

usage: python tools/foldaudit.py [--tu SUBSTR ..] [--va 0x.. ..] [--kind FOLD|SPLIT] [--top N] [-v]
writes build/reports/foldaudit.tsv
"""
import argparse
import ast
import bisect
import collections
import json
import os
import sys
from difflib import SequenceMatcher

sys.path.insert(0, os.path.dirname(__file__))
import datacheck  # noqa: E402
import fieldcheck  # noqa: E402
import harness  # noqa: E402
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = harness.ROOT
OKK = (" ", "e", "r", "s")
CELLS = 600_000      # Levenshtein table size above which difflib aligns instead (keeps a tree-wide run near 30 s)


def load_symbols():
    p = os.path.join(ROOT, "config", "symbols.csv")
    out = {}
    for line in open(p, encoding="utf-8", errors="replace").read().splitlines()[1:]:
        f = line.split(",")
        if len(f) > 2 and f[0].startswith("0x"):
            try:
                out.setdefault(int(f[0], 16), f[1])
            except ValueError:
                pass
    return out


class Namer:
    def __init__(self, table, maxoff):
        self.addrs = sorted(table)
        self.table = table
        self.maxoff = maxoff

    def name(self, a):
        if a in self.table:
            v = self.table[a]
            return " = ".join(v) if isinstance(v, list) else v
        i = bisect.bisect_right(self.addrs, a) - 1
        if i >= 0 and a - self.addrs[i] <= self.maxoff:
            b = self.addrs[i]
            v = self.table[b]
            v = v[0] if isinstance(v, list) else v
            return f"{v}+{a - b:#x}"
        return "?"


def our_names(mapf):
    by = collections.defaultdict(list)
    for name, a in harness.map_symbols(mapf).items():
        if name != "___ImageBase":
            by[a].append(name)
    return dict(by)


def align_pairs(o, n, orig_img, new_img):
    """[(game addr, our addr, 'CALL'|'DATA')] over the aligned zero-cost rows, the alignment's row kinds, and
    harness.score's distance. Same traceback as harness.score (difflib when the table would be too large)."""
    o_lo, o_hi = o[0].address, o[-1].address + o[-1].size
    n_lo, n_hi = n[0].address, n[-1].address + n[-1].size
    a = [harness.text(i, o_lo, o_hi) for i in o]
    b = [harness.text(i, n_lo, n_hi) for i in n]
    steps = []                       # (i or None, j or None)
    na, nb = len(a), len(b)
    if na * nb <= CELLS:
        S_OP, S_MN, S_ID = harness.SCORE_OPERAND, harness.SCORE_MNEMONIC, harness.SCORE_INDEL
        cache = {}

        def sub(i, j):
            k = (a[i], b[j], o[i].size, n[j].size, o[i].mnemonic, n[j].mnemonic)
            c = cache.get(k)
            if c is None:
                if o[i].mnemonic != n[j].mnemonic or o[i].size != n[j].size:
                    c = S_MN
                elif harness.same(a[i], b[j], orig_img, new_img, []):
                    c = 0
                else:
                    c = S_OP
                cache[k] = c
            return c

        d = [[0] * (nb + 1) for _ in range(na + 1)]
        for i in range(1, na + 1):
            d[i][0] = i * S_ID
        for j in range(1, nb + 1):
            d[0][j] = j * S_ID
        for i in range(1, na + 1):
            di, dp = d[i], d[i - 1]
            for j in range(1, nb + 1):
                v = dp[j - 1] + sub(i - 1, j - 1)
                u = dp[j] + S_ID
                if u < v:
                    v = u
                u = di[j - 1] + S_ID
                if u < v:
                    v = u
                di[j] = v
        i, j = na, nb
        while i and j:
            c = sub(i - 1, j - 1)
            if d[i][j] == d[i - 1][j - 1] + c:
                steps.append((i - 1, j - 1))
                i, j = i - 1, j - 1
            elif d[i][j] == d[i - 1][j] + S_ID:
                steps.append((i - 1, None))
                i -= 1
            else:
                steps.append((None, j - 1))
                j -= 1
        steps += [(k, None) for k in range(i - 1, -1, -1)] + [(None, k) for k in range(j - 1, -1, -1)]
        steps.reverse()
        dist = d[na][nb]
    else:
        sm = SequenceMatcher(None, [x.mnemonic for x in o], [x.mnemonic for x in n], autojunk=False)
        for op, a0, a1, b0, b1 in sm.get_opcodes():
            if op == "equal":
                steps += list(zip(range(a0, a1), range(b0, b1)))
            else:
                for k in range(max(a1 - a0, b1 - b0)):
                    steps.append((a0 + k if a0 + k < a1 else None, b0 + k if b0 + k < b1 else None))
        dist = None
    pairs, other = [], 0
    for i, j in steps:
        if i is None or j is None:
            other += 1
            continue
        if o[i].mnemonic != n[j].mnemonic or o[i].size != n[j].size:
            other += 1
            continue
        k = harness._kind(a[i], b[j], o[i].size, n[j].size, orig_img, new_img)
        if k not in OKK:
            other += 1
        if k in (" ", "e"):
            pp = []
            harness.same(a[i], b[j], orig_img, new_img, pp)
            tag = "CALL" if (o[i].mnemonic == "call" or o[i].mnemonic.startswith("j")) and "ext" in a[i] else "DATA"
            pairs += [(x, y, tag, o[i].address - o_lo) for x, y in pp]
    if dist is not None:          # harness.score's value: plus SCORE_MAPPING per mapping conflict
        dist += harness.SCORE_MAPPING * len(set(harness.mapping_conflicts([(x, y) for x, y, _, _ in pairs])[0]))
    return pairs, other, dist


def analyse(pairs, unres, ournames):
    """[(kind, cls, flag, game addrs, our addrs, rows)]"""
    fwd, back = collections.defaultdict(collections.Counter), collections.defaultdict(collections.Counter)
    for x, y, tag, _ in pairs:
        fwd[(tag, x)][y] += 1
        back[(tag, y)][x] += 1
    # conf: a fold whose game members each map ONLY to the folded address (and a split whose our members each map
    # only from the one game address) is `hi`; otherwise a member is also paired elsewhere, which in a heavily
    # different function is mostly the alignment pairing two different `call`s (they read alike once masked): `lo`.
    out = []
    for (tag, y), xs in back.items():
        if len(xs) > 1:
            flag = "unres" if unres[0] <= y < unres[1] else "icf" if len(ournames.get(y, ())) > 1 else "-"
            clean = sum(1 for x in xs if len(fwd[(tag, x)]) == 1)
            out.append(("FOLD", tag, flag, "hi" if clean >= 2 else "lo", sorted(xs), [y], sum(xs.values())))
    for (tag, x), ys in fwd.items():
        if len(ys) > 1 and x not in harness.VTABLES:
            if all(unres[0] <= y < unres[1] for y in ys):
                continue                     # field offsets of one unresolved global: not a split
            clean = sum(1 for y in ys if len(back[(tag, y)]) == 1)
            out.append(("SPLIT", tag, "-", "hi" if clean >= 2 else "lo", [x], sorted(ys), sum(ys.values())))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tu", nargs="*", default=[])
    ap.add_argument("--va", nargs="*", default=[])
    ap.add_argument("--kind", choices=("FOLD", "SPLIT"))
    ap.add_argument("--top", type=int, default=40)
    ap.add_argument("--min-conf", choices=("lo", "hi"), default="lo")
    ap.add_argument("-v", "--verbose", action="store_true")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "foldaudit.tsv"))
    a = ap.parse_args()
    want = {int(v, 0) for v in a.va}
    ledger = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    tus = ledger.get("files") or ledger
    orig = Xbe(repo_paths.orig("default.xbe"))
    orig_img = (orig.base, orig.base + orig.hdr["size_image"])
    starts = harness.original_function_starts()
    gname = Namer(load_symbols(), 0x4000)
    rows, nfun = [], 0
    for rel, entry in sorted(tus.items()):
        if not isinstance(entry, dict) or "results" not in entry:
            continue
        if a.tu and not any(f in rel.replace("\\", "/") for f in a.tu):
            continue
        res = entry["results"]
        if isinstance(res, str):
            res = ast.literal_eval(res)
        bad = {int(k, 16) for k, v in res.items() if v not in ("MATCH", "symbol not found")}
        if want:
            bad &= want
        if not bad:
            continue
        outdir = os.path.join(ROOT, "build", "harness",
                              "src__" + os.path.splitext(rel)[0].replace("\\", "__").replace("/", "__"))
        dll, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
        if not (os.path.exists(dll) and os.path.exists(mapf)):
            continue
        try:
            _, targets = datacheck.tu_targets(rel.replace("/", os.sep))
        except (SystemExit, Exception):  # noqa: BLE001
            continue
        syms = harness.map_symbols(mapf)
        new_starts = sorted(set(syms.values()))
        base, tva, text = harness.pe_text(dll)
        new_img = (base, base + 0x1000000)
        unres = (base, base + 0x1000)
        names = our_names(mapf)
        oname = Namer(names, 0x4000)
        for va_s, name in targets:
            va = int(va_s, 16)
            if va not in bad:
                continue
            sva = fieldcheck.resolve_symbol(name, syms)
            if sva is None:
                continue
            o, n = fieldcheck.function_pair(orig, va, starts, text, tva, syms, new_starts, sva)
            if not o or not n:
                continue
            nfun += 1
            pairs, other, dist = align_pairs(o, n, orig_img, new_img)
            for kind, tag, flag, conf, xs, ys, cnt in analyse(pairs, unres, names):
                if (a.kind and kind != a.kind) or (a.min_conf == "hi" and conf != "hi"):
                    continue
                offs = sorted({off for x, y, t, off in pairs if t == tag and x in xs and y in ys})
                ourname = lambda y: ("<unresolved+%#x>" % (y - base)) if unres[0] <= y < unres[1] else oname.name(y)
                rows.append(dict(va=va, tu=rel, score=dist, other=other, nins=len(o), kind=kind, cls=tag, flag=flag,
                                 conf=conf, game=" | ".join(f"{x:#x} {gname.name(x)}" for x in xs),
                                 ours=" | ".join(f"{y:#x} {ourname(y)}" for y in ys),
                                 offs=" ".join(f"+{x:#x}" for x in offs[:8]), cnt=cnt))
    rows.sort(key=lambda r: (r["other"] > 0, r["conf"] != "hi", r["other"],
                             r["score"] if r["score"] is not None else 1 << 30, r["va"]))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as fh:
        fh.write("va\ttu\tscore\tother\tconf\tkind\tclass\tflag\tgame\tours\trows\toffsets\n")
        for r in rows:
            fh.write(f"{r['va']:#x}\t{r['tu']}\t{r['score']}\t{r['other']}\t{r['conf']}\t{r['kind']}\t{r['cls']}\t"
                     f"{r['flag']}\t{r['game']}\t{r['ours']}\t{r['cnt']}\t{r['offs']}\n")
    c = collections.Counter((r["kind"], r["cls"], r["flag"], r["conf"]) for r in rows)
    print(f"{nfun} NONMATCHING functions checked; {len(rows)} findings in {len({r['va'] for r in rows})} functions: "
          + ", ".join(f"{'/'.join(k)} {v}" for k, v in sorted(c.items()))
          + f"; {len({r['va'] for r in rows if r['other'] == 0})} functions with other == 0; "
            f"wrote {os.path.relpath(a.out, ROOT)}")
    for r in rows[:None if a.verbose else a.top]:
        print(f"{r['va']:#010x} {r['tu']} score={r['score']} other={r['other']} {r['conf']} {r['kind']} {r['cls']} "
              f"{r['flag']}: {r['game']}  ->  {r['ours']}")


if __name__ == "__main__":
    main()

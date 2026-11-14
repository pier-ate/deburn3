"""(esc662) Compare operand roles and `rep movs` set-up order, game vs our last harness build (esc660's two levers).

  cmp:  the game has `cmp [mem], reg` (the right operand loaded, the left in memory) where ours has
        `cmp reg, [mem]` on the same memory operand (registers masked) -> class MR (the esc660 lever: copy the
        right operand as a 4-byte aggregate / memcpy it into a local), or the reverse -> class RM (ours has an
        unforwarded temporary the game lacks: drop a struct copy, or swap the operands of the compare).
  movs: a `rep movsd` with the same count whose `mov ecx, N` sits before the last ESI set-up in the game and
        after it in ours -> class CS (write memcpy: count, source, destination), or the reverse -> class SC
        (write a struct assignment: source, count, destination).

--loose adds the weaker classes: MR?/RM? (only the totals of the two forms disagree), RR (the game has more
`cmp reg, reg` and ours more register-memory compares: the game loaded both sides, one of them is a struct copy
or an aggregate temporary, 0x2AF10), MR+/MR- (the game has / lacks `cmp [mem], reg` forms; mostly zero-register
and spill differences, weak). --show prints each unpaired compare of either side with context.

Alignment-free: operands are compared as multisets per function, so a row is a lead, not a diff. Reads
build/progress.json and the harness builds in build/harness/ (no compile, ~1 min tree-wide).

  python tools/cmpform.py [--tu S ..] [--va 0x.. ..] [--all] [--loose] [--out F]

-> build/reports/cmpform.tsv: class, n sites, va, tu, status, sites (masked memory operand or the count).
Skips build/lowprio_tus.txt TUs unless --all. ltcg-matching.md "esc660", "esc662".
"""
import argparse
import json
import os
import re
import sys
from collections import Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
REGS = ('eax', 'ebx', 'ecx', 'edx', 'esi', 'edi', 'ebp')
_ABS = re.compile(r'\[0x[0-9a-f]+\]')
_REG = re.compile(r'\b(eax|ebx|ecx|edx|esi|edi|ebp)\b')
_STK = re.compile(r'\[(esp|ebp)\b[^\]]*\]')
LOOKBACK = 10


def norm_mem(op):
    """Mask a memory operand: size prefix dropped, absolute addresses -> [abs], stack slots -> [stk], registers
    -> r (the displacement and scale stay)."""
    op = op.replace('dword ptr ', '').replace('word ptr ', 'w ').replace('byte ptr ', 'b ')
    if _ABS.search(op):
        return _ABS.sub('[abs]', op)
    if _STK.search(op):
        return _STK.sub('[stk]', op)
    return _REG.sub('r', op)


def scan_cmp(insns):
    """(mr, rm): Counters of masked memory operands of `cmp [mem], reg` and `cmp reg, [mem]`."""
    mr, rm = Counter(), Counter()
    for ins in insns:
        if ins.mnemonic != 'cmp':
            continue
        ops = ins.op_str.split(', ')
        if len(ops) != 2:
            continue
        if '[' in ops[0] and ops[1] in REGS:
            mr[norm_mem(ops[0])] += 1
        elif ops[0] in REGS and '[' in ops[1]:
            rm[norm_mem(ops[1])] += 1
    return mr, rm


def count_rr(insns):
    """Number of `cmp reg, reg` (32-bit registers)."""
    n = 0
    for ins in insns:
        ops = ins.op_str.split(', ')
        if ins.mnemonic == 'cmp' and len(ops) == 2 and ops[0] in REGS and ops[1] in REGS:
            n += 1
    return n


def scan_movs(insns):
    """Counter of (count, order) per `rep movsd` whose count is a constant: order 'CS' = `mov ecx, N` before the
    last write of ESI, 'SC' = after it. Sites without both in the LOOKBACK window are skipped."""
    out = Counter()
    for k, ins in enumerate(insns):
        if not (ins.mnemonic.startswith('rep') and 'movsd' in ins.mnemonic):
            continue
        cnt = src = None
        count = None
        for j in range(k - 1, max(-1, k - 1 - LOOKBACK), -1):
            p = insns[j]
            if p.mnemonic.startswith(('j', 'call', 'ret', 'rep')):
                break
            ops = p.op_str.split(', ')
            if len(ops) != 2:
                continue
            if cnt is None and p.mnemonic == 'mov' and ops[0] == 'ecx':
                if not re.fullmatch(r'(0x[0-9a-f]+|\d+)', ops[1]):
                    break
                cnt, count = j, int(ops[1], 0)
            elif src is None and ops[0] == 'esi' and p.mnemonic in ('mov', 'lea', 'add', 'sub'):
                src = j
            if cnt is not None and src is not None:
                break
        if cnt is not None and src is not None:
            out[(count, 'CS' if cnt < src else 'SC')] += 1
    return out


def compare(o_insns, n_insns, loose=False):
    """Rows [(class, n, sites)] for one function (game instructions, ours). loose: also MR?/RM? rows where only
    the totals disagree (the game has more `cmp [mem], reg` and ours more `cmp reg, [mem]`, operands differ)."""
    rows = []
    gmr, grm = scan_cmp(o_insns)
    nmr, nrm = scan_cmp(n_insns)
    for cls, a_g, a_n, b_g, b_n in (('MR', gmr, nmr, grm, nrm), ('RM', grm, nrm, gmr, nmr)):
        sites = []
        for m in a_g:
            n = min(a_g[m] - a_n.get(m, 0), b_n.get(m, 0) - b_g.get(m, 0))
            if n > 0:
                sites += [m] * n
        if sites:
            rows.append((cls, len(sites), sorted(sites)))
        elif loose:
            # the operand differs too (another base register class, a stack slot): totals only
            n = min(sum(a_g.values()) - sum(a_n.values()), sum(b_n.values()) - sum(b_g.values()))
            if n > 0:
                gone = sorted((a_g - a_n).elements())
                rows.append((cls + '?', n, ['game:'] + gone + ['ours:'] + sorted((b_n - b_g).elements())))
    if loose and not rows:
        # the weakest lead: the game has `cmp [mem], reg` forms ours lacks altogether (ours loads both sides,
        # compares against a constant, or folds the test away) -> MR+; the reverse -> MR-
        d = sum(gmr.values()) - sum(nmr.values())
        if d:
            a, b = (gmr - nmr, 'MR+') if d > 0 else (nmr - gmr, 'MR-')
            rows.append((b, abs(d), sorted(a.elements())))
    if loose:
        # (esc662) both operands loaded in the game (`mov r1,[a]; mov r2,[b]; cmp r1,r2`) where ours compares a
        # register with memory: one side is an aggregate copy / a struct local (0x2AF10: `CSnapRacer id = ..`)
        d = min(count_rr(o_insns) - count_rr(n_insns),
                sum(nmr.values()) + sum(nrm.values()) - sum(gmr.values()) - sum(grm.values()))
        if d > 0:
            rows.append(('RR', d, sorted(((nmr + nrm) - (gmr + grm)).elements())))
    g, n = scan_movs(o_insns), scan_movs(n_insns)
    for cls, other in (('CS', 'SC'), ('SC', 'CS')):
        sites = []
        for (count, order), c in g.items():
            if order != cls:
                continue
            k = min(c - n.get((count, cls), 0), n.get((count, other), 0) - g.get((count, other), 0))
            if k > 0:
                sites += ['ecx=0x%x' % count] * k
        if sites:
            rows.append((cls, len(sites), sorted(sites)))
    return rows


def lowprio():
    p = os.path.join(ROOT, 'build', 'lowprio_tus.txt')
    if not os.path.exists(p):
        return set()
    with open(p) as f:
        return {ln.strip().replace('\\', '/') for ln in f if ln.strip()}


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--tu', nargs='*', default=[], help='only TUs whose src path contains one of these')
    ap.add_argument('--va', nargs='*', default=[], help='only these function VAs')
    ap.add_argument('--all', action='store_true', help='include build/lowprio_tus.txt TUs')
    ap.add_argument('--loose', action='store_true',
                    help='also MR?/RM? rows: only the totals of the two cmp forms disagree (operands differ)')
    ap.add_argument('--show', action='store_true',
                    help='print each unpaired cmp of both sides with 5 instructions of context')
    ap.add_argument('--out', default=os.path.join(ROOT, 'build', 'reports', 'cmpform.tsv'))
    args = ap.parse_args()

    import harness
    import datacheck
    import repo_paths
    from xbe import Xbe
    from fieldcheck import function_pair, resolve_symbol

    want_va = {int(v, 16) for v in args.va}
    skip = lowprio()
    ledger = json.load(open(os.path.join(ROOT, 'build', 'progress.json')))['files']
    orig = Xbe(repo_paths.orig('default.xbe'))
    starts = harness.original_function_starts()
    rows = []
    for rel, entry in sorted(ledger.items()):
        if not isinstance(entry, dict) or 'results' not in entry:
            continue
        relf = rel.replace('\\', '/')
        if args.tu and not any(t.replace('\\', '/') in relf for t in args.tu):
            continue
        low = 'src/' + relf in skip
        if low and not args.all:
            continue
        status = {int(k, 16): v for k, v in entry['results'].items()}
        bad = {k for k, v in status.items() if v not in ('MATCH', 'symbol not found')}
        if want_va:
            bad &= want_va
        if not bad:
            continue
        outdir = os.path.join(ROOT, 'build', 'harness', 'src__' + os.path.splitext(relf)[0].replace('/', '__'))
        dll, mapf = os.path.join(outdir, 'case.dll'), os.path.join(outdir, 'case.map')
        if not os.path.exists(dll):
            continue
        try:
            _, targets = datacheck.tu_targets(rel)
        except (SystemExit, Exception):  # noqa
            continue
        syms = harness.map_symbols(mapf)
        new_starts = sorted(set(syms.values()))
        _, tva, text = harness.pe_text(dll)
        for va_s, name in targets:
            va = int(va_s, 16)
            if va not in bad:
                continue
            sva = resolve_symbol(name, syms)
            if sva is None:
                continue
            o, n = function_pair(orig, va, starts, text, tva, syms, new_starts, sva)
            if not o or not n:
                continue
            if args.show:
                gmr, grm = scan_cmp(o)
                nmr, nrm = scan_cmp(n)
                for title, insns, extra, form in (('game', o, gmr - nmr, 0), ('ours', n, nrm - grm, 1),
                                                  ('ours', n, nmr - gmr, 0), ('game', o, grm - nrm, 1)):
                    for k, ins in enumerate(insns):
                        ops = ins.op_str.split(', ')
                        if ins.mnemonic != 'cmp' or len(ops) != 2 or '[' not in ops[form] \
                                or ops[1 - form] not in REGS or norm_mem(ops[form]) not in extra:
                            continue
                        print('-- 0x%x %s %s' % (va, title, 'cmp [mem], reg' if form == 0 else 'cmp reg, [mem]'))
                        for j in insns[max(0, k - 5):k + 3]:
                            print('   %s%6x  %s %s' % ('>' if j is ins else ' ', j.address, j.mnemonic, j.op_str))
            for cls, cnt, sites in compare(o, n, args.loose):
                rows.append((cls, cnt, '0x%x' % va, relf, 'low' if low else '', status.get(va, ''),
                             len(o), ' '.join(sites)))
    if not args.all:
        rows = [r for r in rows if not r[4]]
    order = {'MR': 0, 'CS': 1, 'SC': 2, 'MR?': 3, 'RM': 4, 'RM?': 5, 'MR+': 6, 'MR-': 7, 'RR': 2.5}
    rows.sort(key=lambda r: (order[r[0]], r[4], r[6], r[2]))
    os.makedirs(os.path.dirname(args.out), exist_ok=True)
    with open(args.out, 'w') as f:
        f.write('class\tn\tva\ttu\tlow\tstatus\tinsns\tsites\n')
        for r in rows:
            f.write('\t'.join(map(str, r)) + '\n')
    for r in rows:
        print(*r[:7], r[7][:70])
    print(len(rows), 'rows ->', os.path.relpath(args.out, ROOT), dict(Counter(r[0] for r in rows)))


if __name__ == '__main__':
    main()

"""(esc592/esc594) Commutative float ops whose register/memory operand roles differ, game vs our last harness build.

When one operand of a float add/multiply already lives in an XMM register (a hoisted loop constant, a value used
again later), VC either loads the other operand and adds the register, or copies the register and adds the memory
operand. Both are two instructions; the choice follows the source operand order (reversed, esc578/esc592).

  G form (game-like): `movss xA, [mem]` then, within 3 instructions, `addss|mulss xA, xB`
  O form (copy):      `movaps xA, xB`   then, within 3 instructions, `addss|mulss xA, [mem]`

A function where the game has more G and ours more O is a lead: write that sum/product's operands the other way
round (0xEB5E0 `k + g` 91 -> 72), or for `field += v` with v live afterwards read the field into a local first
(`float t = field; t += v; field = t;`, 0x1987A0 81 -> 68).

Reads build/progress.json and the harness builds in build/harness/ (no compile, ~1 min tree-wide). Column `sites`
lists memory operands (absolute addresses as [abs]) that are G in the game and O in ours: the source lines to swap.

  python tools/sumorder.py [--tu S ..] [--va 0x.. ..] [--all] [--out F]

--mem (esc596): both operands in memory, `movss xA,[P]; mulss|addss xA,[Q]` in the game where ours has [Q] then
[P] -> build/reports/sumorder_mem.tsv (43 functions on 2026-11-07). Source operand order alone often does not move
these (VC canonicalises): try the operand swap first (0x1C3750/0x1C3A80 6 -> MATCH), then a grid of declared-then-
assigned vs initialised CVec2 temporaries and operand orders with tryfn --variants, then the permuter (0x1C4030,
0x1C4510 MATCH; ltcg-matching.md "esc596").
"""
import argparse
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
OPS = ('addss', 'mulss')
WINDOW = 3
_ABS = re.compile(r'\[(?:dword ptr )?0x[0-9a-f]+\]')


def _norm_mem(op):
    op = op.replace('dword ptr ', '')
    return _ABS.sub('[abs]', op) if _ABS.search(op) else op


GP_OPS = ('add', 'imul', 'and', 'or', 'xor')
GP_REGS = ('eax', 'ebx', 'ecx', 'edx', 'esi', 'edi', 'ebp')


def _isreg(s, gp):
    return s in GP_REGS if gp else s.startswith('xmm')


def scan(insns, gp=False):
    """(g_sites, o_sites): memory operands of every G-form and O-form pair in an instruction list (objects with
    .mnemonic and .op_str, capstone style). gp=True: the integer form (`mov r,[m]; add r,r2` vs `mov r,r2;
    add r,[m]`, also imul/and/or/xor)."""
    load, copy, ops_ok = ('mov', 'mov', GP_OPS) if gp else ('movss', 'movaps', OPS)
    g, o = [], []
    for k, ins in enumerate(insns):
        ops = ins.op_str.split(', ')
        if len(ops) != 2 or not _isreg(ops[0], gp):
            continue
        if ins.mnemonic == load and '[' in ops[1]:
            want, mem = (lambda p: _isreg(p[1], gp)), ops[1]
        elif ins.mnemonic == copy and _isreg(ops[1], gp):
            want, mem = (lambda p: '[' in p[1]), None
        else:
            continue
        a = ops[0]
        for j in insns[k + 1:k + 1 + WINDOW]:
            p = j.op_str.split(', ')
            if j.mnemonic in ops_ok and len(p) == 2 and p[0] == a and want(p):
                (g if mem else o).append(_norm_mem(mem if mem else p[1]))
                break
            if a in j.op_str:
                break
    return g, o


def scan_mem(insns):
    """(esc596) Ordered (first, second) memory-operand pairs of `movss xA, [P]` followed within WINDOW by
    `addss|mulss xA, [Q]` (both operands in memory)."""
    out = []
    for k, ins in enumerate(insns):
        ops = ins.op_str.split(', ')
        if ins.mnemonic != 'movss' or len(ops) != 2 or not ops[0].startswith('xmm') or '[' not in ops[1]:
            continue
        a = ops[0]
        for j in insns[k + 1:k + 1 + WINDOW]:
            p = j.op_str.split(', ')
            if j.mnemonic in OPS and len(p) == 2 and p[0] == a and '[' in p[1]:
                out.append((_norm_mem(ops[1]), _norm_mem(p[1])))
                break
            if a in j.op_str:
                break
    return out


def compare_mem(o_insns, n_insns):
    """(esc596) Row fields (n, game pairs, our pairs, sites) when game pairs appear reversed in ours: the source
    operands of that product/sum are written the other way round (0x1C3750 `xf->scale * out.size`, 6 -> MATCH)."""
    from collections import Counter
    g, n = Counter(scan_mem(o_insns)), Counter(scan_mem(n_insns))
    sites = []
    for (p, q), c in g.items():
        if p == q:
            continue
        miss = c - n.get((p, q), 0)
        rev = n.get((q, p), 0) - g.get((q, p), 0)
        if miss > 0 and rev > 0:
            sites.append('%s*%s' % (p, q))
    if not sites:
        return None
    return len(sites), sum(g.values()), sum(n.values()), 0, 0, sorted(sites)


def counts(insns, gp=False):
    g, o = scan(insns, gp)
    return len(g), len(o)


def compare(o_insns, n_insns, gp=False, loose=False):
    """Row fields for one function, or None when it is not a lead: (n, gameG, oursG, gameO, oursO, sites).
    loose: either direction alone (ours has more O, or the game more G) is enough; n is then the larger gap."""
    gg_s, go_s = scan(o_insns, gp)
    ng_s, no_s = scan(n_insns, gp)
    gg, go, ng, no = len(gg_s), len(go_s), len(ng_s), len(no_s)
    if loose:
        if not (no > go or gg > ng):
            return None
        return max(gg - ng, no - go), gg, ng, go, no, sorted(set(gg_s) & set(no_s))
    if not (gg > ng and no > go):
        return None
    sites = sorted(set(gg_s) & set(no_s))
    return min(gg - ng, no - go), gg, ng, go, no, sites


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
    ap.add_argument('--gp', action='store_true', help='integer form (mov/add|imul|and|or|xor) instead of SSE')
    ap.add_argument('--loose', action='store_true', help='one direction is enough (ours more O, or the game more G)')
    ap.add_argument('--mem', action='store_true',
                    help='(esc596) both operands in memory: game `movss x,[P]; mulss x,[Q]` vs ours [Q] then [P]')
    ap.add_argument('--out', default=None)
    args = ap.parse_args()
    if args.out is None:
        args.out = os.path.join(ROOT, 'build', 'reports', 'sumorder_mem.tsv' if args.mem else 'sumorder.tsv')

    import harness
    import datacheck
    import repo_paths
    from xbe import Xbe
    from fieldcheck import function_pair, resolve_symbol

    want_va = {int(v, 16) for v in args.va}
    skip = set() if args.all else lowprio()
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
        if 'src/' + relf in skip:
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
            r = compare_mem(o, n) if args.mem else compare(o, n, args.gp, args.loose)
            if r:
                rows.append((r[0], '0x%x' % va, relf, status.get(va, ''), *r[1:5], ' '.join(r[5])))
    rows.sort(key=lambda r: (-r[0], r[1]))
    os.makedirs(os.path.dirname(args.out), exist_ok=True)
    with open(args.out, 'w') as f:
        f.write('n\tva\ttu\tstatus\tgameG\toursG\tgameO\toursO\tsites\n')
        for r in rows:
            f.write('\t'.join(map(str, r)) + '\n')
    for r in rows[:80]:
        print(*r[:8], r[8][:80])
    print(len(rows), 'functions ->', os.path.relpath(args.out, ROOT))


if __name__ == '__main__':
    main()

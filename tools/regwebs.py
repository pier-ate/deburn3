"""(w16a) Callee-saved register webs of one function, game vs our last harness build.

    python tools/regwebs.py 0x123FD0 Func_123FD0 [build/harness/src__vehicle__playercarphysics | TU-substring]
    python tools/regwebs.py 0x123FD0                 # the game's side only
    options: --min-uses N (default 2)  --scratch (also EAX/ECX/EDX webs)  --rank (one line per web sorted by weight)
    python tools/regwebs.py --scan [MAXSCORE]        # pure home swaps among the near misses of build/reports/scores.tsv
                                                     # (same webs, other registers) -> build/reports/regwebs.tsv; ~1 min, no compile

A web = one value's stay in a register: from an instruction that writes the register without reading it
(`mov r,..`, `lea r,[..]`, `xor r,r`, `pop r`, movzx/movsx) to the last read before the next such write.
Columns: register, +offset of the definition, +offset of the last use, weight, uses split by loop depth
(`7+2L+1LL` = 7 outside loops, 2 at depth 1, 1 at depth 2; a loop = the span of a backward jump), the defining
instruction, and the most frequent `[reg+disp]` accesses (they identify the variable).

Why (docs/research/batches/w16a.md, ltcg-matching.md "w16a: register allocation order"): inside one basic
block VC 7.1 hands out ESI, EDI, EBX, EBP in that order to the values with the highest use count (definition
+1, stack parameter -1, ties to the value defined first).  So when the game keeps X in EDI and ours keeps it
in EBX, our X has too few counted uses or another value too many: compare the webs here, then move a use in
the SOURCE from one value to the other (a field read through the base pointer vs through the sub-object
pointer: 0x172FA0 15 -> 1).  Re-reads that CSE removes do not count.  Across blocks the weights are not a plain
sum (a block-local value outranks a longer-lived one with twice the uses), and the final code is only a proxy
for the IL counts: a read through `q = p + K` counts for q even when it is emitted as [p + K + d].
The printed weight (loop use = 8) is a sorting aid, not the compiler's number.
"""
import argparse
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dllcmp  # noqa: E402
import repo_paths  # noqa: E402

SUB = {'bl': 'ebx', 'bh': 'ebx', 'bx': 'ebx', 'si': 'esi', 'di': 'edi', 'bp': 'ebp',
       'al': 'eax', 'ah': 'eax', 'ax': 'eax', 'cl': 'ecx', 'ch': 'ecx', 'cx': 'ecx',
       'dl': 'edx', 'dh': 'edx', 'dx': 'edx'}
SAVED = ('esi', 'edi', 'ebx', 'ebp')
SCRATCH = ('eax', 'ecx', 'edx')
PURE_DEF = ('mov', 'lea', 'movzx', 'movsx', 'pop', 'cvttss2si', 'cvtss2si', 'movd')
LOOP_W = 8.0   # toy estimate (b2 T03-T08): one use in a loop outranks 4 plain uses, not 5 with the tie-break


def regs_in(text):
    out = []
    for m in re.finditer(r'\b(e[abcd]x|e[sd]i|ebp|[abcd][lhx]|[sd]i|bp)\b', text):
        out.append(SUB.get(m.group(1), m.group(1)))
    return out


def classify(mn, ops, reg):
    """-> (reads, writes_pure) of `reg` by one instruction."""
    parts = [p.strip() for p in ops.split(',')] if ops else []
    if not parts:
        return False, False
    dst, srcs = parts[0], parts[1:]
    in_dst = reg in regs_in(dst)
    dst_is_reg = in_dst and '[' not in dst
    in_src = any(reg in regs_in(s) for s in srcs)
    if mn in ('xor', 'sub', 'pxor') and dst_is_reg and len(srcs) == 1 and regs_in(srcs[0]) == regs_in(dst) \
            and '[' not in srcs[0]:
        return False, True
    if mn in PURE_DEF and dst_is_reg:
        return in_src, True
    if mn == 'imul' and dst_is_reg and len(srcs) == 2:
        return in_src, True
    if mn.startswith('set') and dst_is_reg:
        return False, False          # partial write: keeps the web
    return (in_dst or in_src), False


def webs(ins, regs):
    """list of dicts per web, in definition order."""
    base = ins[0].address
    loops = []
    for i in ins:
        if i.mnemonic.startswith('j') or i.mnemonic.startswith('loop'):
            try:
                t = int(i.op_str, 16)
            except ValueError:
                continue
            if t <= i.address:
                loops.append((t, i.address))
    out = []
    cur = {}
    for idx, i in enumerate(ins):
        depth = sum(1 for a, b in loops if a <= i.address <= b)
        for reg in regs:
            rd, wr = classify(i.mnemonic, i.op_str, reg)
            if i.mnemonic == 'push' and reg not in cur and reg in regs_in(i.op_str) and reg in SAVED \
                    and idx < 12:
                continue             # prologue save
            if rd:
                w = cur.get(reg)
                if w is None:
                    w = cur[reg] = dict(reg=reg, off=0, text='(entry)', uses=collections.Counter(), last=0,
                                        disp=collections.Counter(), idx=0)
                    out.append(w)
                w['uses'][depth] += 1
                w['last'] = i.address - base
                for m in re.finditer(r'\[%s(?: ([+-]) (0x[0-9a-f]+|\d+))?\]' % reg, i.op_str):
                    w['disp'][(m.group(1) or '+') + (m.group(2) or '0')] += 1
            if wr:
                if i.mnemonic == 'pop':
                    cur.pop(reg, None)
                    continue
                w = cur[reg] = dict(reg=reg, off=i.address - base, text='%s %s' % (i.mnemonic, i.op_str),
                                    uses=collections.Counter(), last=i.address - base,
                                    disp=collections.Counter(), idx=idx, ddepth=depth)
                out.append(w)
    for w in out:
        w['n'] = sum(w['uses'].values())
        w['weight'] = sum(n * LOOP_W ** d for d, n in w['uses'].items())
    return out


def fmt_uses(u):
    return '+'.join('%d%s' % (u[d], 'L' * d) for d in sorted(u)) or '0'


def table(ws, min_uses, rank):
    rows = []
    ws = [w for w in ws if w['n'] >= min_uses]
    if rank:
        ws = sorted(ws, key=lambda w: -w['weight'])
    for w in ws:
        top = ' '.join('%s:%d' % kv for kv in w['disp'].most_common(4))
        rows.append('%-4s +%04X..+%04X w=%-6g %-12s %-34s %s' % (
            w['reg'], w['off'], w['last'], w['weight'], fmt_uses(w['uses']), w['text'][:34], top))
    return rows


def find_build(arg):
    if arg is None:
        return None
    if os.path.isdir(arg) or os.path.isdir(os.path.join(repo_paths.ROOT, arg)) or ',' in arg:
        return arg
    d = os.path.join(repo_paths.ROOT, 'build', 'harness')
    c = [n for n in os.listdir(d) if arg.replace('/', '__') in n and
         os.path.exists(os.path.join(d, n, 'case.dll'))]
    c.sort(key=lambda n: -os.path.getmtime(os.path.join(d, n, 'case.dll')))
    if not c:
        raise SystemExit('no harness build matches %r' % arg)
    return os.path.join(d, c[0])


def scan(max_score, out_path):
    """--scan: NONMATCHING functions (build/reports/scores.tsv, score <= max_score) whose callee-saved webs sit
    in other registers than the game's although the web structure is the same (same number of webs, same
    defining mnemonics in order): the pure home swaps.  One row per function: the web pairs that differ
    (game reg/weight/def -> our reg/weight), flag P when a swapped web is a stack-parameter load."""
    import csv
    import callsiteaudit as ca
    import harness
    import tuscore
    rows = []
    by_tu = collections.defaultdict(list)
    for r in csv.DictReader(open(os.path.join(repo_paths.ROOT, 'build', 'reports', 'scores.tsv')), delimiter='\t'):
        if 0 < int(r['score']) <= max_score:
            by_tu[r['tu']].append((int(r['va'], 16), int(r['score'])))
    for tu, fns in sorted(by_tu.items()):
        try:
            dll, mapf = dllcmp.locate(tuscore.default_dir(tu))
            base, tva, text = harness.pe_text(dll)
            syms = harness.map_symbols(mapf)
            ann = {va: (deco, name) for va, deco, name, _ in ca.annotated(tu)}
        except Exception:
            continue
        sstarts = sorted(set(syms.values()))
        for va, score in fns:
            if va not in ann:
                continue
            c = tuscore.candidates(syms, *ann[va])
            if len(c) != 1:
                continue
            v = syms[c[0]]
            o = harness.func_insns(text[v - tva:], v, next((s for s in sstarts if s > v), None))
            g, _ = dllcmp.game_insns(va)
            gw = [w for w in webs(g, SAVED) if w['n'] >= 2 and w['reg'] != 'ebp']
            ow = [w for w in webs(o, SAVED) if w['n'] >= 2 and w['reg'] != 'ebp']
            if len(gw) != len(ow) or not gw:
                continue
            if any(a['text'].split()[0] != b['text'].split()[0] for a, b in zip(gw, ow)):
                continue
            diff = [(a, b) for a, b in zip(gw, ow) if a['reg'] != b['reg']]
            if not diff:
                continue
            par = any(re.search(r'\[(ebp|esp) \+', a['text']) for a, _ in diff)
            det = '; '.join('%s w=%g %s -> %s w=%g' % (a['reg'], a['weight'], a['text'][:28], b['reg'], b['weight'])
                            for a, b in diff[:4])
            rows.append((score, '0x%X' % va, tu, len(diff), 'P' if par else '-', ann[va][1], det))
    rows.sort()
    with open(out_path, 'w') as f:
        f.write('score\tva\ttu\tswapped_webs\tstack_param\tname\tdetail\n')
        for r in rows:
            f.write('\t'.join(str(x) for x in r) + '\n')
    for r in rows:
        print('%4d %-9s %-44s webs=%d %s %s' % r[:6])
        print('       ' + r[6])
    print('%d functions -> %s' % (len(rows), out_path))


def main():
    if '--scan' in sys.argv:
        i = sys.argv.index('--scan')
        n = int(sys.argv[i + 1]) if len(sys.argv) > i + 1 else 40
        return scan(n, os.path.join(repo_paths.ROOT, 'build', 'reports', 'regwebs.tsv'))
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('va')
    ap.add_argument('name', nargs='?')
    ap.add_argument('build', nargs='?')
    ap.add_argument('--min-uses', type=int, default=2)
    ap.add_argument('--scratch', action='store_true')
    ap.add_argument('--rank', action='store_true')
    a = ap.parse_args()
    va = int(a.va, 16)
    regs = SAVED + (SCRATCH if a.scratch else ())
    g, _ = dllcmp.game_insns(va)
    print('== game 0x%X (%d insns)' % (va, len(g)))
    print('\n'.join(table(webs(g, regs), a.min_uses, a.rank)))
    if a.name:
        b = find_build(a.build or a.name)
        o, _ = dllcmp.load(b, a.name)
        print('== ours %s (%d insns) %s' % (a.name, len(o), os.path.relpath(b, repo_paths.ROOT)))
        print('\n'.join(table(webs(o, regs), a.min_uses, a.rank)))


if __name__ == '__main__':
    main()

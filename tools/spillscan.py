"""Which plain game functions do their callers treat as clobber-all (a COMDAT / out-of-line inline copy)? (esc516)

The signature: an XMM value a caller SPILLS to a stack slot before the call and reloads after it (live across the
call, but not kept in a register the callee leaves free), while no call site keeps one in a free register. A plain
callee with free XMM registers would let LTCG keep the value in one of them (esc514 lab1 vs lab2). "0 of N callers
keep a value across" alone is NOT enough (esc516: SetupPanelEx, SetupBar, WStrCat looked like that and lost
MATCHes when made `extern inline`). Slots whose address is taken (lea) before the call are skipped (by-pointer
args / out params). Act on a row by making the function `extern inline` in its owning module (esc514) and re-scoring
its callers.

usage: python tools/spillscan.py [--min 3] [VA ...]   -> build/reports/spillscan.tsv
       (VAs given: report those callees whatever their counts)
"""
import collections
import csv
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import xmmclobber as X  # noqa: E402
import harness  # noqa: E402
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ESPM = re.compile(r'\[esp(?: \+ (0x[0-9a-f]+|\d+))?\]')


def espoff(op):
    m = ESPM.search(op)
    if not m:
        return None
    return int(m.group(1), 0) if m.group(1) else 0


def deltas(ins):
    """Bytes pushed below the entry esp before each instruction (simulated)."""
    d, out = 0, []
    for i in ins:
        out.append(d)
        m, o = i.mnemonic, i.op_str
        if m == 'push':
            d += 4
        elif m == 'pop':
            d -= 4
        elif m in ('sub', 'add') and o.startswith('esp, '):
            try:
                n = int(o[5:], 0)
            except ValueError:
                continue
            d += n if m == 'sub' else -n
    return out


def main(argv):
    mn = int(argv[argv.index('--min') + 1]) if '--min' in argv else 3
    want = {int(a, 16) for a in argv if re.fullmatch(r'(0x)?[0-9a-fA-F]{5,8}', a)}
    X.LIVE_REGS.update(('ecx', 'edx'))
    regs = set(X.XMM[1:]) | {'ecx', 'edx'}

    fsize = {}
    with open(repo_paths.build_map('functions.csv'), newline='') as f:
        for r in csv.DictReader(f):
            if r.get('section') == '.text':
                fsize[int(r['va'], 16)] = int(r['size'])
    orig = Xbe(repo_paths.orig('default.xbe'))
    gstarts = harness.original_function_starts()
    game = X.Side(lambda va, n: orig.read_va(va, n), gstarts, X.in_ltcg,
                  {va: va + sz for va, sz in fsize.items() if sz > 0})
    names = {}
    with open(os.path.join(ROOT, 'config', 'symbols.csv'), newline='') as f:
        for r in csv.reader(f):
            try:
                names[int(r[0], 16)] = r[1]
            except (ValueError, IndexError):
                pass

    spill, kept, sites = collections.Counter(), collections.Counter(), collections.Counter()
    examples = collections.defaultdict(list)
    for va in gstarts:
        if not X.in_ltcg(va):
            continue
        try:
            ins, lo, hi = game.insns(va)
        except Exception:
            continue
        if not any('xmm' in i.op_str for i in ins):
            continue
        dl = deltas(ins)
        for k, i in enumerate(ins):
            ct = X.call_target(i, lo, hi)
            if not ct or ct[0] != 'direct':
                continue
            t = ct[1]
            if not X.in_ltcg(t) or (want and t not in want):
                continue
            try:
                ws = game.wset(t)
            except Exception:
                continue
            free = regs - set(ws)
            if not (free & set(X.XMM)):
                continue
            sites[t] += 1
            if X.live_across(ins, k) & free:
                kept[t] += 1
            # XMM stores to stack slots before the call (frame slot = offset - push delta)
            stored, taken, npush = {}, set(), 0
            for j in range(max(0, k - 40), k):
                a = ins[j]
                if a.mnemonic in ('call', 'ret', 'jmp'):
                    stored.clear()
                    taken.clear()
                    npush = 0
                    continue
                if a.mnemonic == 'push':
                    npush += 1
                off = espoff(a.op_str)
                if off is None:
                    continue
                slot = off - dl[j]
                if a.mnemonic == 'lea':
                    taken.add(slot)
                elif a.mnemonic in ('movss', 'movaps', 'movups') and \
                        a.op_str.startswith(('dword ptr [esp', 'xmmword ptr [esp')):
                    stored[slot] = j
            if not stored:
                continue
            # after the call: XMM reloads of those slots (straight line)
            found = None
            for j in range(k + 1, min(len(ins), k + 41)):
                a = ins[j]
                if a.mnemonic in ('call', 'ret', 'jmp'):
                    break
                off = espoff(a.op_str)
                if off is None or 'xmm' not in a.op_str or '[' in a.op_str.split(',')[0]:
                    continue
                for pops in range(0, npush + 1):
                    slot = off - (dl[j] - 4 * pops)
                    if slot in stored and slot not in taken:
                        found = (ins[stored[slot]].address, a.address)
                        break
                if found:
                    break
            if found:
                spill[t] += 1
                if len(examples[t]) < 3:
                    examples[t].append('%06X:%06X>%06X' % (va, found[0], found[1]))

    os.makedirs(os.path.join(ROOT, 'build', 'reports'), exist_ok=True)
    path = os.path.join(ROOT, 'build', 'reports', 'spillscan.tsv')
    with open(path, 'w') as out:
        out.write('callee\tname\tsites\tkept\tspilled\texamples\n')
        for t in sorted(sites, key=lambda t: (-spill[t], kept[t])):
            if want or (spill[t] >= mn and kept[t] * 4 <= spill[t]):
                line = '%06X\t%s\t%d\t%d\t%d\t%s' % (t, names.get(t, '?'), sites[t], kept[t], spill[t],
                                                    ' '.join(examples[t]))
                out.write(line + '\n')
                print(line)
    print('->', path)


if __name__ == '__main__':
    main(sys.argv[1:])

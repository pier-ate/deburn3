"""Read-only callee audit (esc372, from esc370's WorldSectionAt finding).

Under /LTCG the compiler knows when a callee never writes memory: no store outside its own stack frame and only
read-only callees. A caller then keeps its memory loads (a member pointer, a global) live across the call and CSEs
a re-read after it with the read before it. esc370: the game's WorldSectionAt 0x1AD4A0 only reads; our harness
stand-in wrote a sink (g_clob), so the caller had to reload `m_matrix` after the call. With a read-only stand-in
0x10EFB0 went 15 -> MATCH.

For every NONMATCHING target (build/progress.json) whose last harness build exists (build/harness/src__*/case.dll +
case.map; no compile), this tool pairs the game caller's direct callees with ours exactly like xmmclobber.py (by
name, then leftovers by order) and decides for each side whether the callee WRITES memory, transitively:
  - a store whose memory operand is not stack-based (esp, a frame ebp after `mov ebp, esp`, or a register that
    holds a stack address from `lea r, [esp+k]` / `mov r, esp` in the straight-line scan) is a write; `push`,
    `call` return addresses and string ops into a stack register are not;
  - a direct call or tail jump into a writing callee is a write; an indirect call (`call reg`, `call [mem]`), a
    callee outside the game's LTCG regions (CRT, XAPI, RW, D3D: LTCG cannot see into them) or a recursion cycle
    is a write; on our side a call to a *.nogl.cpp function, a support.lib / crt_* object or anything outside
    the DLL's .text is a write (the compiler cannot see into those either).
Statuses:
  READONLY-WRITES  the game callee is read-only, our stand-in writes (the esc370 kind: give the stand-in a body
                   that only reads its params/globals and returns a value from them; keep the game's convention)
  WRITES-READONLY  the reverse: the game callee writes, ours is read-only (our caller may keep loads the game
                   reloads: add a store to a distinct sink or an opaque call)
  (pairs that agree are counted, not listed; --all lists them as SAME-RO / SAME-W)
Columns: status, tu, game callee va + name, our symbol, why the game side writes / why ours writes (first reason:
store@va, call-lib@va, indirect@va, callee@va), NONMATCHING callers paired (count, lowest score from
build/reports/scores.tsv, else blockscan.tsv), their VAs. Sorted by status, callers, best score.
Stand-in edits: measure every caller in the TU (harness.py --score all), keep only what helps (esc356 rule).

usage: python tools/rocallee.py [--tu SUBSTR ...] [--va 0x10EFB0 ...] [--callee 0x1AD4A0 ...] [--top 40] [--all]
Writes build/reports/rocallee.tsv. ~20 s tree-wide.
"""
import argparse
import csv
import json
import os
import re
import sys

import capstone

sys.path.insert(0, os.path.dirname(__file__))
import harness  # noqa: E402
import repo_paths  # noqa: E402
import xmmclobber as XC  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = harness.ROOT
X86 = capstone.x86
STRING = re.compile(r'(rep\w* )?(stos|movs)[bwdq]?$')


def store_base(ins):
    """Memory-destination base/index register names of a writing instruction, or None if it does not write
    memory. String ops report ('edi', None); push/call (stack) report None."""
    m = ins.mnemonic
    if m in ('push', 'call', 'pushal', 'pushfd', 'pushf', 'enter') or m.startswith('j'):
        return None
    if STRING.match(m):
        return ('edi', None) if 'stos' in m or 'movs' in m else None
    if m in ('cmp', 'test', 'lea', 'nop', 'prefetchnta', 'prefetcht0', 'prefetcht1', 'prefetcht2', 'ucomiss',
             'comiss', 'bt'):
        return None
    for op in ins.operands:
        if op.type == X86.X86_OP_MEM and (op.access & capstone.CS_AC_WRITE):
            b = ins.reg_name(op.mem.base) if op.mem.base else None
            x = ins.reg_name(op.mem.index) if op.mem.index else None
            return (b, x)
    return None


def first_write(ins_list, lo, hi):
    """(kind, va, target) of the first memory write found in a function's instructions, ignoring its calls'
    effects: kind 'store' or a call ('direct'/'tail'/'opaque' from xmmclobber.call_target). Returns the list of
    call events too: [(kind, target, va)], so the caller can recurse. Stores into the stack are skipped."""
    frame = any(i.mnemonic == 'mov' and i.op_str.replace(' ', '') == 'ebp,esp' for i in ins_list[:8])
    stackregs = {'esp'} | ({'ebp'} if frame else set())
    store, calls = None, []
    for i in ins_list:
        ct = XC.call_target(i, lo, hi)
        if ct is not None:
            calls.append((ct[0], ct[1], i.address))
            if ct[0] == 'direct':
                stackregs -= {'eax', 'ecx', 'edx'}
            continue
        sb = store_base(i)
        if sb is not None and store is None:
            if sb[0] not in stackregs:     # absolute (base None) or through a non-stack pointer register
                store = i.address
        # track registers holding a stack address (straight-line approximation)
        ops = i.operands
        if ops and ops[0].type == X86.X86_OP_REG and (ops[0].access & capstone.CS_AC_WRITE):
            d = i.reg_name(ops[0].reg)
            if d in ('esp',) or (d == 'ebp' and frame):
                continue
            src_stack = False
            if i.mnemonic == 'lea' and len(ops) == 2 and ops[1].type == X86.X86_OP_MEM and ops[1].mem.base:
                src_stack = i.reg_name(ops[1].mem.base) in stackregs and not ops[1].mem.index
            elif i.mnemonic == 'mov' and len(ops) == 2 and ops[1].type == X86.X86_OP_REG:
                src_stack = i.reg_name(ops[1].reg) in stackregs
            elif i.mnemonic in ('add', 'sub') and d in stackregs and len(ops) == 2 and ops[1].type == X86.X86_OP_IMM:
                src_stack = True
            if src_stack:
                stackregs.add(d)
            else:
                stackregs.discard(d)
    return store, calls


class RoSide(XC.Side):
    """xmmclobber.Side plus a transitive memory-write verdict: wr(va) -> None (read-only) or a reason string."""

    def __init__(self, *a, opaque=frozenset(), pure=frozenset(), **k):
        super().__init__(*a, **k)
        self.rmemo, self.rbusy, self.opaque, self.pure = {}, set(), opaque, pure

    def wr(self, va):
        if va in self.rmemo:
            return self.rmemo[va]
        if va in self.pure:
            return None
        if va in self.opaque:
            return 'opaque-fn@%#x' % va
        if not self.is_ltcg(va):
            return 'call-lib@%#x' % va
        if va in self.rbusy:
            return 'cycle@%#x' % va
        self.rbusy.add(va)
        ins, lo, hi = self.insns(va)
        why = None if ins else 'empty@%#x' % va
        if ins:
            store, calls = first_write(ins, lo, hi)
            if store is not None:
                why = 'store@%#x' % store
            else:
                for kind, t, at in calls:
                    if kind == 'opaque':
                        why = 'indirect@%#x' % at
                        break
                    sub = self.wr(t)
                    if sub is not None:
                        why = ('callee@%#x' % t) if sub.startswith(('store', 'callee', 'indirect')) else sub
                        break
        self.rbusy.discard(va)
        self.rmemo[va] = why
        return why


KEEP = ('ebx', 'esi', 'edi', 'ebp', None)
# Compiler-emitted CRT helpers (float->int, x87 intrinsics, 64-bit arithmetic): the compiler knows they write no
# memory, so a call to one does not make its caller a writer (0x244DF0 _ftol2, 0x2574B0 _CIacos ...).
PURE = re.compile(r'^_?(_CI\w+|_ftol\w*|_a(?:ll|ull)(?:mul|div|rem|shl|shr|dvrm)\w*)$')


def mem_reads(i):
    """Memory operands an instruction reads, as text keys, when their address survives a call (absolute, or based
    on a callee-saved register without index): the loads a read-only callee lets the caller keep."""
    out = []
    if i.mnemonic in ('lea', 'nop') or i.mnemonic.startswith('j'):
        return out
    for op in i.operands:
        if op.type == X86.X86_OP_MEM and (op.access & capstone.CS_AC_READ):
            b = i.reg_name(op.mem.base) if op.mem.base else None
            if b in KEEP and not op.mem.index and not (b == 'ebp' and op.mem.disp < 0):
                out.append('%s+%#x' % (b, op.mem.disp & 0xFFFFFFFF))
    return out


def reloads(ins, target, window=24):
    """Over every direct call to `target` in ins: memory operands read in the `window` instructions before the call
    and read again after it (up to the next call/ret, `window` instructions), skipping keys whose base register is
    written in between. The esc370 signature: ours reloads across a writing stand-in what the game keeps."""
    n = 0
    for k, i in enumerate(ins):
        if i.mnemonic != 'call' or not i.operands or i.operands[0].type != X86.X86_OP_IMM \
                or (i.operands[0].imm & 0xFFFFFFFF) != target:
            continue
        before = set()
        for j in ins[max(0, k - window):k]:
            before.update(mem_reads(j))
        dirty = set()
        for j in ins[k + 1:k + 1 + window]:
            if j.mnemonic in ('call', 'ret'):
                break
            for key in mem_reads(j):
                if key in before and key.split('+')[0] not in dirty:
                    n += 1
                    before.discard(key)
            try:
                _, w = j.regs_access()
                dirty |= {j.reg_name(x) for x in w}
            except capstone.CsError:
                pass
    return n


def load_scores():
    score = {}
    for name, key in (('scores.tsv', 'score'), ('blockscan.tsv', 'score')):
        p = os.path.join(ROOT, 'build', 'reports', name)
        if not os.path.exists(p):
            continue
        for r in csv.DictReader(open(p, newline=''), delimiter='\t'):
            try:
                score.setdefault(int(r['va'], 16), int(r[key]))
            except (ValueError, KeyError, TypeError):
                pass
    return score


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--tu', nargs='*', default=[])
    ap.add_argument('--va', nargs='*', default=[])
    ap.add_argument('--callee', nargs='*', default=[])
    ap.add_argument('--top', type=int, default=40)
    ap.add_argument('--all', action='store_true', help='also list pairs that agree (SAME-RO / SAME-W)')
    ap.add_argument('--out', default=os.path.join(ROOT, 'build', 'reports', 'rocallee.tsv'))
    a = ap.parse_args()
    want = {int(v, 0) for v in a.va}
    wcallee = {int(v, 0) for v in a.callee}

    import standinaudit as SA
    names = {}
    sf, _ = SA.symbols()
    names.update(sf)
    for va, (n, tu, _a) in SA.src_functions(set()).items():
        if n:
            names.setdefault(va, n)
    nogl = set()
    for p in SA.files('harness/**/*.nogl.cpp'):
        nogl |= {dd['name'].split('::')[-1] for dd in SA.iter_defs(p)}
    score = load_scores()
    fsize = {}
    with open(repo_paths.build_map('functions.csv'), newline='') as f:
        for r in csv.DictReader(f):
            if r.get('section') == '.text':
                fsize[int(r['va'], 16)] = int(r['size'])
    orig = Xbe(repo_paths.orig('default.xbe'))
    # Function ends from the vetted start list only: Ghidra's sizes in functions.csv can stop short (0x1C0680
    # UiListExtent: size 80 of 0x110, which hid its `mov [eax], ecx` out-pointer stores).
    game = RoSide(lambda va, n: orig.read_va(va, n), harness.original_function_starts(), XC.in_ltcg,
                  pure=frozenset(va for va, n in sf.items() if PURE.match(n)))

    ledger = json.load(open(os.path.join(ROOT, 'build', 'progress.json')))
    tus = ledger.get('files') or ledger
    agg, nfun, cnt = {}, 0, {}
    for rel, entry in sorted(tus.items()):
        if not isinstance(entry, dict) or 'results' not in entry:
            continue
        relp = rel.replace('\\', '/')
        if a.tu and not any(t in relp for t in a.tu):
            continue
        bad = {int(k, 16) for k, v in entry['results'].items() if v not in ('MATCH', 'symbol not found')}
        if want:
            bad &= want
        if not bad:
            continue
        outdir = os.path.join(ROOT, 'build', 'harness', 'src__' + os.path.splitext(relp)[0].replace('/', '__'))
        dll, mapf = os.path.join(outdir, 'case.dll'), os.path.join(outdir, 'case.map')
        if not os.path.exists(dll) or not os.path.exists(mapf):
            continue
        try:
            import datacheck
            _, targets = datacheck.tu_targets(rel.replace('/', os.sep))
        except (SystemExit, Exception):  # noqa: BLE001
            continue
        syms = harness.map_symbols(mapf)
        libobj = set()
        for line in open(mapf, errors='replace'):
            m = re.match(r'\s*[0-9a-f]{4}:[0-9a-f]{8}\s+\S+\s+([0-9a-f]{8})\s+f?\s*i?\s+(\S+)\s*$', line)
            if m and (':' in m.group(2) or m.group(2).startswith('crt_')):
                libobj.add(int(m.group(1), 16))
        _, tva, text = harness.pe_text(dll)
        byaddr = {}
        for s, v in syms.items():
            byaddr.setdefault(v, s)
        opaque = frozenset(libobj | {v for v, s in byaddr.items() if XC.short(s) in nogl})
        pure = frozenset(v for s, v in syms.items() if PURE.match(s))
        ostarts = sorted(set(v for v in syms.values() if tva <= v < tva + len(text)))
        ours = RoSide(lambda va, n, t=text, b=tva: t[va - b:va - b + n], ostarts,
                      lambda va, b=tva, t=text: b <= va < b + len(t), opaque=opaque - pure, pure=pure)
        tset = {int(v, 16) for v, _ in targets}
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
            nfun += 1
            gcalls, _, gins = game.calls(va)
            ocalls, _, oins = ours.calls(sva)
            gorder, oorder = list(dict.fromkeys(gcalls)), list(dict.fromkeys(ocalls))
            pairs, gl, ol = [], [], list(oorder)
            for g in gorder:
                gs = names.get(g, '').split('::')[-1]
                hit = next((o for o in ol if gs and XC.short(byaddr.get(o, '')) == gs), None)
                if hit is None:
                    gl.append(g)
                else:
                    ol.remove(hit)
                    pairs.append((g, hit, 'name'))
            if gl and len(gl) == len(ol):
                pairs += [(g, o, 'order') for g, o in zip(gl, ol)]
            for g, o, how in pairs:
                if wcallee and g not in wcallee:
                    continue
                if not XC.in_ltcg(g):
                    continue    # library callee: both sides opaque by rule 8
                gw, ow = game.wr(g), ours.wr(o)
                st = ('SAME-W' if gw and ow else 'READONLY-WRITES' if ow else 'WRITES-READONLY' if gw
                      else 'SAME-RO')
                key = (st, relp, g, byaddr.get(o, '?'))
                e = agg.setdefault(key, {'gw': gw, 'ow': ow, 'cl': set(), 'how': how, 'src': g in tset,
                                         'rg': 0, 'ro': 0})
                e['cl'].add(va)
                if st != 'SAME-W':
                    e['rg'] += reloads(gins, g)
                    e['ro'] += reloads(oins, o)
    rows = []
    for (st, relp, g, osym), e in agg.items():
        cnt[st] = cnt.get(st, 0) + 1
        if st.startswith('SAME') and not a.all:
            continue
        best = min((score[c] for c in e['cl'] if c in score), default=None)
        # '!' = the esc370 signature: across this callee our callers reload more kept-address loads than the game's
        # (READONLY-WRITES), or fewer (WRITES-READONLY)
        sig = (st == 'READONLY-WRITES' and e['ro'] > e['rg']) or (st == 'WRITES-READONLY' and e['rg'] > e['ro'])
        rows.append((st + ('!' if sig else ''), relp, g, names.get(g, '-'), osym, e['gw'] or '-', e['ow'] or '-',
                     len(e['cl']), best, ' '.join('%#x' % c for c in sorted(e['cl'])),
                     e['how'] + ('/src' if e['src'] else ''), '%d/%d' % (e['rg'], e['ro'])))
    order = {'READONLY-WRITES': 0, 'WRITES-READONLY': 1, 'SAME-W': 2, 'SAME-RO': 3}
    rows.sort(key=lambda r: (not r[0].endswith('!'), order[r[0].rstrip('!')], -r[7],
                             r[8] if r[8] is not None else 10 ** 9, r[2]))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, 'w', encoding='utf-8') as f:
        f.write('status\ttu\tcallee\tcallee_name\tour_symbol\tgame_writes\tour_writes\tnm_callers\tbest_score'
                '\tnm_caller_vas\tpairing\treloads_game/ours\n')
        for r in rows:
            f.write('\t'.join(('%#x' % x) if i == 2 else ('-' if x is None else str(x)) for i, x in enumerate(r))
                    + '\n')
    print('%d NONMATCHING functions checked; callee pairs: %s -> %s'
          % (nfun, ' '.join('%s=%d' % kv for kv in sorted(cnt.items())), os.path.relpath(a.out, ROOT)))
    for r in rows if a.all else rows[:a.top]:
        print('%-16s %-28s %#08x %-24s %-26s ours=%s reload g/o=%s nm=%d best=%s %s' % (
            r[0], r[1][:28], r[2], r[3][:24], r[4][:26], r[6], r[11], r[7], '-' if r[8] is None else r[8],
            r[9][:40]))


if __name__ == '__main__':
    main()

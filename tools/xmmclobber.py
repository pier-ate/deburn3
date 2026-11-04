"""Callee clobber-set audit for NONMATCHING functions (esc346, from esc344's BlendEnvSun finding).

Under /LTCG the compiler knows exactly which caller-saved registers an LTCG-visible callee writes, and a caller
keeps a live value in any register its callee does not touch. So a harness stand-in that writes FEWER registers
than the game's callee lets our caller keep a float in XMM2 (or an int in ECX/EDX) across the call where the game
spills it or picks another register; a stand-in that writes MORE does the reverse. esc344: the SinCosVec2 (0x486E0)
stand-in clobbered only XMM2; with LEAF_CLOBBER() (harness/common/leafclob.h) 0x189C40 went 67 -> 13.

For every NONMATCHING target (build/progress.json) whose last harness build exists (build/harness/src__*/case.dll +
case.map; no compile), this tool:
  1. lists the game caller's direct call targets (in site order) and ours (direct calls in our DLL);
  2. pairs them: by name first (the game callee's symbols.csv / src FUNCTION name contained in our map symbol),
     then the leftovers by order of first appearance when both sides have the same number left;
  3. computes each callee's write set over XMM0-7 and EAX/ECX/EDX: the registers its instructions write (capstone
     regs_access), plus, transitively, the sets of its direct callees. An indirect call, a call through an import
     thunk / [mem], a callee outside the game's LTCG regions (CRT, XAPI, RW: non-LTCG, so the caller assumes the
     full caller-saved set) or a recursion cycle counts as ALL. Our side is the same over our DLL (an opaque g_fp()
     call or an import = ALL);
  4. reports every pair whose sets differ: `missing` = registers the game callee writes and our stand-in does not
     (the esc344 kind: fix with LEAF_CLOBBER() or a narrower __asm clobber of the game's set), `extra` = the reverse
     (our stand-in clobbers more: an opaque call / LEAF_CLOBBER where the game callee is a small XMM-free leaf).
     xmm_live = the caller's game body uses XMM registers (rows with xmm differences in callers that never use XMM
     are noise and sorted last).

Columns: caller va, score (build/reports/blockscan.tsv, else '-'), tu, game callee va + name, our symbol, game set,
our set, missing, extra, sites (game/ours), pairing (name|order). Sorted: rows with an XMM difference in an
XMM-using caller first, then by caller score. Stand-in edits: keep one when the caller's TU score improves and no
MATCH is lost (python tools/progress.py --no-map <tu>); a shared stand-in header needs every includer measured.

usage: python tools/xmmclobber.py [--tu SUBSTR ...] [--va 0x189C40 ...] [--callee 0x486E0] [--top 40] [--all]
       [--gp]   (also report pairs that differ only in EAX/ECX/EDX; default: XMM differences only)
Writes build/reports/xmmclobber.tsv. ~1 min tree-wide.
"""
import argparse
import bisect
import csv
import json
import os
import re
import sys

import capstone

sys.path.insert(0, os.path.dirname(__file__))
import harness  # noqa: E402
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = harness.ROOT
X86 = capstone.x86
LTCG = harness.LTCG_REGIONS
XMM = ['xmm%d' % i for i in range(8)]
GP = ['eax', 'ecx', 'edx']
TRACK = XMM + GP
ALL = frozenset(TRACK)

md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True
md.skipdata = True


def in_ltcg(va):
    return any(lo <= va < hi for lo, hi in LTCG)


def writes_of(ins):
    """Tracked registers an instruction writes (sub-registers folded: cl/cx -> ecx)."""
    out = set()
    try:
        _, w = ins.regs_access()
    except capstone.CsError:
        return out
    for r in w:
        n = ins.reg_name(r)
        if n in ('al', 'ah', 'ax'):
            n = 'eax'
        elif n in ('cl', 'ch', 'cx'):
            n = 'ecx'
        elif n in ('dl', 'dh', 'dx'):
            n = 'edx'
        if n in ALL:
            out.add(n)
    if ins.mnemonic in ('cdq', 'mul', 'div', 'idiv') or (ins.mnemonic == 'imul' and len(ins.operands) == 1):
        out |= {'eax', 'edx'}
    return out


WONLY = re.compile(r'^(mov\w*|cvt\w*|sqrt[sp][sd]|rcp[sp]s|rsqrt[sp]s|lea)$')


def reads_of(ins):
    """Registers an instruction reads as a value: the destination of a pure move / convert / self-xor is not read
    (capstone reports `movss xmm1, xmm2` and `xorps xmm1, xmm1` as reading xmm1)."""
    try:
        r, _ = ins.regs_access()
    except capstone.CsError:
        return set()
    r = {ins.reg_name(x) for x in r}
    ops = ins.operands
    if ops and ops[0].type == X86.X86_OP_REG:
        d = ins.reg_name(ops[0].reg)
        other = set()
        for o in ops[1:]:
            if o.type == X86.X86_OP_REG:
                other.add(ins.reg_name(o.reg))
            elif o.type == X86.X86_OP_MEM:
                other |= {ins.reg_name(x) for x in (o.mem.base, o.mem.index) if x}
        if ins.mnemonic in ('xorps', 'xorpd', 'pxor', 'subps', 'xor', 'sub') and other == {d}:
            return set()
        if WONLY.match(ins.mnemonic):
            return other
    return r


LIVE_REGS = set(XMM[1:])   # --gp adds ECX/EDX (esc416): an opaque stand-in kills them, a known leaf may not
_GP32 = {'cl': 'ecx', 'ch': 'ecx', 'cx': 'ecx', 'dl': 'edx', 'dh': 'edx', 'dx': 'edx'}


def live_across(ins, k):
    """XMM1-7 registers (plus ECX/EDX under --gp) read after the call at ins[k] before being written (straight-line
    scan up to the next branch/call, 40 instructions). XMM0/EAX are skipped: LTCG callees return values in them."""
    live, dead = set(), set()
    for j in ins[k + 1:k + 41]:
        m = j.mnemonic
        # esc416: follow the fall-through path of a jcc (a read there still proves the value live at the call);
        # stop at an unconditional jump, a return or the next call
        if m in ('ret', 'call', 'jmp'):
            break
        if m.startswith('j'):
            continue
        for x in reads_of(j):
            x = _GP32.get(x, x)
            if x in LIVE_REGS and x not in dead:
                live.add(x)
        try:
            _, w = j.regs_access()
            # a partial write (mov cl, ..) does not kill the rest of ECX; only full 32-bit writes do
            dead |= {j.reg_name(x) for x in w}
        except capstone.CsError:
            pass
    return live


def call_target(ins, lo, hi):
    """('direct', va) / ('opaque', None) / ('tail', va) for call/jmp-out instructions, else None."""
    m = ins.mnemonic
    if m not in ('call', 'jmp'):
        return None
    op = ins.operands[0] if ins.operands else None
    if op is not None and op.type == X86.X86_OP_IMM:
        t = op.imm & 0xFFFFFFFF
        if m == 'jmp' and lo <= t < hi:
            return None
        return ('direct' if m == 'call' else 'tail', t)
    if m == 'jmp' and op is not None and op.type == X86.X86_OP_MEM and op.mem.index:
        return None    # switch table
    return ('opaque', None)


class Side:
    """One image: function ranges + bytes; computes transitive write sets with memoisation."""

    def __init__(self, read, starts, is_ltcg, end_hint=None):
        self.read, self.starts, self.is_ltcg, self.end_hint = read, starts, is_ltcg, end_hint or {}
        self.memo, self.busy = {}, set()

    def range(self, va):
        if va in self.end_hint:
            return va, self.end_hint[va]
        i = bisect.bisect_right(self.starts, va)
        end = self.starts[i] if i < len(self.starts) else va + 0x1000
        return va, min(end, va + 0x10000)

    def insns(self, va):
        lo, hi = self.range(va)
        return [i for i in md.disasm(self.read(lo, hi - lo), lo) if i.id], lo, hi

    def wset(self, va):
        if va in self.memo:
            return self.memo[va]
        if not self.is_ltcg(va) or va in self.busy:
            return ALL
        self.busy.add(va)
        out = set()
        ins, lo, hi = self.insns(va)
        if not ins:
            out = set(ALL)
        # esc418: MSVC emits a switch's jump table after the function's code, inside its range; decoded as
        # code its entries read as `jmp <far>` and the function came out ALL (Utf8ToUnicodeChecked in
        # C_vt_003AB508's harness). Stop at the lowest in-range table address.
        tables = [i.operands[0].mem.disp & 0xFFFFFFFF for i in ins
                  if i.mnemonic == 'jmp' and i.operands and i.operands[0].type == X86.X86_OP_MEM
                  and i.operands[0].mem.index and lo <= (i.operands[0].mem.disp & 0xFFFFFFFF) < hi]
        if tables:
            ins = [i for i in ins if i.address < min(tables)]
        for i in ins:
            ct = call_target(i, lo, hi)
            if ct is None:
                out |= writes_of(i)
                continue
            kind, t = ct
            out |= ALL if kind == 'opaque' else self.wset(t)
            if kind == 'direct':
                out.add('eax')
            if len(out) == len(ALL):
                break
        self.busy.discard(va)
        self.memo[va] = frozenset(out)
        return self.memo[va]

    def calls(self, va):
        """Ordered direct call targets of function va (indirect ones skipped), {target: XMM regs live across any of
        its call sites}, and the instructions."""
        ins, lo, hi = self.insns(va)
        out, live = [], {}
        for k, i in enumerate(ins):
            ct = call_target(i, lo, hi)
            if ct and ct[0] in ('direct', 'tail'):
                out.append(ct[1])
                live.setdefault(ct[1], set()).update(live_across(ins, k) if ct[0] == 'direct' else ())
        return out, live, ins


def fmt(s):
    if s == ALL:
        return 'ALL'
    x = [r for r in XMM if r in s]
    g = [r for r in GP if r in s]
    return ','.join(x + g) or '-'


def short(sym):
    """Identifier of a map symbol: ?Name@Class@@... -> Name, _Name / @Name@8 -> Name."""
    if sym.startswith('?'):
        m = re.match(r'\?+([0-9A-Za-z_]+)', sym)
        return m.group(1) if m else sym
    return re.sub(r'@\d+$', '', sym.lstrip('_@'))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--tu', nargs='*', default=[])
    ap.add_argument('--va', nargs='*', default=[])
    ap.add_argument('--callee', nargs='*', default=[])
    ap.add_argument('--top', type=int, default=40)
    ap.add_argument('--gp', action='store_true', help='also report GP-only differences')
    ap.add_argument('--all', action='store_true', help='print every row on stdout')
    ap.add_argument('--lib', action='store_true', help='also keep callees outside the LTCG regions (verdict LIB)')
    ap.add_argument('--out', default=os.path.join(ROOT, 'build', 'reports', 'xmmclobber.tsv'))
    a = ap.parse_args()
    if a.gp:
        LIVE_REGS.update(('ecx', 'edx'))
    want = {int(v, 0) for v in a.va}
    wcallee = {int(v, 0) for v in a.callee}

    import standinaudit as SA
    names = {}
    sf, _ = SA.symbols()
    names.update(sf)
    for va, (n, tu, _a) in SA.src_functions(set()).items():
        if n:
            names.setdefault(va, n)
    score = {}
    bs = os.path.join(ROOT, 'build', 'reports', 'blockscan.tsv')
    if os.path.exists(bs):
        for r in csv.DictReader(open(bs, newline=''), delimiter='\t'):
            try:
                score[int(r['va'], 16)] = int(r['score'])
            except (ValueError, KeyError):
                pass
    fsize = {}
    with open(repo_paths.build_map('functions.csv'), newline='') as f:
        for r in csv.DictReader(f):
            if r.get('section') == '.text':
                fsize[int(r['va'], 16)] = int(r['size'])
    orig = Xbe(repo_paths.orig('default.xbe'))
    gstarts = harness.original_function_starts()
    game = Side(lambda va, n: orig.read_va(va, n), gstarts, in_ltcg,
                {va: va + sz for va, sz in fsize.items() if sz > 0})

    ledger = json.load(open(os.path.join(ROOT, 'build', 'progress.json')))
    tus = ledger.get('files') or ledger
    rows, nfun = [], 0
    for rel, entry in sorted(tus.items()):
        if not isinstance(entry, dict) or 'results' not in entry:
            continue
        if a.tu and not any(t in rel.replace('\\', '/') for t in a.tu):
            continue
        bad = {int(k, 16) for k, v in entry['results'].items() if v not in ('MATCH', 'symbol not found')}
        if want:
            bad &= want
        if not bad:
            continue
        outdir = os.path.join(ROOT, 'build', 'harness',
                              'src__' + os.path.splitext(rel)[0].replace('\\', '__').replace('/', '__'))
        dll, mapf = os.path.join(outdir, 'case.dll'), os.path.join(outdir, 'case.map')
        if not os.path.exists(dll) or not os.path.exists(mapf):
            continue
        try:
            import datacheck
            _, targets = datacheck.tu_targets(rel.replace('/', os.sep))
        except (SystemExit, Exception):  # noqa: BLE001
            continue
        syms = harness.map_symbols(mapf)
        _, tva, text = harness.pe_text(dll)
        byaddr = {}
        for s, v in syms.items():
            byaddr.setdefault(v, s)
        ostarts = sorted(set(v for v in syms.values() if tva <= v < tva + len(text)))
        ours = Side(lambda va, n, t=text, b=tva: t[va - b:va - b + n], ostarts,
                    lambda va, b=tva, t=text: b <= va < b + len(t))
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
            gcalls, glive, gins = game.calls(va)
            ocalls, olive, _ = ours.calls(sva)
            xmm_live = any(re.search(r'\bxmm[0-7]\b', i.op_str) for i in gins)
            gorder = list(dict.fromkeys(gcalls))
            oorder = list(dict.fromkeys(ocalls))
            pairs, gl, ol = [], [], list(oorder)
            for g in gorder:
                gn = names.get(g, '')
                gs = gn.split('::')[-1]
                hit = None
                if gs:
                    for o in ol:
                        if short(byaddr.get(o, '')) == gs:
                            hit = o
                            break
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
                gs_, os_ = game.wset(g), ours.wset(o)
                miss, extra = gs_ - os_, os_ - gs_
                xm = [r for r in XMM if r in miss or r in extra]
                gl_, ol_ = glive.get(g, set()), olive.get(o, set())
                if not xm and not (a.gp and (miss or extra)):
                    continue
                xmiss = [r for r in XMM if r in miss]
                xextra = [r for r in XMM if r in extra]
                # verdict: FEWER = our stand-in writes fewer XMM than the game callee (fix: LEAF_CLOBBER / clobber
                # the game's set), MORE = it writes more (fix: a narrower body). '!' = the caller's live-across
                # XMM count differs in the direction the difference predicts (ours keeps more live across a
                # stand-in that writes fewer, or fewer across one that writes more): the strongest rows.
                verdict = 'FEWER' if xmiss and not xextra else 'MORE' if xextra and not xmiss else 'MIXED' if xm else 'GP'
                strong = (verdict == 'FEWER' and len(ol_) > len(gl_)) or (verdict == 'MORE' and len(gl_) > len(ol_))
                if a.gp and not strong:
                    # esc416: the game keeps a register live across the call that our stand-in writes and the
                    # game's callee does not (an opaque stand-in for a known leaf), or the reverse
                    strong = bool((gl_ - ol_) & extra) or bool((ol_ - gl_) & miss)
                if not in_ltcg(g):
                    # CRT/XAPI/D3D/RW callee: the game assumes the full set; ours is usually a CRT copy compiled
                    # without /GL (also full set to its callers) or a stand-in that rule 8 already shapes
                    verdict, strong = 'LIB', False
                    if not a.lib:
                        continue
                rows.append(dict(glive=fmt(gl_) if gl_ else '-', olive=fmt(ol_) if ol_ else '-',
                                 verdict=verdict + ('!' if strong else ''), strong=strong,
                                 va=va, score=score.get(va), tu=rel, g=g, gname=names.get(g, '-'),
                                 osym=byaddr.get(o, '?'), gset=fmt(gs_), oset=fmt(os_), miss=fmt(miss) if miss else '-',
                                 extra=fmt(extra) if extra else '-', sites='%d/%d' % (gcalls.count(g), ocalls.count(o)),
                                 how=how, live=xmm_live, xm=bool(xm), inltcg=in_ltcg(g)))
    rows.sort(key=lambda r: (not r['strong'], not (r['xm'] and r['live']), r['verdict'][:5] != 'FEWER',
                             r['score'] if r['score'] is not None else 10 ** 9, r['va']))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, 'w', encoding='utf-8') as f:
        f.write('caller\tscore\ttu\tcallee\tcallee_name\tour_symbol\tverdict\tgame_set\tour_set\tmissing\textra\t'
                'game_live_across\tour_live_across\tsites\tpairing\txmm_in_caller\n')
        for r in rows:
            f.write('%#x\t%s\t%s\t%#x\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' % (
                r['va'], '-' if r['score'] is None else r['score'], r['tu'], r['g'], r['gname'], r['osym'],
                r['verdict'], r['gset'], r['oset'], r['miss'], r['extra'], r['glive'], r['olive'], r['sites'],
                r['how'], 'y' if r['live'] else 'n'))
    cnt = {}
    for r in rows:
        cnt[r['verdict']] = cnt.get(r['verdict'], 0) + 1
    print('%d NONMATCHING functions checked; %d callee pairs differ (%s) -> %s'
          % (nfun, len(rows), ' '.join('%s=%d' % kv for kv in sorted(cnt.items())), os.path.relpath(a.out, ROOT)))
    for r in rows if a.all else rows[:a.top]:
        print('%#08x %4s %-30s %#08x %-22s %-26s %-6s game=%s ours=%s live g/o=%s/%s %s %s%s' % (
            r['va'], '-' if r['score'] is None else r['score'], r['tu'][:30], r['g'], r['gname'][:22],
            r['osym'][:26], r['verdict'], r['gset'], r['oset'], r['glive'], r['olive'], r['sites'], r['how'],
            '' if r['live'] else ' (no xmm in caller)'))


if __name__ == '__main__':
    main()

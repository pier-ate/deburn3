"""storesched: memory accesses scheduled across a call, and the memory effects of the callees they cross (esc103).

esc95 (docs/research/ltcg-matching.md): LTCG's mod/ref summary of a callee decides whether a caller may move its
stores and loads across the call. A callee that reads memory keeps the caller's earlier stores above the call;
one that writes memory forces reloads after it; a pure one lets both move. A harness stand-in whose memory
effects differ from the original callee's moves the caller's stores the wrong way.

For every 'differs' target of every src TU with a harness build (build/harness/src__<tu>/case.dll + case.map, as
tools/progress.py left them; run progress.py first):
  * both listings are cut into segments at their `call` instructions (equal call counts only). Each non-stack
    memory access (not [esp+..], not [ebp+..] in an EBP frame; lea excluded) gets a key (mnemonic, R/W, operand
    shape with registers masked, displacement kept unless it is an image address). A key whose per-segment counts
    differ between the original and ours is MOVED across the calls between its segments;
  * every crossed call is classified on both sides by its callee's memory EFFECTS (emitted code, transitively over
    direct callees, max depth 6): R (reads non-stack memory), W (writes it), X (indirect call, or a call out of the
    LTCG regions in the original / a .nogl stub cannot be told apart in ours: treated as R+W), '-' = pure.

Output: per function, the crossed calls with "orig-effects/our-effects" (stdout, top rows by moved count), and
build/reports/storesched.tsv (one row per crossed call: tu, caller va, status, callee orig va, callee our
symbol, orig effects, our effects, moved keys). EFF-DIFF rows are the stand-ins to look at first.

Caveat (esc95): the emitted body is a proxy. LTCG takes the summary before optimisation, so a callee whose code
touches no memory can still count as "reads" (a reference to a local that folds away). An orig '-' callee whose
callers keep their stores above it is that case: read the summary off the callers, not the body.

usage:
  python tools/storesched.py [--jobs 6] [--top 40] [--tu SUBSTR] [--max-score N]
  python tools/storesched.py --effects 0x1BCA20         # effects of one original function (and its direct callees)
"""
import argparse
import glob
import json
import os
import sys
from collections import Counter, defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

_OIMG = None
_EFF = {}


def orig_img():
    global _OIMG
    if _OIMG is None:
        import convprobe
        _OIMG = convprobe.xbe_image()
    return _OIMG


def in_ltcg(va):
    import harness as H
    return any(lo <= va < hi for lo, hi in H.LTCG_REGIONS)


def is_frame(fi):
    return any(i.mnemonic == 'mov' and i.op_str == 'ebp, esp' for i in fi[:8])


def mem_ops(i, frame):
    """[(access 'R'/'W'/'RW', operand)] of the non-stack memory operands of one instruction."""
    from capstone import x86
    if i.mnemonic in ('lea', 'nop') or i.mnemonic.startswith('prefetch'):
        return []
    out = []
    for op in i.operands:
        if op.type != x86.X86_OP_MEM:
            continue
        base = i.reg_name(op.mem.base) if op.mem.base else None
        if base == 'esp' or (base == 'ebp' and frame):
            continue
        acc = op.access
        a = ('R' if acc & 1 else '') + ('W' if acc & 2 else '')
        if i.mnemonic in ('push', 'call', 'jmp'):
            a = 'R'
        out.append((a or 'R', op))
    return out


def effects(img, va, orig, depth=0, stack=None):
    """Set of 'R','W','X' for the function at va (emitted code, transitive over direct calls)."""
    from capstone import x86
    key = (id(img), va)
    if key in _EFF:
        return _EFF[key]
    stack = stack or set()
    if va in stack or depth > 6:
        return set()
    if orig and va in ORIG_HELPERS:
        return set()
    if orig and not in_ltcg(va):
        return {'X'}
    try:
        fi = img.func(va)
    except Exception:
        fi = []
    if not fi:
        return {'X'}
    stack = stack | {va}
    lo, hi = fi[0].address, fi[-1].address + fi[-1].size
    frame = is_frame(fi)
    e = set()
    for i in fi:
        for a, _ in mem_ops(i, frame):
            if i.mnemonic in ('call', 'jmp'):
                continue
            e |= set(a)
        if i.mnemonic == 'call' or i.mnemonic == 'jmp' or (i.mnemonic.startswith('j') and orig is not None):
            if not i.operands:
                continue
            op = i.operands[0]
            if op.type == x86.X86_OP_IMM:
                t = op.imm
                if lo <= t < hi:
                    continue
                if not (img.lo <= t < img.hi):
                    e.add('X')
                    continue
                e |= effects(img, t, orig, depth + 1, stack)
            elif i.mnemonic in ('call', 'jmp'):
                # jmp [table] inside the function is a switch, not a call
                if i.mnemonic == 'jmp' and op.type == x86.X86_OP_MEM and op.mem.scale == 4:
                    continue
                e.add('X')
    _EFF[key] = e
    return e


def fmt(e):
    if 'X' in e:
        return 'X'
    return ''.join(c for c in 'RW' if c in e) or '-'


def eff_class(s):
    """Scheduling class: '-' (nothing crosses... everything may cross), 'R' (caller loads may cross, stores may
    not), 'W' (neither: W, RW and X constrain a caller alike)."""
    return 'W' if s in ('X', 'W', 'RW') else s


def same_eff(a, b):
    return eff_class(a) == eff_class(b)


# compiler helper calls (codegen-generated, no IL call): their mod/ref summary does not apply
HELPERS = ('__ftol', '__all', '__aull', '__CI', '__chkstk', '__alloca')
# the original's copies (CRT): _ftol2, _allmul, _aullrem, _aulldiv, _CIpow, _allshl, _allshr, _chkstk
ORIG_HELPERS = {0x244DF0, 0x244750, 0x244A20, 0x244CA0, 0x244E9C, 0x245EE0, 0x257470, 0x244C10}


def mkey(i, frame, img):
    """Masked keys of one instruction's non-stack memory accesses."""
    out = []
    for a, op in mem_ops(i, frame):
        if i.mnemonic in ('call', 'jmp'):
            continue
        d = op.mem.disp & 0xFFFFFFFF
        idx = '+i*%d' % op.mem.scale if op.mem.index else ''
        if not op.mem.base and not op.mem.index:
            shape = '[G]'
        elif 0x10000 <= d < 0xFFFF0000:     # an image address (data tables are outside .text): masked
            shape = '[r%s+G]' % idx
        else:
            shape = '[r%s+%#x]' % (idx, d)
        out.append('%s %s %s' % (i.mnemonic, a, shape))
    return out


def segments(fi, img):
    frame = is_frame(fi)
    segs, calls, cur = [], [], Counter()
    for i in fi:
        if i.mnemonic == 'call':
            segs.append(cur)
            cur = Counter()
            calls.append(i)
            continue
        for k in mkey(i, frame, img):
            cur[k] += 1
    segs.append(cur)
    return segs, calls


def call_target(img, i):
    from capstone import x86
    if i.operands and i.operands[0].type == x86.X86_OP_IMM:
        return i.operands[0].imm
    return None


def tu_job(job):
    import convprobe
    import harness as H
    src, results, all_calls = job
    rel = os.path.relpath(src, ROOT).replace(os.sep, '/')
    outdir = os.path.join(ROOT, 'build', 'harness', os.path.splitext(rel)[0].replace('/', '__'))
    dll, mapf = os.path.join(outdir, 'case.dll'), os.path.join(outdir, 'case.map')
    if not (os.path.exists(dll) and os.path.exists(mapf)):
        return rel, []
    try:
        img, syms = convprobe.dll_image(dll, mapf)
        targets = H.find_targets([src])
    except Exception:
        return rel, []
    oimg = orig_img()
    rows = []
    for va, name in targets:
        st = results.get('%#010x' % int(va, 16), '?')
        if st == 'MATCH':
            continue
        cand = [s for s in syms if name in s]
        if len(cand) > 1 and name in syms:
            cand = [name]
        if len(cand) != 1:
            continue
        v = int(va, 16)
        try:
            ofi, nfi = oimg.func(v), img.func(syms[cand[0]])
        except Exception:
            continue
        if not ofi or not nfi:
            continue
        os_, oc = segments(ofi, oimg)
        ns, nc = segments(nfi, img)
        if len(oc) != len(nc) or not oc:
            continue
        keys = set().union(*os_, *ns)
        crossed = defaultdict(list)   # call index -> moved keys
        for k in keys:
            od = [s[k] for s in os_]
            nd = [s[k] for s in ns]
            if od == nd:
                continue
            if sum(od) != sum(nd):
                # not a move. A load present before call j on both sides but repeated after it on one side only
                # is a RELOAD difference: one side's callee summary says "writes memory", the other's does not.
                if ' R ' in k:
                    for j in range(1, len(od)):
                        if od[j] != nd[j] and sum(od[:j]) and sum(nd[:j]) and (od[j] == 0 or nd[j] == 0):
                            crossed[j - 1].append('reload:%s(%+d)' % (k, nd[j] - od[j]))
                continue
            # cumulative counts: a call boundary j is crossed when the number of k before it differs
            co = cn = 0
            for j in range(len(oc)):
                co += od[j]
                cn += nd[j]
                if co != cn:
                    crossed[j].append('%s(%+d)' % (k, cn - co))
        if all_calls:
            for j in range(len(oc)):
                crossed.setdefault(j, [])
        for j, ks in sorted(crossed.items()):
            ot, nt = call_target(oimg, oc[j]), call_target(img, nc[j])
            oe = fmt(effects(oimg, ot, True)) if ot else 'X'
            ne = fmt(effects(img, nt, False)) if nt else 'X'
            rows.append((rel, v, st, j, ot, img.names.get(nt, '%#x' % nt if nt else 'indirect'), oe, ne, ks))
    return rel, rows


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--jobs', type=int, default=6)
    ap.add_argument('--top', type=int, default=40)
    ap.add_argument('--tu')
    ap.add_argument('--max-score', type=int, default=0, help='only callers with a scores.tsv score <= N')
    ap.add_argument('--effects', help='print the memory effects of one original function VA and its direct callees')
    ap.add_argument('--all-calls', action='store_true',
                    help='classify every paired call of a differing target, crossed or not (stand-in effects audit)')
    ap.add_argument('--out', default=os.path.join(ROOT, 'build', 'reports', 'storesched.tsv'))
    a = ap.parse_args()
    if a.effects:
        from capstone import x86
        img = orig_img()
        va = int(a.effects, 16)
        print('%#x %s' % (va, fmt(effects(img, va, True))))
        for i in img.func(va):
            if i.mnemonic == 'call' and i.operands[0].type == x86.X86_OP_IMM:
                print('  call %#x %s' % (i.operands[0].imm, fmt(effects(img, i.operands[0].imm, True))))
        return
    led = json.load(open(os.path.join(ROOT, 'build', 'progress.json')))['files']
    srcs = sorted(glob.glob(os.path.join(ROOT, 'src', '**', '*.cpp'), recursive=True))
    if a.tu:
        srcs = [s for s in srcs if a.tu.replace('\\', '/') in s.replace('\\', '/')]
    jobs = [(s, led.get(os.path.relpath(s, os.path.join(ROOT, 'src')), {}).get('results') or {}, a.all_calls)
            for s in srcs]
    jobs = [j for j in jobs if isinstance(j[1], dict)]
    scores = {}
    p = os.path.join(ROOT, 'build', 'reports', 'scores.tsv')
    if os.path.exists(p):
        for l in open(p, encoding='utf-8'):
            q = l.rstrip('\n').split('\t')
            if q and q[0].isdigit():
                scores[int(q[1], 16)] = int(q[0])
    if a.jobs > 1:
        import multiprocessing
        with multiprocessing.Pool(a.jobs) as pool:
            res = pool.map(tu_job, jobs, chunksize=4)
    else:
        res = [tu_job(j) for j in jobs]
    rows = [r for _, rs in res for r in rs if not r[5].startswith(HELPERS)]
    if a.max_score:
        rows = [r for r in rows if scores.get(r[1], 10 ** 9) <= a.max_score]
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, 'w', encoding='utf-8') as f:
        f.write('tu\tcaller\tscore\tcall_idx\tcallee_orig\tcallee_ours\torig_eff\tour_eff\tstatus\tmoved\n')
        for r in rows:
            f.write('%s\t%#x\t%s\t%d\t%s\t%s\t%s\t%s\t%s\t%s\n' % (
                r[0], r[1], scores.get(r[1], '?'), r[3], '%#x' % r[4] if r[4] else '-', r[5], r[6], r[7],
                'SAME' if same_eff(r[6], r[7]) else 'EFF-DIFF', ' '.join(r[8])))
    callers = {r[1] for r in rows}
    diff = [r for r in rows if not same_eff(r[6], r[7])]
    print('%d crossed calls in %d differing functions; %d with different callee effects (orig/ours) -> %s'
          % (len(rows), len(callers), len(diff), os.path.relpath(a.out, ROOT)))
    by = defaultdict(set)
    for r in diff:
        by[(r[4], r[5], r[6], r[7])].add((r[1], r[0]))
    for (ot, nm, oe, ne), cs in sorted(by.items(), key=lambda kv: -len(kv[1]))[:a.top]:
        print('%2d  %-10s %-40s %s/%s  %s' % (len(cs), '%#x' % ot if ot else '-', nm[:40], oe, ne,
                                              ' '.join('%#x(%s)' % (c, scores.get(c, '?')) for c, _ in sorted(cs))[:150]))


if __name__ == '__main__':
    main()

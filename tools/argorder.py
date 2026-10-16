"""argorder: find callees whose declared parameter order differs from the game's, from argument set-up order.

esc99/esc100 (docs/research/ltcg-matching.md "esc99", "esc101"): MSVC 7.1 /GL sets up a call's register and stack
arguments in an order tied to the callee's declaration order. Draw2DRects 0x1C7430 was declared (corners=EAX,
colour=ECX, ...) and every caller with a stack colour set up ECX first; the game sets up EAX first. Re-declared
(colour, origin, corners, ...), the callers' set-up order follows the game's. This tool looks for that pattern
in every callee at once.

For every NONMATCHING (and MATCH) target of every src TU with a harness build (build/harness/src__<tu>/case.dll +
case.map, as tools/progress.py left them; run progress.py first, STALE = a TU file newer than the DLL):
  * the target's direct calls in the original and in our build are paired per callee (k-th call of callee X in
    the original <-> k-th call of X in ours). Our callee symbol -> original VA is learned by voting over the
    targets whose two call sequences have the same length (index pairing), plus the targets themselves;
  * at each call, the slice of instructions since the previous call/jump/label (as convprobe's call sites) gives
    the set-up order: the last write of every argument register of the callee (the original callee's
    convention, tools/convprobe.py analyse) and the pushes of its stack arguments (s1 = the last push = [esp+4]).
    A trailing `*` marks a register whose last write reads ESP (`lea ecx,[esp+x]`: a stack-address argument);
  * a paired site AGREES when the two orders, restricted to the tokens both sides set up in the slice, are the
    same; REG-DIFF when the relative order of the register arguments differs (the declaration-order symptom).
The original's order is also counted over ALL its call sites (raw E8 scan), so the report shows its dominant order.

Output: the top callees by REG-DIFF sites in NONMATCHING callers (stdout), and every paired site in
build/reports/argorder.tsv. A callee whose original order is mixed (e.g. 6/3) where the late argument is a memory
load is scheduling (R9b), not the declaration: look for a majority with the minority explained (esc99 rule).

usage:
  python tools/argorder.py [--jobs 6] [--top 30] [--tu SUBSTR] [--min-sites 3]
  python tools/argorder.py --callee 0x1C7430 [--tu SUBSTR]     # every paired site of one callee, both slices
"""
import argparse
import bisect
import csv
import json
import os
import re
import struct
import sys
from collections import Counter, defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

_OIMG = None


def orig_img():
    global _OIMG
    if _OIMG is None:
        import convprobe
        _OIMG = convprobe.xbe_image()
    return _OIMG


def labels_of(fi):
    from capstone import x86
    out = set()
    for i in fi:
        if i.mnemonic.startswith('j') and i.operands and i.operands[0].type == x86.X86_OP_IMM:
            out.add(i.operands[0].imm)
    return out


def slice_at(fi, k, labels):
    """Instructions before fi[k] back to the previous call/jump/ret (exclusive) or label (inclusive), max 24:
    [(written regs, is_push, reads esp, text)] in program order."""
    import convprobe
    out = []
    j = k - 1
    while j >= 0 and len(out) < 24:
        p = fi[j]
        if p.mnemonic == 'call' or p.mnemonic.startswith('j') or p.mnemonic == 'ret':
            break
        rd, wr = convprobe.regs_rw(p)
        wr = sorted(r for r in wr if r in convprobe.TRACKED)
        out.append((tuple(wr), p.mnemonic == 'push', p.mnemonic == 'lea' and 'esp' in p.op_str,
                    '%s %s' % (p.mnemonic, p.op_str)))
        if p.address in labels:
            break
        j -= 1
    return list(reversed(out))


def calls_of(fi):
    from capstone import x86
    labels = labels_of(fi)
    out = []
    for k, i in enumerate(fi):
        if i.mnemonic == 'call' and i.operands and i.operands[0].type == x86.X86_OP_IMM:
            out.append((i.address, i.operands[0].imm, slice_at(fi, k, labels)))
    return out


def sig(sl, regs, nslots):
    """Set-up order tokens for a callee with argument registers `regs` and `nslots` stack slots."""
    pos = {}
    for n, (wr, push, esp, _) in enumerate(sl):
        for r in regs:
            if r in wr and not push:
                pos[r] = (n, r + ('*' if esp else ''))
    pushes = [n for n, s in enumerate(sl) if s[1]]
    for m, n in enumerate(reversed(pushes[-nslots:] if nslots else [])):
        pos['s%d' % (m + 1)] = (n, 's%d' % (m + 1))
    return [t for _, t in sorted(pos.values())]


def strip(t):
    return t.rstrip('*')


def compare(o, n):
    """(agree, reg_agree or None) on the tokens both orders contain."""
    common = {strip(t) for t in o} & {strip(t) for t in n}
    oc = [strip(t) for t in o if strip(t) in common]
    nc = [strip(t) for t in n if strip(t) in common]
    orr = [t for t in oc if not t.startswith('s')]
    nr = [t for t in nc if not t.startswith('s')]
    return oc == nc, (orr == nr) if len(orr) >= 2 else None


def conv_key(c):
    """(argument registers, stack slots) of a convprobe analysis, or None."""
    import convprobe
    if not c:
        return None
    regs = [r for r in c['reg_in'] if r in convprobe.GPR and r != 'ebp'] + list(c['xmm_in'])
    return regs, len(convprobe.arg_slots(c))


def kind_of(r):
    """AGREE / REG-DIFF / DIFF (stack/register interleaving only) / CONV (our callee's registers differ)."""
    if r[11]:
        return 'CONV'
    ag, rg = compare(r[5], r[6])
    return 'AGREE' if ag else ('REG-DIFF' if rg is False else 'DIFF')


def tu_job(job):
    """One TU (worker process): per target, the original's and our direct calls with their slices."""
    import convprobe
    import harness as H
    src, results = job
    rel = os.path.relpath(src, ROOT).replace(os.sep, '/')
    outdir = os.path.join(ROOT, 'build', 'harness', os.path.splitext(rel)[0].replace('/', '__'))
    dll, mapf = os.path.join(outdir, 'case.dll'), os.path.join(outdir, 'case.map')
    if not (os.path.exists(dll) and os.path.exists(mapf)):
        return rel, None, []
    base = os.path.join(ROOT, 'harness', os.path.splitext(os.path.relpath(src, os.path.join(ROOT, 'src')))[0])
    import glob
    files = [src] + glob.glob(base + '.*.cpp')
    stale = max(os.path.getmtime(p) for p in files) > os.path.getmtime(dll)
    try:
        img, syms = convprobe.dll_image(dll, mapf)
        targets = H.find_targets([src])
    except Exception:
        return rel, None, []
    oimg = orig_img()
    recs = []
    tsym, nconv = {}, {}
    for va, name in targets:
        cand = [s for s in syms if name in s]
        if len(cand) > 1 and name in syms:
            cand = [name]
        if len(cand) == 1:
            tsym[syms[cand[0]]] = (int(va, 16), cand[0])
    for sva, (v, sname) in tsym.items():
        st = results.get('%#010x' % v, '?')
        try:
            ofi, nfi = oimg.func(v), img.func(sva)
        except Exception:
            continue
        if not ofi or not nfi:
            continue
        oc = calls_of(ofi)
        nc = []
        for site, t, sl in calls_of(nfi):
            nm = img.names.get(t, '%#x' % t)
            if t not in nconv:
                try:
                    c = convprobe.analyse(img, t)
                except Exception:
                    c = None
                nconv[t] = conv_key(c)
            nc.append((site, nm, tsym.get(t, (None,))[0], sl, nconv[t]))
        recs.append((v, sname, st, oc, nc))
    return rel, stale, recs


def sym_names():
    out = {}
    p = os.path.join(ROOT, 'config', 'symbols.csv')
    if os.path.exists(p):
        for row in csv.reader(open(p, encoding='utf-8', errors='replace')):
            if row and row[0].startswith('0x'):
                try:
                    out.setdefault(int(row[0], 16), row[1])
                except ValueError:
                    pass
    return out


def all_orig_sites():
    """target -> [call site] over the whole .text (raw E8 scan, verified on instruction boundaries later)."""
    from xbe import Xbe
    xb = Xbe(os.path.join(ROOT, 'orig', 'default.xbe'))
    s = xb.section('.text')
    text = xb.d[s['raw']:s['raw'] + s['rsize']]
    out = defaultdict(list)
    for mt in re.finditer(b'\xE8', text):
        i = mt.start()
        if i + 5 > len(text):
            break
        out[(s['va'] + i + 5 + struct.unpack_from('<i', text, i + 1)[0]) & 0xFFFFFFFF].append(s['va'] + i)
    return out


def orig_site_sig(img, site, regs, nslots, cache):
    f = img.starts[bisect.bisect_right(img.starts, site) - 1]
    if f not in cache:
        fi = img.func(f)
        cache[f] = ({c[0]: c[2] for c in calls_of(fi)} if fi else {})
    sl = cache[f].get(site)
    return None if sl is None else sig(sl, regs, nslots)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--jobs', type=int, default=6)
    ap.add_argument('--top', type=int, default=30)
    ap.add_argument('--tu', help='only src TUs whose path contains this')
    ap.add_argument('--min-sites', type=int, default=3, help='original call sites a callee needs (default 3)')
    ap.add_argument('--callee', help='print every paired site of this callee VA with both slices')
    ap.add_argument('--out', default=os.path.join(ROOT, 'build', 'reports', 'argorder.tsv'))
    a = ap.parse_args()
    import convprobe
    import glob
    led = json.load(open(os.path.join(ROOT, 'build', 'progress.json')))['files']
    srcs = sorted(glob.glob(os.path.join(ROOT, 'src', '**', '*.cpp'), recursive=True))
    if a.tu:
        srcs = [s for s in srcs if a.tu.replace('\\', '/') in s.replace('\\', '/')]
    jobs = [(s, led.get(os.path.relpath(s, os.path.join(ROOT, 'src')), {}).get('results') or {}) for s in srcs]
    jobs = [j for j in jobs if j[1]]
    if a.jobs > 1 and len(jobs) > 1:
        import multiprocessing
        with multiprocessing.Pool(a.jobs) as pool:
            res = pool.map(tu_job, jobs, chunksize=4)
    else:
        res = [tu_job(j) for j in jobs]

    # our callee symbol -> original VA: targets themselves, then votes from same-length call sequences
    votes = defaultdict(Counter)
    for rel, stale, recs in res:
        for v, sname, st, oc, nc in recs:
            votes[sname][v] += 100
            if len(oc) == len(nc):
                for (os_, ot, _), (ns, nm, tv, _, _) in zip(oc, nc):
                    votes[nm][ot] += 1
    name2va = {nm: c.most_common(1)[0][0] for nm, c in votes.items()
               if c.most_common(1)[0][1] * 2 > sum(c.values())}

    oimg = orig_img()
    convs = {}

    def conv(va):
        if va not in convs:
            try:
                c = convprobe.analyse(oimg, va)
            except Exception:
                c = None
            convs[va] = conv_key(c)
        return convs[va]

    want = int(a.callee, 16) if a.callee else None
    pairs = defaultdict(list)   # callee va -> [(tu, caller va, status, orig site, our site, osig, nsig, stale, osl, nsl)]
    unpaired = Counter()
    for rel, stale, recs in res:
        for v, sname, st, oc, nc in recs:
            og, ng = defaultdict(list), defaultdict(list)
            for c in oc:
                og[c[1]].append(c)
            for c in nc:
                t = c[2] or name2va.get(c[1])
                if t:
                    ng[t].append(c)
            for t, ol in og.items():
                nl = ng.get(t, [])
                if len(ol) != len(nl):
                    unpaired[t] += 1
                    continue
                cv = conv(t)
                if not cv or len(cv[0]) + cv[1] < 2 or not cv[0]:
                    continue
                for (os_, _, osl), (ns, nm, _, nsl, ncv) in zip(ol, nl):
                    # our side in OUR callee's convention; a different register set is a convention problem
                    # (tools/standinaudit.py --conv), not a set-up order one
                    cdiff = bool(ncv) and sorted(ncv[0]) != sorted(cv[0])
                    pairs[t].append((rel, v, st, os_, ns, sig(osl, *cv), sig(nsl, *(ncv or cv)), stale, osl, nsl,
                                     nm, cdiff))

    names = sym_names()
    if want is not None:
        cv = conv(want)
        print('%#x %s  args regs=%s stack slots=%d' % (want, names.get(want, ''), cv and cv[0], cv and cv[1]))
        for r in pairs.get(want, []):
            print('\n%s %#x %s site %#x (ours %#x) %s%s' % (r[0], r[1], r[2], r[3], r[4], kind_of(r),
                  ' STALE' if r[7] else ''))
            print('   orig %-28s | ours %s' % ('<'.join(r[5]), '<'.join(r[6])))
            for side, sl in (('o', r[8]), ('n', r[9])):
                for s in sl:
                    print('     %s  %s' % (side, s[3]))
        return

    sites = all_orig_sites()
    rows, summ = [], []
    cache = {}
    for t, ps in pairs.items():
        allsites = sites.get(t, [])
        if len(allsites) < a.min_sites:
            continue
        cv = conv(t)
        odist = Counter()
        for s in allsites:
            sg = orig_site_sig(oimg, s, cv[0], cv[1], cache)
            if sg is not None:
                odist['<'.join(x for x in sg if not x.startswith('s'))] += 1
        nreg = nsig = nag = ncv = 0
        nmcallers = set()
        ndist = Counter()
        for r in ps:
            ndist['<'.join(x for x in r[6] if not x.startswith('s'))] += 1
            kind = kind_of(r)
            rows.append((t, names.get(t, r[10]), r[0], r[1], r[2], r[3], r[4], kind, '<'.join(r[5]), '<'.join(r[6]),
                         'STALE' if r[7] else ''))
            if kind == 'AGREE':
                nag += 1
            elif kind == 'CONV':
                ncv += 1
            elif kind == 'REG-DIFF':
                nreg += 1
                if r[2] != 'MATCH':
                    nmcallers.add(r[1])
            else:
                nsig += 1
        summ.append((len(nmcallers), nreg, t, names.get(t, ps[0][10]), cv, len(allsites), odist, ndist, nag, nsig,
                     len(ps), sorted(nmcallers), ncv))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, 'w', encoding='utf-8') as f:
        f.write('callee\tname\ttu\tcaller\tstatus\torig_site\tour_site\tkind\torig_order\tour_order\tstale\n')
        for r in sorted(rows):
            f.write('\t'.join('%#x' % x if isinstance(x, int) else str(x) for x in r) + '\n')
    summ.sort(key=lambda s: (-s[0], -s[1], -s[9]))
    print('%d TUs, %d callees with paired sites (>=%d original sites, >=2 args incl. >=1 register)'
          % (len(res), len(summ), a.min_sites))
    print('nm = NONMATCHING callers with a REG-DIFF site; paired sites: agree/reg-diff/other-diff of n '
          '(+ conv = sites whose callee has a different register set in our build)')
    for s in summ[:a.top]:
        if not s[1]:
            break
        nm, nreg, t, name, cv, nall, od, nd, nag, nsig, n, nmc, ncv = s
        print('%2d %#08x %-34s regs=%s slots=%d  paired %d/%d/%d of %d%s' % (nm, t, name[:34], '+'.join(cv[0]), cv[1],
              nag, nreg, nsig, n, ' + conv %d' % ncv if ncv else ''))
        print('      orig (all %d sites): %s' % (nall, ', '.join('%s:%d' % kv for kv in od.most_common(4))))
        print('      ours (paired)      : %s' % ', '.join('%s:%d' % kv for kv in nd.most_common(4)))
        print('      NONMATCHING callers: %s' % ' '.join('%#x' % x for x in nmc[:12]) + (' ...' if len(nmc) > 12 else ''))
    print('sites -> %s' % os.path.relpath(a.out, ROOT))


if __name__ == '__main__':
    main()

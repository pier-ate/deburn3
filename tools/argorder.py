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
  python tools/argorder.py --pinned [--tu SUBSTR] [--top 40]   # (esc661) pinned / explicit-convention callees
  python tools/argorder.py --open [PROGRESS_JSON] [--top 90]   # (m45x) the open functions' callees, game order over ALL sites

--open (m45x, rule 251): every callee with >= 2 arguments (one in a register) of a function that is not a MATCH in
PROGRESS_JSON (default build/progress.json). Per pair of arguments (registers, s1.. = stack slots) the game's order over all
its call sites and ours over all src callers; `clean` leaves out sites where one of the two is a memory load. WRONG? =
opposite majorities (the declaration), LOCAL = only the open caller differs, FREE = nothing visible. 2026-12-25: 0 WRONG?,
9 LOCAL rows, 151 FREE callees of 60 open functions. -> build/reports/argorder_open.tsv; ~1 min, no compile.

--pinned (esc659's rule, docs/research/batches/esc661.md): `__fastcall FindListener(pos, set)` + PIN_FUNC reached
the game's ECX/EDX, but every plain game site loaded pos (ECX) before the set (EDX): the callee is the member
set->Find(pos) (`this` is evaluated last). The scan lists every callee of a src target that is pinned in its TU's
harness (a `harness_pin_<name>` symbol in case.map) or carries an explicit convention in its decorated name
(`@@YI` __fastcall, `@@YG` __stdcall) and takes >= 2 GPR argument registers in the game; per register pair, the
game's order over ALL its call sites and ours over every call from a target, with sites set aside where either
register is a stack temp's address (`lea r,[esp+k]`) or is not set up in the slice. No compile.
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
import repo_paths  # noqa: E402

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
        out.append((tuple(wr), p.mnemonic == 'push', p.mnemonic == 'lea' and ('esp' in p.op_str or '[ebp' in p.op_str),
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
        return rel, None, [], []
    base = os.path.join(ROOT, 'harness', os.path.splitext(os.path.relpath(src, os.path.join(ROOT, 'src')))[0])
    import glob
    files = [src] + glob.glob(base + '.*.cpp')
    stale = max(os.path.getmtime(p) for p in files) > os.path.getmtime(dll)
    try:
        img, syms = convprobe.dll_image(dll, mapf)
        targets = H.find_targets([src])
    except Exception:
        return rel, None, [], []
    tsym = {}
    for va, name in targets:
        cand = [s for s in syms if name in s]
        if len(cand) > 1 and name in syms:
            cand = [name]
        if len(cand) == 1:
            tsym[syms[cand[0]]] = (int(va, 16), cand[0])
    return rel, stale, collect(img, tsym, results), sorted(pin_names(syms))


def ltcgfull_res(d):
    """The whole-program link (tools/ltcgfull.py output dir `d`) as one pseudo-TU for --pinned: every src function
    with the callees it has there (real bodies, the final link's conventions). Status = the ltcgfull state, with
    `differs*` for a function that MATCHes in its harness (the esc659 class: a pin or stand-in hides the order)."""
    import convprobe
    import harness as H
    import ltcgfull
    lf = json.load(open(os.path.join(d, 'ltcgfull.json')))
    mapf = os.path.join(d, 'game.map')
    img, syms = convprobe.dll_image(os.path.join(d, 'game.dll'), mapf)
    objof = ltcgfull.map_objects(mapf)
    prog = json.load(open(os.path.join(ROOT, 'build', 'progress.json')))['files']
    hst = {int(v, 16): s for r in prog.values() for v, s in (r.get('results') or {}).items()}
    tsym, results = {}, {}
    for rel, r in lf['files'].items():
        src = os.path.join(ROOT, rel)
        if not os.path.exists(src):
            continue
        st = {int(v, 16): s for v, s in r.items()}
        for va_s, name in H.find_targets([src]):
            cand = ltcgfull._pick(syms, objof, name, src)
            if len(cand) == 1:
                v = int(va_s, 16)
                tsym[syms[cand[0]]] = (v, cand[0])
                s = st.get(v, '?')
                results['%#010x' % v] = s + ('*' if s != 'MATCH' and hst.get(v) == 'MATCH' else '')
    return [('ltcgfull', False, collect(img, tsym, results), [])]


def collect(img, tsym, results):
    """Per target {our address: (game va, symbol)}: (va, symbol, status, the game's calls, our calls)."""
    import convprobe
    oimg = orig_img()
    recs = []
    nconv = {}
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
    return recs


# ---- --pinned (esc661): callees that need PIN_FUNC / an explicit convention to reach the game's registers ----

_CONV_RE = re.compile(r'@@(?:Y([AGI])|[QAIUEM][A-D]([AEGI])|[SCK]([AGI]))')
_CONV_NAME = {'A': 'cdecl', 'G': 'stdcall', 'I': 'fastcall', 'E': 'thiscall'}


def mangled_conv(nm):
    """(kind, convention) of a decorated name: kind free/member/static, convention cdecl/stdcall/fastcall/thiscall.
    C names: `@F@8` = fastcall, `_F@8` = stdcall, `_F` = cdecl. (None, None) when it cannot be read."""
    if not nm.startswith('?'):
        if nm.startswith('@') and '@' in nm[1:]:
            return 'free', 'fastcall'
        if nm.startswith('_'):
            return 'free', 'stdcall' if '@' in nm else 'cdecl'
        return None, None
    m = _CONV_RE.search(nm)
    if not m:
        return None, None
    if m.group(1):
        return 'free', _CONV_NAME[m.group(1)]
    if m.group(2):
        return 'member', _CONV_NAME[m.group(2)]
    return 'static', _CONV_NAME[m.group(3)]


def pin_names(syms):
    """The f of every PIN_FUNC(f) / cls_m of every PIN_METHOD(cls, m, ..) in a harness map's symbols."""
    out = set()
    for s in syms:
        m = re.search(r'harness_pin_(\w+?)(?:@@|$)', s)
        if m:
            out.add(m.group(1))
    return out


def pin_key(nm):
    """The pin name a decorated function name would have: `?F@@Y..` -> F, `?m@Cls@@Q..` -> Cls_m, `_F` -> F."""
    if nm.startswith('?'):
        parts = nm[1:].split('@@')[0].split('@')
        return '_'.join(reversed(parts[:2])) if len(parts) > 1 else parts[0]
    return nm.lstrip('_@').split('@')[0]


def is_pinned(nm, pins):
    return pin_key(nm) in pins


def pair_votes(sigs, regs):
    """{(a, b): [sites with a set up before b, sites with b before a, sites set aside]} for every pair of GPR
    argument registers, over set-up orders `sigs` (token lists from sig()). A site is set aside (R9b/esc659) when
    one of the two is a stack temp's address (`*`) or is not set up in the slice."""
    out = {}
    g = [r for r in regs if not r.startswith('xmm')]
    for i, a in enumerate(g):
        for b in g[i + 1:]:
            v = [0, 0, 0]
            for sg in sigs:
                if a in sg and b in sg:
                    v[0 if sg.index(a) < sg.index(b) else 1] += 1
                else:
                    v[2] += 1
            out[(a, b)] = v
    return out


def reg_classes(sl, regs):
    """{register: zero/imm/reg/mem/lea/other} for the last write of each argument register in a call's slice."""
    out = {}
    for wr, push, _esp, text in sl:
        if push:
            continue
        mn, _, ops = text.partition(' ')
        src = ops.split(',', 1)[1].strip() if ',' in ops else ''
        dst = ops.split(',', 1)[0].strip()
        if mn == 'xor' and src == dst:
            c = 'zero'
        elif mn == 'lea':
            c = 'lea'
        elif mn != 'mov':
            c = 'other'
        elif '[' in src:
            c = 'mem'
        elif re.match(r'^-?(0x)?[0-9a-f]+$', src):
            c = 'imm'
        else:
            c = 'reg'
        for r in regs:
            if r in wr:
                out[r] = c
    return out


def role_swaps(site_pairs, regs):
    """{(a, b): [swapped, same]} over paired (game slice, our slice) sites: `swapped` = the two registers are set
    up by different kinds of instruction and ours has the kinds crossed (game `xor ecx,ecx; mov eax,esi`, ours
    `xor eax,eax; mov ecx,esi`: our callee takes the two arguments in each other's registers; PickEventCar
    0x5EC40), `same` = different kinds, same registers."""
    out = {}
    g = [r for r in regs if not r.startswith('xmm')]
    for i, a in enumerate(g):
        for b in g[i + 1:]:
            v = [0, 0]
            for osl, nsl in site_pairs:
                oc, nc = reg_classes(osl, (a, b)), reg_classes(nsl, (a, b))
                if len(oc) < 2 or len(nc) < 2 or oc[a] == oc[b]:
                    continue
                if nc == oc:
                    v[1] += 1
                elif nc[a] == oc[b] and nc[b] == oc[a]:
                    v[0] += 1
            out[(a, b)] = v
    return out


def expected_votes(kind, conv, regs):
    """Our order from the declaration alone, for a callee with no site in our builds: `__fastcall F(a, b)` sets
    up b (EDX) and then a (ECX)."""
    if kind == 'free' and conv == 'fastcall' and 'ecx' in regs and 'edx' in regs:
        a, b = [r for r in regs if r in ('ecx', 'edx')]
        return {(a, b): [0, 1, 0] if a == 'ecx' else [1, 0, 0]}
    return {}


def pinned_verdict(kind, conv, pinned, game, ours, conv_diff, swaps=None):
    """(verdict, pair) for one callee from its game and our pair_votes.

    ROLE-SWAP          paired sites set the two registers up with crossed instruction kinds and none with the
                       game's: our callee has the two arguments in each other's registers (role_swaps)
    MEMBER-CANDIDATE   an explicit-convention or pinned free function; every plain game site sets up one register
                       pair in the order opposite to ours (esc659: the first-declared argument before the second,
                       so the second is `this`)
    SWAP-CANDIDATE     the same for a member / LTCG-chosen convention: declaration order (R9), or the owner class
    MIXED              the game's plain sites disagree with each other: scheduling (R9b)
    AGREE              the game's order is ours
    CONV               our callee takes other registers than the game's: fix the convention first
    NO-PLAIN / NO-OURS no plain site on that side
    """
    if conv_diff:
        return 'CONV', ''
    for pr, (sw, same) in sorted((swaps or {}).items()):
        if sw and not same:
            return 'ROLE-SWAP', '%s,%s' % pr
    best = ('NO-PLAIN', '')
    rank = {'NO-PLAIN': 0, 'NO-OURS': 1, 'AGREE': 2, 'MIXED': 3, 'SWAP-CANDIDATE': 4, 'MEMBER-CANDIDATE': 4}
    for pr, (ga, gb, _) in sorted(game.items()):
        if not ga + gb:
            continue
        oa, ob, _ = ours.get(pr, (0, 0, 0))
        name = '%s,%s' % pr
        if ga and gb:
            v = 'MIXED'
        elif not oa + ob:
            v = 'NO-OURS'
        elif (ga > 0) == (oa > ob):
            v = 'AGREE'
        elif oa and ob:
            v = 'MIXED'
        else:
            v = 'MEMBER-CANDIDATE' if kind == 'free' and (pinned or conv in ('fastcall', 'stdcall')) \
                else 'SWAP-CANDIDATE'
        if rank[v] > rank[best[0]]:
            best = (v, name)
    return best


def fmt_votes(v):
    return ' '.join('%s<%s:%d %s<%s:%d' % (a, b, x, b, a, y) + (' (aside %d)' % z if z else '')
                    for (a, b), (x, y, z) in sorted(v.items()) if x + y + z) or '-'


def pinned_scan(res, name2va, conv, names, out_path, top, every=False):
    import convprobe
    oimg = orig_img()
    low = set()
    lp = os.path.join(ROOT, 'build', 'lowprio_tus.txt')
    if os.path.exists(lp):
        low = {ln.strip().replace('\\', '/') for ln in open(lp, encoding='utf-8') if ln.strip()}
    srcva = {v for _, _, recs, _ in res for v, _, _, _, _ in recs}
    info = {}
    paired = defaultdict(list)      # callee va -> [(game slice, our slice)] of index-paired sites
    starred = []                    # --ltcgfull: differing sites of callers that MATCH in their harness
    for rel, stale, recs, pins in res:
        pins = set(pins)
        for v, sname, st, oc, nc in recs:
            og, ng = defaultdict(list), defaultdict(list)
            for c in oc:
                og[c[1]].append(c[2])
            for c in nc:
                if c[2] or name2va.get(c[1]):
                    ng[c[2] or name2va.get(c[1])].append(c[3])
            for t, nl in ng.items():
                if len(og.get(t, ())) == len(nl):
                    paired[t].extend(zip(og[t], nl))
                    cv = conv(t) if st.endswith('*') else None
                    for osl, nsl in (zip(og[t], nl) if cv and len(cv[0]) >= 2 else ()):
                        o, n = sig(osl, *cv), sig(nsl, *cv)
                        sw = [p for p, (x, _) in role_swaps([(osl, nsl)], cv[0]).items() if x]
                        if compare(o, n)[1] is False or sw:
                            starred.append((v, sname, t, names.get(t, ''), 'ROLE-SWAP' if sw else 'ORDER',
                                            '<'.join(o), '<'.join(n)))
            for site, nm, tv, sl, ncv in nc:
                t = tv or name2va.get(nm)
                if not t:
                    continue
                kind, cv_name = mangled_conv(nm)
                pinned = is_pinned(nm, pins)
                if not every and not pinned and cv_name not in ('fastcall', 'stdcall'):
                    continue
                d = info.setdefault(t, {'nm': Counter(), 'pin': set(), 'tus': set(), 'sites': [], 'cdiff': 0,
                                        'callers': {}, 'kind': kind, 'conv': cv_name})
                d['nm'][nm] += 1
                d['tus'].add(rel)
                if pinned:
                    d['pin'].add(rel)
                d['sites'].append((sl, ncv))
                d['callers'][v] = st
    sites = all_orig_sites()
    cache = {}
    rows = []
    for t, d in info.items():
        cv = conv(t)
        if not cv:
            continue
        gregs = [r for r in cv[0] if not r.startswith('xmm')]
        if len(gregs) < 2:
            continue
        gs = [orig_site_sig(oimg, s, cv[0], cv[1], cache) for s in sites.get(t, [])]
        gs = [x for x in gs if x is not None]
        game = pair_votes(gs, cv[0])
        osigs, cdiff = [], 0
        for sl, ncv in d['sites']:
            if ncv and sorted(ncv[0]) != sorted(cv[0]):
                cdiff += 1
            else:
                osigs.append(sig(sl, *cv))
        ours = pair_votes(osigs, cv[0])
        if not any(a + b for a, b, _ in ours.values()):
            ours.update(expected_votes(d['kind'], d['conv'], cv[0]))
        verdict, pair = pinned_verdict(d['kind'], d['conv'], bool(d['pin']), game, ours,
                                       cdiff and not osigs, role_swaps(paired.get(t, ()), cv[0]))
        nmc = sorted(v for v, st in d['callers'].items() if st != 'MATCH')
        star = {v for v, st in d['callers'].items() if st.endswith('*')}
        rows.append((verdict, pair, t, names.get(t, d['nm'].most_common(1)[0][0]), d['nm'].most_common(1)[0][0],
                     '%s %s' % (d['kind'], d['conv']), 'PIN' if d['pin'] else '', 'src' if t in srcva else 'standin',
                     '+'.join(cv[0]), cv[1], len(gs), fmt_votes(game), fmt_votes(ours), cdiff, len(d['callers']),
                     ' '.join('%#x%s' % (x, '*' if x in star else '') for x in nmc),
                     'lowprio' if d['tus'] <= low else '',
                     ' '.join(sorted(d['tus']))))
    order = {'ROLE-SWAP': -1, 'MEMBER-CANDIDATE': 0, 'SWAP-CANDIDATE': 1, 'MIXED': 2, 'CONV': 3, 'NO-OURS': 4, 'AGREE': 5, 'NO-PLAIN': 6}
    rows.sort(key=lambda r: (order[r[0]], r[16], -len(r[15].split()), r[2]))
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    with open(out_path, 'w', encoding='utf-8') as f:
        f.write('verdict\tpair\tcallee\tname\tour_symbol\tdeclared\tpin\tbody\tgame_regs\tstack_slots\tgame_sites\t'
                'game_order\tour_order\tour_conv_diff_sites\tcallers\tnonmatching_callers\tlowprio\ttus\n')
        for r in rows:
            f.write('\t'.join('%#x' % r[i] if i == 2 else str(x) for i, x in enumerate(r)) + '\n')
    cnt = Counter(r[0] for r in rows)
    print('%d %s callees with >= 2 GPR argument registers in the game'
          % (len(rows), 'paired' if every else 'pinned / explicit-convention'))
    print('verdicts: ' + ', '.join('%s %d' % (k, cnt[k]) for k in sorted(cnt, key=order.get)))
    for r in rows[:top]:
        if order[r[0]] > 1:
            break
        print('%-16s %#08x %-34s %s %s %s regs=%s %s' % (r[0], r[2], r[3][:34], r[5], r[6], r[7], r[8], r[16]))
        print('      game: %s' % r[11])
        print('      ours: %s' % r[12])
        print('      NONMATCHING callers: %s' % (r[15] or '-'))
    print('rows -> %s' % os.path.relpath(out_path, ROOT))
    if starred:
        sp = out_path.replace('.tsv', '_sites.tsv')
        with open(sp, 'w', encoding='utf-8') as f:
            f.write('caller\tcaller_symbol\tcallee\tcallee_name\tkind\tgame_order\tour_order\n')
            for r in sorted(starred):
                f.write('%#x\t%s\t%#x\t%s\t%s\t%s\t%s\n' % r)
        print('%d call sites with another register set-up order / crossed roles in %d functions that MATCH in '
              'their harness and differ here -> %s' % (len(starred), len({r[0] for r in starred}),
                                                        os.path.relpath(sp, ROOT)))


# ---- --open (m45x): argument order per callee of the open functions, pushes and registers together ----

def tok_info(sl, regs, nslots):
    """{argument token: (position in the slice, class)} for one call; class as reg_classes(), pushes included.
    `early` = the value does not depend on a memory read or an ESP address in the slice, so only the declaration
    (and the scheduler's successor count) places it."""
    out = {}
    cls = reg_classes(sl, regs)
    for n, (wr, push, _esp, _) in enumerate(sl):
        for r in regs:
            if r in wr and not push:
                out[r] = (n, cls.get(r, 'other'))
    pushes = [n for n, s in enumerate(sl) if s[1]]
    for m, n in enumerate(reversed(pushes[-nslots:] if nslots else [])):
        op = sl[n][3].partition(' ')[2]
        out['s%d' % (m + 1)] = (n, 'mem' if '[' in op else 'imm' if re.match(r'^-?(0x)?[0-9a-f]+$', op) else 'reg')
    return out


def order_votes(infos, clean):
    """{(a, b): [a first, b first]} over all token pairs but two pushes (their order is the ABI's). `clean`: only
    sites where neither token reads memory (a load goes first by its +32 priority)."""
    out = defaultdict(lambda: [0, 0])
    for inf in infos:
        ts = sorted(inf)
        for i, a in enumerate(ts):
            for b in ts[i + 1:]:
                if a[0] == 's' and a[1:].isdigit() and b[0] == 's' and b[1:].isdigit():
                    continue
                if clean and ('mem' in (inf[a][1], inf[b][1])):
                    continue
                out[(a, b)][0 if inf[a][0] < inf[b][0] else 1] += 1
    return out


def open_scan(res, name2va, conv, names, openset, out_path, top):
    """Rows (callee, token pair): the order all the game's callers use against ours, for every callee of a function
    in `openset`. WRONG? = ours (clean sites of every caller) and the game (clean sites) prefer opposite orders;
    LOCAL = they agree in general and only the open caller's site differs (scheduling, or the values); FREE = no
    differing pair, `free` = few game sites, so the declaration was chosen from the callee alone."""
    oimg = orig_img()
    sites, cache = all_orig_sites(), {}
    ours, diffs, sym, openc, allc = defaultdict(list), defaultdict(Counter), {}, defaultdict(set), defaultdict(set)
    count = defaultdict(set)
    for _rel, _stale, recs, _pins in res:
        for v, _s, st, oc, nc in recs:
            og, ng = defaultdict(list), defaultdict(list)
            for c in oc:
                og[c[1]].append(c)
            for c in nc:
                t = c[2] or name2va.get(c[1])
                if t:
                    ng[t].append(c)
            for t, ol in og.items():
                cv = conv(t)
                if not cv or not cv[0] or len(cv[0]) + cv[1] < 2:
                    continue
                allc[t].add(v)
                if v in openset:
                    openc[t].add(v)
                nl = ng.get(t, [])
                for c in nl:
                    sym[t] = c[1]
                    if c[4] and sorted(c[4][0]) == sorted(cv[0]):
                        ours[t].append(tok_info(c[3], *cv))
                if v not in openset:
                    continue
                if len(ol) != len(nl):
                    count[t].add(v)
                    continue
                for o, n in zip(ol, nl):
                    a, b = tok_info(o[2], *cv), tok_info(n[3], *cv)
                    for p in set(order_votes([a], False)) & set(order_votes([b], False)):
                        if (a[p[0]][0] < a[p[1]][0]) != (b[p[0]][0] < b[p[1]][0]):
                            diffs[t][(p, v)] += 1
    rows = []
    for t in openc:
        cv = conv(t)
        g = []
        for s in sites.get(t, []):
            f = oimg.starts[bisect.bisect_right(oimg.starts, s) - 1]
            if f not in cache:
                fi = oimg.func(f)
                cache[f] = {c[0]: c[2] for c in calls_of(fi)} if fi else {}
            if s in cache[f]:
                g.append(tok_info(cache[f][s], *cv))
        gc, ga, oc_, oa = order_votes(g, True), order_votes(g, False), order_votes(ours[t], True), order_votes(ours[t], False)
        head = (t, names.get(t, sym.get(t, '?')), sym.get(t, '-'), '+'.join(cv[0]), cv[1], len(g), len(allc[t]))
        pd = defaultdict(list)
        for (p, v), n in diffs[t].items():
            pd[p].append('%#x:%d' % (v, n))
        for p, vs in pd.items():
            a, b, c, d = gc[p] + oc_[p]
            wrong = (a - b) * (c - d) < 0
            rows.append(('WRONG?' if wrong else 'LOCAL',) + head +
                        ('%s<%s' % p, '%d:%d' % (a, b), '%d:%d' % (c, d), '%d:%d' % tuple(ga[p]),
                         '%d:%d' % tuple(oa[p]), ' '.join(sorted(vs)), ''))
        if not pd:
            rows.append(('FREE',) + head + ('-', '', '', '', '', ' '.join('%#x' % v for v in sorted(openc[t])),
                                            'free' if len(allc[t]) <= 3 else ''))
    order = {'WRONG?': 0, 'LOCAL': 1, 'FREE': 2}
    rows.sort(key=lambda r: (order[r[0]], r[7], r[1]))
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    with open(out_path, 'w', encoding='utf-8') as f:
        f.write('verdict\tcallee\tname\tour_symbol\tregs\tslots\tgame_sites\tsrc_callers\tpair\tgame_clean\tours_clean\t'
                'game_all\tours_all\topen_callers\tnote\n')
        for r in rows:
            f.write('\t'.join('%#x' % x if i == 1 else str(x) for i, x in enumerate(r)) + '\n')
    print('%d open functions, %d callees with >= 2 arguments, one in a register' % (len(openset), len(openc)))
    print('verdicts: ' + ', '.join('%s %d' % kv for kv in Counter(r[0] for r in rows).items()))
    for r in rows[:top]:
        print('%-7s %#08x %-32s %s/%d sites %d/%d %-9s game %s ours %s (all %s / %s) %s'
              % (r[0], r[1], r[2][:32], r[4], r[5], r[6], r[7], r[8], r[9], r[10], r[11], r[12], r[13]))
    print('rows -> %s' % os.path.relpath(out_path, ROOT))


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
    xb = Xbe(repo_paths.orig('default.xbe'))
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
    ap.add_argument('--pinned', action='store_true',
                    help='(esc661) callees pinned with PIN_FUNC/PIN_METHOD or declared __fastcall/__stdcall: the '
                         "game's set-up order per register pair over its plain sites vs ours, verdict "
                         'MEMBER-CANDIDATE etc. -> build/reports/argorder_pinned.tsv')
    ap.add_argument('--all-callees', action='store_true',
                    help='with --pinned: the same verdicts for every callee, pinned or not (SWAP-CANDIDATE = R9 / '
                         'esc149 leads) -> build/reports/argorder_allcallees.tsv')
    ap.add_argument('--open', nargs='?', const=os.path.join(ROOT, 'build', 'progress.json'), metavar='PROGRESS_JSON',
                    help='(m45x) argument order (registers and pushes) of every callee of the functions that do not match '
                         'in this progress.json, against all its game call sites -> build/reports/argorder_open.tsv')
    ap.add_argument('--ltcgfull', nargs='?', const='build/ltcgfull', metavar='DIR',
                    help='the --pinned --all-callees verdicts on a whole-program link (tools/ltcgfull.py output, '
                         'default build/ltcgfull): real callees, final conventions; callers marked `*` MATCH in '
                         'their harness and differ here -> build/reports/argorder_ltcgfull.tsv')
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
    if a.ltcgfull:
        res = ltcgfull_res(os.path.join(ROOT, a.ltcgfull))
        a.pinned = a.all_callees = True
    elif a.jobs > 1 and len(jobs) > 1:
        import multiprocessing
        with multiprocessing.Pool(a.jobs) as pool:
            res = pool.map(tu_job, jobs, chunksize=4)
    else:
        res = [tu_job(j) for j in jobs]

    # our callee symbol -> original VA: targets themselves, then votes from same-length call sequences
    votes = defaultdict(Counter)
    for rel, stale, recs, _pins in res:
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

    if a.open:
        led = json.load(open(a.open))['files']
        opens = {int(v, 16) for f, r in led.items() if not f.startswith('eaonline')
                 for v, s in (r.get('results') or {}).items() if s != 'MATCH'}
        open_scan(res, name2va, conv, sym_names(), opens,
                  a.out if a.out != ap.get_default('out') else os.path.join(ROOT, 'build', 'reports', 'argorder_open.tsv'),
                  a.top)
        return

    if a.pinned:
        out = a.out if a.out != ap.get_default('out') else os.path.join(
            ROOT, 'build', 'reports', 'argorder_ltcgfull.tsv' if a.ltcgfull else
            'argorder_allcallees.tsv' if a.all_callees else 'argorder_pinned.tsv')
        pinned_scan(res, name2va, conv, sym_names(), out, a.top, a.all_callees)
        return

    want = int(a.callee, 16) if a.callee else None
    pairs = defaultdict(list)   # callee va -> [(tu, caller va, status, orig site, our site, osig, nsig, stale, osl, nsl)]
    unpaired = Counter()
    for rel, stale, recs, _pins in res:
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

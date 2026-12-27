"""(esc676) ALIGN_NEED() audit: is each harness stand-in's 8-aligned-object claim backed by the game's callee?

usage: python tools/alignneed.py [tu-substr ..] [--all] [--out F]

(Not to be confused with tools/alignaudit.py, esc34's per-target frame-class audit of a TU's harness build.)

ALIGN_NEED() (harness/common/align.h) makes a stand-in W: "the game's function holds an 8-aligned object, so its
aligned callers pad for it". A wrong one pads the frames of its callers up to two levels up (esc675: FindBankSound
0x1C99D0 in audio/trafficaudio, 0x145F60 142 -> 65). No compile: stand-in -> game VA through tools/standinaudit.py's
resolver, the game's frame through tools/alignscan.py. One row per (stand-in, file):

  BACKED    the game's function has an EBP frame / `and esp` / a dead `push ecx` pad: it holds an aligned object
  CALLEE    plain frame, but it calls (aligned) a function with such a frame: NEED by depth 1; note that
            ALIGN_NEED makes the stand-in W, which also counts towards a provider's four (weaker claim)
  UNBACKED  plain frame, no pad, no such callee: nothing in the game's function shows an aligned object
  NOVA      no game address found for the stand-in

Columns: callers A/m = the game's direct call sites that reach it with esp 8-aligned / misaligned (under the
caller's own entry assumption; a NEED callee of aligned callers shows only A), frame = its first `sub esp`,
nm = NONMATCHING functions of the TUs that link the stand-in. UNBACKED is a candidate list, not a verdict: a
deleted double leaves no trace in the callee (the header's W definition), so try each removal on its TU with
tools/tuscore.py --save/--cmp and keep it only with 0 lost (esc676: of 10 removals tried, 8 were neutral and 2 lost a
MATCH, 0x2A5D0 and 0xD1440: the stand-in was one of the four W of a provider; docs/research/batches/esc676.md).
Lowprio TUs (build/lowprio_tus.txt) are skipped unless --all.
"""
import argparse
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import alignscan  # noqa: E402
import standinaudit as sa  # noqa: E402

ROOT = sa.ROOT
NEED_RE = re.compile(r'(?<![A-Z_])ALIGN_NEED\s*\(\s*\)')


def has_need(body):
    """True if a stand-in body carries ALIGN_NEED() itself (CONV_ALIGN_NEED is a different, src-side claim)."""
    return bool(NEED_RE.search(body))


def classify(kind, pad, wcallees, va):
    if va is None:
        return 'NOVA'
    if kind in alignscan.ALIGN_W_KINDS or pad:
        return 'BACKED'
    return 'CALLEE' if wcallees else 'UNBACKED'


def first_sub(va):
    for i in alignscan.insns(va)[:12]:
        if i.mnemonic == 'sub' and i.op_str.startswith('esp,'):
            return i.op_str.split(',')[1].strip()
        if i.mnemonic == 'call':
            break
    return '-'


def game_row(va, cidx):
    r = alignscan.analyse(va, cidx)
    if r is None:
        return None
    wc = []
    for t in sorted({t for _, t, c in r['calls'] if t and c in ('A', 'T')}):
        st = alignscan.simulate(t)
        if st and (st['kind'] in alignscan.ALIGN_W_KINDS or st['pad']):
            wc.append('%#x' % t)
    na = nm = 0
    for c in sorted({c for c, _ in cidx.get(va, [])}):
        rc = alignscan.analyse(c, cidx)
        for x in (rc['calls'] if rc else ()):
            if x[1] == va:
                na += x[2] == 'A'
                nm += x[2] == 'm'
    return {'kind': r['kind'], 'pad': r['pad'], 'mode': r['mode'], 'wc': wc, 'na': na, 'nm': nm,
            'frame': first_sub(va)}


def lowprio():
    p = os.path.join(ROOT, 'build', 'lowprio_tus.txt')
    if not os.path.exists(p):
        return set()
    return {ln.strip().replace('\\', '/') for ln in open(p, encoding='utf-8') if ln.strip()}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('tu', nargs='*')
    ap.add_argument('--all', action='store_true', help='include lowprio TUs')
    ap.add_argument('--out')
    args = ap.parse_args()
    sfuncs, _ = sa.symbols()
    names = {}
    for va, n in sfuncs.items():
        names.setdefault(n, set()).add(va)
        names.setdefault(n.split('::')[-1], set()).add(va)
    sf = sa.src_functions(set())
    for va, (n, tu, a) in sf.items():
        if n:
            names.setdefault(n, set()).add(va)
            names.setdefault(n.split('::')[-1], set()).add(va)
    dvas = sa.decl_vas()
    led = json.load(open(os.path.join(ROOT, 'build', 'progress.json')))['files']
    cidx = alignscan.callers_index_cached()
    low = set() if args.all else lowprio()
    rows, gcache = {}, {}
    for src in sa.files('src/**/*.cpp'):
        rs = sa.rel(src)
        if rs in low or (args.tu and not any(t.replace('\\', '/') in rs for t in args.tu)):
            continue
        cases = sa.tu_case_files(src)
        hfiles = sa.harness_closure(cases)
        res = led.get(os.path.relpath(src, os.path.join(ROOT, 'src')), {}).get('results', {})
        nmv = sorted(int(v, 16) for v in res if res[v] != 'MATCH')
        fdefs = {}
        for p in hfiles:
            if sa.rel(p).startswith('harness/common/'):
                continue
            fdefs[p] = list(sa.iter_defs(p))
        for p, defs in fdefs.items():
            fnamed = None
            for dd in defs:
                if not has_need(dd['body']):
                    continue
                if fnamed is None:
                    fnamed = sa.file_named_vas(defs)
                va, how = sa.standin_va(dd, dvas, names, *fnamed)
                if va is not None and va not in gcache:
                    gcache[va] = game_row(va, cidx)
                g = gcache.get(va) if va is not None else None
                e = rows.setdefault((dd['name'], va, sa.rel(p), dd['line']), {'g': g, 'tus': {}, 'how': how})
                e['tus'][rs[4:]] = nmv
    out = []
    for (n, va, f, line), e in rows.items():
        g = e['g']
        cls = classify(g['kind'], g['pad'], g['wc'], va) if g else 'NOVA'
        nmall = sorted({v for vs in e['tus'].values() for v in vs})
        out.append((cls, n, '%#x' % va if va else '-', (sfuncs.get(va) or (sf.get(va) or ('',))[0] or '-') if va else '-',
                    g['kind'] if g else '-', 'yes' if g and g['pad'] else 'no', g['frame'] if g else '-',
                    g['mode'] if g else '-', ' '.join(g['wc']) if g and g['wc'] else '-',
                    '%d/%d' % (g['na'], g['nm']) if g else '-', len(nmall), '%s:%d' % (f, line),
                    ' '.join(sorted(e['tus']))))
    order = {'UNBACKED': 0, 'CALLEE': 1, 'NOVA': 2, 'BACKED': 3}
    out.sort(key=lambda r: (order[r[0]], -r[10], r[11]))
    path = args.out or os.path.join(ROOT, 'build', 'reports', 'alignneed.tsv')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8') as fo:
        fo.write('class\tstandin\tva\tgame_name\tgame_kind\tpad\tframe\tmode\tw_callees\tcallers_A/m\tnm\tdefined\ttus\n')
        for r in out:
            fo.write('\t'.join(str(x) for x in r) + '\n')
    cnt = {}
    for r in out:
        cnt[r[0]] = cnt.get(r[0], 0) + 1
    print('%d ALIGN_NEED stand-ins: %s -> %s' % (len(out), ' '.join('%s=%d' % kv for kv in sorted(cnt.items())),
                                                 sa.rel(path)))
    for r in out:
        if r[0] == 'UNBACKED' and r[10]:
            print('%-8s %-34s %-9s frame=%-5s callers A/m=%-6s nm=%-2d %s' % (r[0], r[1][:34], r[2], r[6], r[9], r[10], r[11]))


if __name__ == '__main__':
    main()

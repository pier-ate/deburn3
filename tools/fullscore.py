"""Harness score vs whole-program score of every harness-NONMATCHING function (esc673).

A function that scores better in the whole-program link (ltcgfull) than in its harness has an unfaithful harness:
a stand-in differs from the real callee in a way the caller's code depends on (0x19A7C0: the ShadowDrawSegments
stand-in stored its pointer arguments; 27 in the harness, MATCH in ltcgfull; with the real body linked into the
harness both 0x19A7C0 and 0x19A3E0 MATCH). Tuning such a function against its harness chases the stand-in.

Reads a finished ltcgfull output dir (game.dll + game.map; $B3_LTCGFULL_OUT or build/ltcgfull) and the last
harness builds (build/harness/src__*/case.dll + case.map); no compile. Classes:
  FULL-MATCH    MATCH in ltcgfull, not in the harness (fix the harness: link the real callee bodies)
  FULL-BETTER   lower score in ltcgfull (the harness context is further from the game than the real one)
  FULL-WORSE    higher score in ltcgfull (expected while callers/callees are undecompiled; listed with --worse)
Run it right after tools/ltcgfull.py, before the output dir is deleted.

usage: [B3_LTCGFULL_OUT=build/ltcgfull_x] python tools/fullscore.py [--tu S ..] [--worse] [--lowprio] [--out F]
Writes build/reports/fullscore.tsv. ~1 min.
"""
import argparse
import json
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
import harness  # noqa: E402
import ltcgfull  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = harness.ROOT


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--tu', nargs='*', default=[])
    ap.add_argument('--worse', action='store_true')
    ap.add_argument('--lowprio', action='store_true')
    ap.add_argument('--out', default=os.path.join(ROOT, 'build', 'reports', 'fullscore.tsv'))
    a = ap.parse_args()
    out_dir = ltcgfull.OUT
    dll, mapf = os.path.join(out_dir, 'game.dll'), os.path.join(out_dir, 'game.map')
    if not os.path.exists(dll):
        sys.exit('no %s: run tools/ltcgfull.py first' % dll)
    low = set()
    lp = os.path.join(ROOT, 'build', 'lowprio_tus.txt')
    if os.path.exists(lp) and not a.lowprio:
        low = {line.strip().replace('\\', '/')[4:] if line.strip().replace('\\', '/').startswith('src/')
               else line.strip().replace('\\', '/') for line in open(lp) if line.strip()}
    orig = Xbe(repo_paths.orig('default.xbe'))
    orig_starts = harness.original_function_starts()
    orig_img = (orig.base, orig.base + orig.hdr['size_image'])
    fbase, ftva, ftext = harness.pe_text(dll)
    fsyms = harness.map_symbols(mapf)
    fstarts = sorted(set(fsyms.values()))
    fobj = ltcgfull.map_objects(mapf)
    fimg = (fbase, fbase + 0x1000000)

    ledger = json.load(open(os.path.join(ROOT, 'build', 'progress.json')))
    tus = ledger.get('files') or ledger
    rows = []
    for rel, entry in sorted(tus.items()):
        if not isinstance(entry, dict) or 'results' not in entry:
            continue
        relp = rel.replace('\\', '/')
        if (a.tu and not any(t in relp for t in a.tu)) or relp in low:
            continue
        bad = {int(k, 16) for k, v in entry['results'].items() if v not in ('MATCH', 'symbol not found')}
        if not bad:
            continue
        hd = os.path.join(ROOT, 'build', 'harness', 'src__' + os.path.splitext(relp)[0].replace('/', '__'))
        hdll, hmap = os.path.join(hd, 'case.dll'), os.path.join(hd, 'case.map')
        if not os.path.exists(hdll) or not os.path.exists(hmap):
            continue
        hbase, htva, htext = harness.pe_text(hdll)
        hsyms = harness.map_symbols(hmap)
        hstarts = sorted(set(hsyms.values()))
        himg = (hbase, hbase + 0x1000000)
        src = os.path.join(ROOT, 'src', relp)      # the ledger's keys are relative to src/
        for va_s, name in harness.find_targets([src]):
            va = int(va_s, 16)
            if va not in bad:
                continue
            o_end = next((f for f in orig_starts if f > va), None)
            o = harness.func_insns(harness.orig_code(orig, va, o_end), va, o_end)
            hc = [s for s in hsyms if name in s]
            if len(hc) > 1 and name in hsyms:
                hc = [name]
            fc = ltcgfull._pick(fsyms, fobj, name, src)
            if len(hc) != 1 or len(fc) != 1:
                continue
            hv, fv = hsyms[hc[0]], fsyms[fc[0]]
            try:
                hs = harness.score(o, harness.func_insns(htext[hv - htva:], hv,
                                                         next((v for v in hstarts if v > hv), None)), orig_img, himg)
                fs = harness.score(o, harness.func_insns(ftext[fv - ftva:], fv,
                                                         next((v for v in fstarts if v > fv), None)), orig_img, fimg,
                                   (fbase, fbase + 0x1000))     # undefined symbols: wildcards, as in ltcgfull.py
            except Exception:  # noqa: BLE001
                continue
            if fs == hs:
                continue
            cls = 'FULL-MATCH' if fs == 0 else 'FULL-BETTER' if fs < hs else 'FULL-WORSE'
            rows.append((cls, relp, va, name, hs, fs))
    order = {'FULL-MATCH': 0, 'FULL-BETTER': 1, 'FULL-WORSE': 2}
    rows.sort(key=lambda r: (order[r[0]], r[5] - r[4], r[2]))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, 'w', encoding='utf-8') as f:
        f.write('class\ttu\tva\tname\tharness_score\tfull_score\n')
        for r in rows:
            f.write('%s\t%s\t%#x\t%s\t%d\t%d\n' % r)
    cnt = {}
    for r in rows:
        cnt[r[0]] = cnt.get(r[0], 0) + 1
    print('%s -> %s' % (' '.join('%s=%d' % kv for kv in sorted(cnt.items())) or 'no differences',
                        os.path.relpath(a.out, ROOT)))
    for r in rows:
        if r[0] != 'FULL-WORSE' or a.worse:
            print('%-11s %-40s %#08x harness=%-5d full=%-5d %s' % (r[0], r[1][:40], r[2], r[4], r[5], r[3][:50]))


if __name__ == '__main__':
    main()

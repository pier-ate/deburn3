"""(f1d) XMM registers kept live across a call: game vs our last harness build, per NONMATCHING function.

usage: python tools/xmmkeep.py [tu-substr ..] [--all] [--lowprio] [--min-score N]

The w14d signature (0x1073E0: ours keeps a vector in XMM6 across a plain call, the game reloads it from its
stack slot): for every call of a function, the XMM registers written before it and read after it with no write in
between (a linear scan of the instruction list, so approximate). Rows where ours keeps a register live across more
calls than the game does (KEEP) or the game keeps a register ours does not (LOSE), with the sorted per-call
counts. Act on KEEP rows: make the callee `extern inline` (esc514 COMDAT form; `extern inline
__declspec(noinline)` in a stand-in) and re-score. No compile; reads build/harness/src__<tu>.
-> build/reports/xmmkeep.tsv
"""
import csv
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import callsiteaudit as ca  # noqa: E402
import dllcmp  # noqa: E402
import harness  # noqa: E402
import repo_paths  # noqa: E402
import tuscore  # noqa: E402

ROOT = repo_paths.ROOT


def xmm_across(ins, md_name):
    """Set of (call index, xmm name) kept live across the call."""
    out = set()
    n = len(ins)
    written = set()
    calls = []
    for i, x in enumerate(ins):
        try:
            rd, wr = x.regs_access()
        except Exception:
            rd, wr = [], []
        rn = [x.reg_name(r) for r in rd]
        wn = [x.reg_name(r) for r in wr]
        ins[i]._rw = (rn, wn)
    for i, x in enumerate(ins):
        rn, wn = x._rw
        for r in wn:
            if r.startswith('xmm'):
                written.add(r)
        if x.mnemonic == 'call':
            for r in written:
                for j in range(i + 1, n):
                    rr, ww = ins[j]._rw
                    if r in rr:
                        out.add((i, r))
                        break
                    if r in ww:
                        break
                    if ins[j].mnemonic == 'ret':
                        break
    return out


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    allf = '--all' in sys.argv
    lowprio = '--lowprio' in sys.argv
    low = set()
    p = os.path.join(ROOT, 'build', 'lowprio_tus.txt')
    if os.path.exists(p) and not lowprio:
        low = set(l.strip() for l in open(p) if l.strip())
    rows = []
    srcdir = os.path.join(ROOT, 'src')
    tus = []
    for dp, _dn, fn in os.walk(srcdir):
        for f in fn:
            if f.endswith('.cpp'):
                rel = os.path.relpath(os.path.join(dp, f), srcdir).replace('\\', '/')
                if 'src/' + rel in low:
                    continue
                if args and not any(a in rel for a in args):
                    continue
                tus.append(rel)
    for tu in sorted(tus):
        d = tuscore.default_dir(tu)
        if not os.path.isdir(d):
            continue
        try:
            ann = [a for a in ca.annotated(tu) if a[3] or allf]
            if not ann:
                continue
            dll, mapf = dllcmp.locate(d)
            base, tva, text = harness.pe_text(dll)
            syms = harness.map_symbols(mapf)
            sstarts = sorted(set(syms.values()))
        except Exception as e:  # noqa: BLE001
            continue
        img = (base, base + 0x1000000)
        for va, deco, name, nm in ann:
            c = tuscore.candidates(syms, deco, name)
            if len(c) != 1:
                continue
            v = syms[c[0]]
            try:
                o, oimg = dllcmp.game_insns(va)
                ins = harness.func_insns(text[v - tva:], v, next((s for s in sstarts if s > v), None))
                sc = harness.score(o, ins, oimg, img)
            except Exception:  # noqa: BLE001
                continue
            if not sc:
                continue
            go = xmm_across(o, 'g')
            ou = xmm_across(ins, 'o')
            gr = sorted(set(r for _, r in go))
            orr = sorted(set(r for _, r in ou))
            ncall_g = len(set(i for i, _ in go))
            ncall_o = len(set(i for i, _ in ou))
            kind = ''
            if set(orr) - set(gr) or ncall_o > ncall_g:
                kind = 'KEEP'
            elif set(gr) - set(orr) or ncall_g > ncall_o:
                kind = 'LOSE'
            if not kind:
                continue
            rev = {}
            for s, a in syms.items():
                rev.setdefault(a, s)
            callees = []
            for i, r in sorted(ou):
                t = ins[i].op_str
                try:
                    a = int(t, 16)
                    nm_ = rev.get(a, t)
                except ValueError:
                    nm_ = t
                callees.append('%s@%s' % (nm_.split('@')[0].lstrip('?'), r))
            rows.append((kind, sc, '0x%X' % va, name, tu, ','.join(gr), ','.join(orr), ncall_g, ncall_o,
                         ' '.join(dict.fromkeys(callees))[:200]))
    rows.sort(key=lambda r: (r[0], r[1]))
    outp = os.path.join(ROOT, 'build', 'reports', 'xmmkeep.tsv')
    with open(outp, 'w', newline='') as f:
        w = csv.writer(f, delimiter='\t')
        w.writerow(['kind', 'score', 'va', 'name', 'tu', 'game_regs', 'our_regs', 'game_calls', 'our_calls', 'our_callees@reg'])
        w.writerows(rows)
    for r in rows:
        print('\t'.join(str(x) for x in r))
    print('->', outp)


if __name__ == '__main__':
    main()

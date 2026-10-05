"""esc27: run a TU's harness under the game-equivalent inliner settings of each program-size bracket.
c2 adjusts -inlT/-inlfcsw by the whole program's IL size N (ltcg-matching.md 'Inliner thresholds'); a harness
(N <= 50k) gets T+15, fcsw+10, so the game's bracket b is emulated with T_b-15, fcsw_b-10.
usage: python research/esc27/brackets.py 0x<va> [...]"""
import os, re, subprocess, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
B = [('DRiver', 'drv'), ('G0<=50k', None), ('G1<=100k', (69, 25)), ('G2<=500k', (64, 20)), ('G3<=1.5M', (56, 20)),
     ('G4<=2.5M', (54, 20)), ('G5>2.5M', (49, 20))]
sel = sys.argv[sys.argv.index('--b') + 1].split(',') if '--b' in sys.argv else None
vas = [a for a in sys.argv[1:] if a.startswith('0x')]
for va in vas:
    for name, tf in B:
        if sel and name[:2] not in sel:
            continue
        flags = '' if tf == 'drv' else '/d2:-inlT74' if tf is None else f'"/d2:-inlT{tf[0]} -inlfcsw{tf[1]}"'
        env = dict(os.environ, HARNESS_LINKFLAGS=flags, HARNESS_CALLCOUNT='1')
        r = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'tryfn.py'), va, '--quiet'],
                           capture_output=True, text=True, env=env, cwd=ROOT)
        out = r.stdout + r.stderr
        st = re.findall(r'(0x[0-9a-f]{8}) \S+: (MATCH|differs)', out)
        cc = {a: (int(x), int(y)) for a, x, y in re.findall(r'(0x[0-9a-f]{8}) \S+: \w+  calls (\d+)/(\d+)', out)}
        dev = sum(abs(x - y) for x, y in cc.values())
        tc = next((f'{x}/{y}' for a, (x, y) in cc.items() if int(a, 16) == int(va, 16)), '?')
        tot = re.findall(r'\d+/\d+ matched', out)
        tgt = [s for a, s in st if int(a, 16) == int(va, 16)]
        miss = ','.join(a[4:] for a, s in st if s != 'MATCH')
        print(f'{va} {name:<9} {tot[-1] if tot else "FAIL"} calldev={dev} target={tgt[0] if tgt else "?"} calls={tc} miss={miss}', flush=True)

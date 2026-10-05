"""esc27: harness --score of target VAs under several /d2: settings. usage: score.py 0x<va>... -- "<flags>" ..."""
import os, sys, glob, subprocess
sys.path.insert(0, 'tools')
import harness, tryfn
i = sys.argv.index('--'); vas, sets = sys.argv[1:i], sys.argv[i + 1:]
for va in vas:
    src = tryfn.find_src(int(va, 16))
    rel = os.path.splitext(os.path.relpath(src, os.path.join(harness.ROOT, 'src')))[0]
    cases = [src] + sorted(glob.glob(os.path.join(harness.ROOT, 'harness', rel + '.*.cpp')))
    row = []
    for s in sets:
        env = dict(os.environ, HARNESS_LINKFLAGS=s)
        r = subprocess.run([sys.executable, 'tools/harness.py', *cases, '--flags', tryfn.FLAGS, '--score', va],
                           capture_output=True, text=True, env=env)
        row.append((s or 'driver', (r.stdout.strip().splitlines() or ['?'])[-1]))
    print(va, row, flush=True)

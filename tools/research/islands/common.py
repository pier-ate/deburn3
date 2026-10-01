import csv, sys, os, collections
sys.path.insert(0, r'C:\Users\user\Projects\burnout3recomp\tools')
from xbe import Xbe
ROOT = r'C:\Users\user\Projects\burnout3recomp'
X = Xbe(os.path.join(ROOT, 'orig', 'default.xbe'))
T = [s for s in X.sections if s['name'] == '.text'][0]
TB = X.d[T['raw']:T['raw'] + T['rsize']]
TVA = T['va']
def byte(va): return TB[va - TVA]
def rd(va, n): return TB[va - TVA: va - TVA + n]
def load_funcs():
    out = []
    for r in csv.DictReader(open(os.path.join(ROOT, 'build/map/functions.csv'))):
        if r['section'] != '.text': continue
        out.append(dict(va=int(r['va'], 16), size=int(r['size']), name=r['name'], src=r['source'],
                        ncallers=int(r['n_callers']), ncallees=int(r['n_callees']), thunk=r['thunk'] == '1'))
    out.sort(key=lambda f: f['va'])
    return out
def load_calls():
    c = []
    for r in csv.DictReader(open(os.path.join(ROOT, 'build/map/calls.csv'))):
        c.append((int(r['caller_va'], 16), int(r['callee_va'], 16), int(r['site_va'], 16)))
    return c
def load_hits(path=None):
    path = path or os.path.join(ROOT, 'build/agent_islands/allhits.csv')
    h = []
    for r in csv.DictReader(open(path)):
        h.append(dict(va=int(r['address'], 16), sym=r['symbol'], lib=r['lib'], member=r['member'], size=int(r['size']), occ=int(r['occurrences'])))
    return h

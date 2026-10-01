from common import *
F = load_funcs()
# filter artifacts
def artifact(f):
    n=f['name']
    return 'caseD' in n or n.startswith('__break') or f['thunk'] or n.startswith('switchD')
G=[f for f in F if not artifact(f)]
print(len(F), len(G))
# per function: aligned? preceding gap
prev_end=TVA
rows=[]
for f in G:
    gap = f['va']-prev_end
    g = rd(prev_end, gap) if gap>0 else b''
    kind = 'none' if gap==0 else ('cc' if set(g)<={0xcc} else ('nop' if set(g)<={0x90} else ('zero' if set(g)<={0} else 'mixed')))
    rows.append((f, gap, kind))
    prev_end=max(prev_end, f['va']+f['size'])
import pickle; pickle.dump(rows, open('rows.pkl','wb'))
# run-length print of aligned-ness over .text
def al(f): return f['va']%16==0
runs=[]
for f,gap,k in rows:
    a=al(f)
    if runs and runs[-1][0]==a: runs[-1][2]=f['va']+f['size']; runs[-1][3]+=1
    else: runs.append([a,f['va'],f['va']+f['size'],1])
for r in runs:
    if r[3]>=1: print(('A' if r[0] else 'P'), hex(r[1]), hex(r[2]), r[3])

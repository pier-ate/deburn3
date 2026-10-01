from common import *
import pickle, collections
runs, refs = pickle.load(open('runs.pkl','rb'))
inrun = {}
for s,n in runs:
    for t in range(s, s+4*n, 4): inrun[t]=s
dsec=[s for s in SECS if s['name']=='.data'][0]
drefs=collections.defaultdict(list)
for va in range(dsec['va'], dsec['va']+dsec['rsize']-3, 4):
    v=u32(va)
    if v in inrun: drefs[v].append(va)
starts = {}
for t,l in refs.items():
    if t not in inrun: continue
    for a,m,o,f in l:
        if m=='mov' and o.endswith(', '+hex(t)) and '*' not in o:
            starts.setdefault(t, []).append((a,f,o))
for t,l in drefs.items():
    starts.setdefault(t, []).append((None,None,'data@'+','.join(hex(x) for x in l)))
pickle.dump((starts, dict(drefs)), open('starts.pkl','wb'))
for s,n in runs:
    e = s+4*n
    pts = sorted(t for t in starts if s<=t<e)
    print('RUN', hex(s), n, 'unref-head' if s not in starts else '')
    for i,t in enumerate(pts):
        nx = pts[i+1] if i+1<len(pts) else e
        st = starts[t]
        print('  ', hex(t), (nx-t)//4, len(st), '; '.join(f"{hex(a) if a else ''} {o}" for a,f,o in st[:3]))

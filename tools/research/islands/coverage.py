from common import *
import pickle
best,cov=pickle.load(open('best.pkl','rb'))
F=[f for f in load_funcs() if not ('caseD' in f['name'] or f['name'].startswith('__break'))]
R=[(0x1cf05e,0x1cf537,'xgraphics xgmath'),(0x1cf537,0x1d6ae1,'xapilib'),(0x1d6ae1,0x1d7012,'dsound float.obj'),(0x1d7012,0x1d7036,'krnl thunks'),
   (0x20f9ae,0x210710,'xonlines'),(0x2276e9,0x241fe0,'xvoice #1'),(0x243215,0x24d2d7,'libcmt'),(0x24d2d7,0x24d564,'xapilib #2'),(0x24d564,0x24d594,'krnl thunks 2'),(0x24dad2,0x257470,'xvoice #2'),(0x257470,0x25757b,'libcmt #2')]
for a,b,n in R:
    tot=b-a
    pad=sum(1 for v in range(a,b) if byte(v)==0xcc and v not in cov)
    c=sum(1 for v in range(a,b) if v in cov)
    fs=[f for f in F if a<=f['va']<b]
    fm=[f for f in fs if f['va'] in cov]
    print(f"{n:18} {a:06x}-{b:06x} bytes={tot:6} matched={c:6} ({100*c/tot:5.1f}%) cc={pad:4} funcs={len(fs):4} matched_funcs={len(fm):4} unmatched_bytes={tot-c-pad}")

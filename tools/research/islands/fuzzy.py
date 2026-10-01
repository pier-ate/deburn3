from common import *
import pickle, difflib, struct
sys.path.insert(0, ROOT+'/tools')
from libmatch import archive_members, coff_code_sections
best,cov=pickle.load(open('best.pkl','rb'))
F=[f for f in load_funcs() if not ('caseD' in f['name'] or f['name'].startswith('__break'))]
NONLTCG=[(0x1cf05e,0x1d7040),(0x20f9ae,0x210710),(0x2276e9,0x241fe0),(0x243215,0x24d5a0),(0x24dad2,0x257580)]
um=[]
for f in F:
    if any(a<=f['va']<b for a,b in NONLTCG) and f['va'] not in cov and not f['thunk']:
        um.append(f)
print('unmatched',len(um),sum(f['size'] for f in um))
LIBS=['xapilib.lib','xvoice.lib','xonlines.lib','libcmt.lib','libc.lib','libcpmt.lib','dsound.lib','xgraphics.lib','d3d8.lib','xnets.lib']
cands=[]
for lib in LIBS:
    data=open(ROOT+'/sdk/xdk5849/XDK/xbox/lib/'+lib,'rb').read()
    for m,obj in archive_members(data):
        for name,body,mask in coff_code_sections(obj):
            b=bytes(0 if mask[i] else body[i] for i in range(len(body)))
            cands.append((len(b),lib,m.split(chr(92))[-1],name,b))
cands.sort(key=lambda c:c[0])
import bisect
lens=[c[0] for c in cands]
res=[]
for f in um:
    n=f['size']
    if n<6: res.append((f,None,0)); continue
    x=rd(f['va'],n)
    lo=bisect.bisect_left(lens,int(n*0.8)); hi=bisect.bisect_right(lens,int(n*1.25)+2)
    bestc=(0,None)
    for c in cands[lo:hi]:
        sm=difflib.SequenceMatcher(None,x,c[4],autojunk=False)
        if sm.real_quick_ratio()<bestc[0] or sm.quick_ratio()<bestc[0]: continue
        r=sm.ratio()
        if r>bestc[0]: bestc=(r,c)
    res.append((f,bestc[1],bestc[0]))
pickle.dump([(f,(c[1],c[2],c[3],c[0]) if c else None,r) for f,c,r in res],open('fuzzy.pkl','wb'))
for f,c,r in res:
    print(f"{f['va']:06x} {f['size']:5} {f['name'][:40]:40} {r:.2f} {c[1]+':'+c[2]+':'+c[3][:50]+' ('+str(c[0])+')' if c else ''}")

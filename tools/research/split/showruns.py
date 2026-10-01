import sys; sys.path.insert(0,'build/agent_split')
from common import *
F=Funcs(); R=load_relocs()
refs=collections.defaultdict(set)
for s,t,tg,k in R:
    if GAME_LO<=s<GAME_HI and 0x3b2360<=tg<0x76b940:
        refs[tg].add(F.starts[F.idx(s)])
out=[]
for a in sorted(refs):
    fs=sorted(refs[a]); md=fs[len(fs)//2]; out.append((a,len(fs),md))
lo,hi=int(sys.argv[1],16),int(sys.argv[2],16)
run=None
for a,n,md in out:
    if not lo<=a<hi: continue
    if run and abs(md-run[3])<0x3000:
        run[1]=a; run[2]+=1; run[4]=min(run[4],md); run[5]=max(run[5],md); run[3]=md
    else:
        if run: print('%06x-%06x n=%3d func %06x-%06x'%(run[0],run[1],run[2],run[4],run[5]))
        run=[a,a,1,md,md,md]
print('%06x-%06x n=%3d func %06x-%06x'%(run[0],run[1],run[2],run[4],run[5]))

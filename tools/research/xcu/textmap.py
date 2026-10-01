import pickle, bisect, csv
E = pickle.load(open('build/agent_xcu/entries2.pkl','rb'))
rows,segblocks,refs,exact,hulls = pickle.load(open('build/agent_xcu/produced.pkl','rb'))
funcs=sorted(int(r['va'],16) for r in csv.DictReader(open('build/map/functions.csv')))
def anchor(fs):
    fs=sorted(fs); cl=[[fs[0]]]
    for f in fs[1:]:
        if f-cl[-1][-1]>0x3000: cl.append([f])
        else: cl[-1].append(f)
    m=max(cl,key=len); return m[0],m[-1],len(m),len(fs)
pts=[]
for si in range(len(rows)):
    for name,src in (('hull',refs),('exact',exact)):
        pass
    if refs.get(si):
        a=anchor(refs[si]); pts.append((si,a))
print('segments with code anchors', len(pts))
# LIS on anchor lo
seq=[a[0] for _,a in pts]
import math
def lis(seq):
    tails=[]; idx=[]; prev=[-1]*len(seq); tid=[]
    for i,v in enumerate(seq):
        j=bisect.bisect_left(tails,v)
        if j==len(tails): tails.append(v); tid.append(i)
        else: tails[j]=v; tid[j]=i
        prev[i]=tid[j-1] if j>0 else -1
    out=[]; k=tid[-1]
    while k>=0: out.append(k); k=prev[k]
    return out[::-1]
L=lis(seq)
print('LIS length', len(L), 'of', len(seq))
Ls=set(L)
for k,(si,a) in enumerate(pts):
    flag='' if k in Ls else '  <-- out of order'
    print(si, rows[si]['header_blocks'][:30].ljust(30), 'refs %3d main %06x-%06x n=%d'%(a[3],a[0],a[1],a[2]), flag)
pickle.dump((pts,L), open('build/agent_xcu/textmap.pkl','wb'))

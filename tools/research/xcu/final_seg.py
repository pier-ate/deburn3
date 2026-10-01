import pickle
from collections import Counter, defaultdict
E = pickle.load(open('build/agent_xcu/entries2.pkl','rb'))
segs1 = pickle.load(open('build/agent_xcu/segs1.pkl','rb'))
N=len(E)
P={5,6,7}
dcuts=set(b for a,b in segs1[:-1])
pd = [e['dests'][0] if len(e['dests'])==1 else None for e in E]
# 1. prelude restart rule
def clean(a,b):
    ds=[pd[k] for k in range(a,b+1)]
    if None in ds: return False
    return (max(ds)-min(ds))//4+1==len(ds)
cuts=set(); cur=[]; s0=0
for i in range(N):
    c=E[i]['cid']
    pcut = c in P and (any(x not in P for x in cur) or c in cur)
    # prelude-only run followed by another prelude cid across a clean dest boundary (e.g. [6,7] | [5,6,7])
    dsplit = (c==5 and cur==[6,7] and i+2<N and [E[i+1]['cid'],E[i+2]['cid']]==[6,7]
              and (i-1) in dcuts and clean(s0,i-1))
    if cur and (E[i]['va']==0 or E[i-1]['va']==0 or pcut or dsplit):
        cuts.add(i-1); cur=[]; s0=i
    cur.append(c)
def segments(cuts):
    out=[]; s=0
    for c in sorted(cuts): out.append((s,c)); s=c+1
    out.append((s,N-1)); return out
def clean(a,b):
    ds=[pd[k] for k in range(a,b+1)]
    if None in ds: return False
    return (max(ds)-min(ds))//4+1==len(ds)
# 2. split segments at internal dest cut when both halves clean and start with a prelude cid
added=[]
for a,b in segments(cuts):
    for j in range(a,b):
        if j in dcuts and clean(a,j) and clean(j+1,b) and E[a]['cid'] in P and E[j+1]['cid'] in P:
            added.append(j)
cuts |= set(added)
S=segments(cuts)
print('segments', len(S), 'added dest splits', added)
# validation: cross-segment intra-table references
segof=[0]*N
for si,(a,b) in enumerate(S):
    for k in range(a,b+1): segof[k]=si
cross=[(e['i'],r) for e in E for r in e['srcrefs'] if segof[r]!=segof[e['i']]]
print('cross-segment refs', len(cross), cross[:20])
pickle.dump(S, open('build/agent_xcu/final_segs.pkl','wb'))

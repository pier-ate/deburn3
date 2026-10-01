import pickle, statistics
from collections import Counter
E = pickle.load(open('build/agent_xcu/entries2.pkl','rb'))
N=len(E)
# primary dest: single float dest
pd = [e['dests'][0] if len(e['dests'])==1 else None for e in E]
W=48
cuts=[]
for i in range(N-1):
    L=[d for d in pd[max(0,i-W+1):i+1] if d]
    R=[d for d in pd[i+1:i+1+W] if d]
    if not L or not R: cuts.append(i); continue
    med = statistics.median(L+R)
    # immediate neighbours must be decided: outlier = far from both
    L2=[d for d in L if abs(d-med)<0x20000]; R2=[d for d in R if abs(d-med)<0x20000]
    if not L2 or not R2: cuts.append(i); continue
    if max(L2)<min(R2) or min(L2)>max(R2): cuts.append(i)
segs=[]; s=0
for c in cuts: segs.append((s,c)); s=c+1
segs.append((s,N-1))
print('segments', len(segs))
sz=Counter(b-a+1 for a,b in segs)
print(sorted(sz.items())[:40])
pickle.dump(segs, open('build/agent_xcu/segs1.pkl','wb'))
for a,b in segs[:80]:
    ds=[pd[k] for k in range(a,b+1) if pd[k]]
    dense = (max(ds)-min(ds))//4+1 if ds else 0
    print(a,b,b-a+1, hex(min(ds)) if ds else '-', hex(max(ds)) if ds else '-', 'hullslots',dense, 'first cids', [E[k]['cid'] for k in range(a,min(b+1,a+8))])

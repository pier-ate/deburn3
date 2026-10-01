import pickle
from collections import Counter, defaultdict
E = pickle.load(open('build/agent_xcu/entries2.pkl','rb'))
S = pickle.load(open('build/agent_xcu/final_segs.pkl','rb'))
seqs=[[E[k]['cid'] for k in range(a,b+1)] for a,b in S]
tus_with=defaultdict(set)
for ti,s in enumerate(seqs):
    for c in s: tus_with[c].add(ti)
BL={'H1':[5],'H2':[6,7],'H3':[8],'H4':[10,11],'H5':[1,2,3,4,0,12,14,0,15,13,16],
    'H6':[1,2,22,19,3,4,21,9,9,24,25,26,27,23,28,29,30,31,20,17,32,33,34,35,18,36],'H7':[37,38]}
def tile(s, BL):
    out=[]; i=0
    order=sorted(BL.items(), key=lambda t:-len(t[1]))
    while i<len(s):
        for name,b in order:
            if s[i:i+len(b)]==b: out.append((name,i,len(b))); i+=len(b); break
        else:
            out.append((None,i,1)); i+=1
    return out
resid=Counter(); residseqs=[]
for ti,s in enumerate(seqs):
    t=tile(s,BL)
    run=[]
    for name,i,l in t:
        if name is None and len(tus_with[s[i]])>=2: run.append(s[i])
        else:
            if run: residseqs.append((ti,tuple(run))); run=[]
    if run: residseqs.append((ti,tuple(run)))
print('residual recurring runs', len(residseqs))
rc=Counter(r for _,r in residseqs)
for r,n in rc.most_common(60): print(n, r)

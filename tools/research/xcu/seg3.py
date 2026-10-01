import pickle
from collections import Counter, defaultdict
E = pickle.load(open('build/agent_xcu/entries2.pkl','rb'))
segs = pickle.load(open('build/agent_xcu/segs1.pkl','rb'))
N=len(E)
cnt = Counter(e['cid'] for e in E)
pd = [e['dests'][0] if len(e['dests'])==1 else None for e in E]
before = Counter(); maxmult=Counter()
for a,b in segs:
    ds=[pd[k] for k in range(a,b+1) if pd[k]]
    if not ds or (max(ds)-min(ds))//4+1 != len(ds) or len(ds)!=b-a+1: continue
    cs=[E[k]['cid'] for k in range(a,b+1)]
    for c,m in Counter(cs).items(): maxmult[c]=max(maxmult[c],m)
    for x_ in range(len(cs)):
        for y_ in range(x_+1,len(cs)):
            if cs[x_]!=cs[y_]: before[(cs[x_],cs[y_])]+=1
def prec(a,b):
    return before[(a,b)]>=3 and before[(b,a)]==0
dcuts=set(b for a,b in segs[:-1])
cuts=[]; start=0; cur=Counter(); curl=[]
i=0
while i<N:
    c=E[i]['cid']
    viol=False
    if cnt[c]>=2 and curl:
        if any(prec(c,p) for p in set(curl)): viol=True
        if cnt[c]>=20 and maxmult[c] and cur[c]>=maxmult[c]: viol=True
    if E[i]['va']==0 and curl: viol=True
    if viol:
        # choose cut: latest dest cut in (start-1, i-1], else i-1
        cands=[j for j in range(i-1, start-1, -1) if j in dcuts]
        # prefer dest cut only if the moved entries are recurring header ones
        j=i-1
        for k in cands:
            if k>=i-4: j=k; break
        cuts.append(j); start=j+1
        curl=[E[k]['cid'] for k in range(start,i+1)]; cur=Counter(curl)
    else:
        curl.append(c); cur[c]+=1
    i+=1
cuts=set(cuts)
print('fp cuts', len(cuts), 'both', len(cuts&dcuts))
print('only fp', len(cuts-dcuts), sorted(cuts-dcuts)[:80])
od=sorted(dcuts-cuts)
print('only dest', len(od), od)
pickle.dump((before, cuts, dcuts, maxmult), open('build/agent_xcu/seg2.pkl','wb'))

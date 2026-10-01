import pickle
from collections import Counter, defaultdict
E = pickle.load(open('build/agent_xcu/entries2.pkl','rb'))
segs = pickle.load(open('build/agent_xcu/segs1.pkl','rb'))
N=len(E)
cnt = Counter(e['cid'] for e in E)
pd = [e['dests'][0] if len(e['dests'])==1 else None for e in E]
before = Counter()
nclean=0
for a,b in segs:
    ds=[pd[k] for k in range(a,b+1) if pd[k]]
    if not ds or (max(ds)-min(ds))//4+1 != len(ds) or len(ds)!=b-a+1: continue
    nclean+=1
    cs=[E[k]['cid'] for k in range(a,b+1)]
    seen=set()
    for x_ in range(len(cs)):
        for y_ in range(x_+1,len(cs)):
            if cs[x_]!=cs[y_]: before[(cs[x_],cs[y_])]+=1
print('clean segs', nclean)
def prec(a,b):  # a strongly precedes b
    f=before[(a,b)]; r=before[(b,a)]
    return f>=3 and r==0
# greedy restart segmentation
cuts=set()
cur=[]
for i in range(N):
    e=E[i]; c=e['cid']
    viol = False
    if e['kind' ]=='null' if 'kind' in e else False: viol=True
    if cnt[c]>=2:
        for p in cur:
            if prec(c,p): viol=True; break
    if viol and cur:
        cuts.add(i-1); cur=[]
    cur.append(c)
dcuts=set(b for a,b in segs[:-1])
print('fp cuts', len(cuts), 'dest cuts', len(dcuts), 'both', len(cuts&dcuts))
only_f = sorted(cuts-dcuts); only_d=sorted(dcuts-cuts)
print('only fp', len(only_f), only_f[:60])
print('only dest', len(only_d), only_d[:60])
pickle.dump((before, cuts, dcuts), open('build/agent_xcu/seg2.pkl','wb'))

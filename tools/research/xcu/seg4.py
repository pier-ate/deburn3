import pickle
from collections import Counter
E = pickle.load(open('build/agent_xcu/entries2.pkl','rb'))
segs = pickle.load(open('build/agent_xcu/segs1.pkl','rb'))
N=len(E)
P={5,6,7}
dcuts=set(b for a,b in segs[:-1])
cuts=set(); cur=[]
for i in range(N):
    c=E[i]['cid']
    if cur and (E[i]['va']==0 or E[i-1]['va']==0 or (c in P and (any(x not in P for x in cur) or c in cur))):
        cuts.add(i-1); cur=[]
    cur.append(c)
print('prelude cuts', len(cuts), 'both', len(cuts&dcuts))
print('only P', sorted(cuts-dcuts))
print('only D', sorted(dcuts-cuts))
pickle.dump((cuts,dcuts), open('build/agent_xcu/seg4.pkl','wb'))

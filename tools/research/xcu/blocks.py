import pickle
from collections import Counter, defaultdict
E = pickle.load(open('build/agent_xcu/entries2.pkl','rb'))
S = pickle.load(open('build/agent_xcu/final_segs.pkl','rb'))
seqs=[tuple(E[k]['cid'] for k in range(a,b+1)) for a,b in S]
# frequency of exact whole-TU sequences
whole=Counter(seqs)
print('distinct TU sequences', len(whole))
for s,n in whole.most_common(15): print(n, len(s), s[:20])
# presence-based: which recurring cids co-occur
cnt=Counter(c for s in seqs for c in s)
pres=defaultdict(set)
for ti,s in enumerate(seqs):
    for c in s: pres[c].add(ti)
rec=[c for c in pres if len(pres[c])>=3]
print('recurring cids (>=3 TUs)', len(rec))
# group by identical presence sets
groups=defaultdict(list)
for c in rec: groups[frozenset(pres[c])].append(c)
gl=sorted(groups.items(), key=lambda t:-len(t[0]))
for k,v in gl[:40]: print(len(k), sorted(v))

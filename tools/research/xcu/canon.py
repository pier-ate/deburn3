import pickle, re, struct, sys
sys.path.insert(0,'tools')
from xbe import Xbe
x = Xbe('orig/default.xbe')
E = pickle.load(open('build/agent_xcu/entries.pkl','rb'))
owner = {}
for e in E:
    for d in e['dests']: owner[d] = e['i']
# iterative canonical ids: refs to a dest -> '<canon of owner>'
canon = {}
def c(i, depth=0):
    if i in canon: return canon[i]
    e = E[i]
    out=[]
    for f in e['fp']:
        def rep(m):
            a = int(m.group(1),16)
            if a in owner and owner[a] != i and depth < 20:
                return '[<%s>]' % c(owner[a], depth+1)
            return m.group(0)
        out.append(re.sub(r'\[([0-9a-f]+)\]', rep, f))
    s = ' ; '.join(out)
    canon[i] = s
    return s
for e in E:
    e['canon'] = c(e['i'])
    e['srcrefs'] = [owner[a] for a in e['srcs'] if a in owner]
from collections import Counter
cc = Counter(e['canon'] for e in E)
ids = {}
for k,_ in cc.most_common(): ids[k] = len(ids)
for e in E: e['cid'] = ids[e['canon']]
pickle.dump(E, open('build/agent_xcu/entries2.pkl','wb'))
print('distinct canon', len(cc))
for k,n in cc.most_common(40): print(n, ids[k], k[:150])
# cross refs distance
dist = Counter()
for e in E:
    for r in e['srcrefs']: dist[(e['i']-r)//10*10 if abs(e['i']-r)<200 else 'far%d'%(e['i']-r)] += 1
print(sorted(dist.items(), key=lambda t: str(t[0]))[:80])

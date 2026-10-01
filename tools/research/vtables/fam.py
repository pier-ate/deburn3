from interp import *
stores, calls, entry_c = pickle.load(open('interp.pkl','rb'))
def body(f): return D.get(f, [])
def trivial(f):
    b = body(f)
    return len(b) <= 3 and sum(x[1] for x in b) <= 10
# slot usage
use = collections.defaultdict(list)
for v,d in VT.items():
    for i,s in enumerate(d['slots']): use[s].append((v,i))
shared = {s:l for s,l in use.items() if len(l)>1}
print('slot funcs', len(use), 'shared', len(shared), 'trivial shared', sum(1 for s in shared if trivial(s)))
for s,l in sorted(shared.items(), key=lambda x:-len(x[1]))[:25]:
    print(hex(s), len(l), 'trivial' if trivial(s) else '', '; '.join(x[2]+' '+x[3] for x in body(s)[:4]))
# union find on nontrivial shared at same index
par = {v:v for v in VT}
def find(x):
    while par[x]!=x: par[x]=par[par[x]]; x=par[x]
    return x
for s,l in shared.items():
    if trivial(s): continue
    for v,i in l[1:]:
        par[find(v)] = find(l[0][0])
fams = collections.defaultdict(list)
for v in VT: fams[find(v)].append(v)
print('families', len(fams), sorted(collections.Counter(len(x) for x in fams.values()).items()))
pickle.dump(dict(fams), open('fams.pkl','wb'))

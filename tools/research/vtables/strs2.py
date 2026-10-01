from strs import *
use = collections.Counter(s for d in VT.values() for s in set(d['slots']))
def callees(f):
    return [int(o,16) for a,sz,m,o in D.get(f,[]) if m=='call' and o.startswith('0x')]
out = {}
for v,d in sorted(VT.items()):
    own = [s for s in d['slots'] if use[s]==1]
    ss = collections.Counter()
    for s in own:
        for x in fstrings(s): ss[x] += 3
        for c in callees(s):
            for x in fstrings(c): ss[x] += 1
    out[v] = ss
    if ss: print(hex(v), len(d['slots']), [k for k,_ in ss.most_common(8)])
pickle.dump(out, open('strs.pkl','wb'))

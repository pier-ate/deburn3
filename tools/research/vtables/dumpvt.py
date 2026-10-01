from interp import *
fams = pickle.load(open('fams.pkl','rb'))
stores, calls, entry_c = pickle.load(open('interp.pkl','rb'))
st = collections.defaultdict(list)
for f,a,ma,v,dst in stores: st[v].append((f,a,ma))
def short(f):
    b = D.get(f, [])
    return f"{hex(f)}[{sum(x[1] for x in b)}b]:" + '; '.join(x[2]+' '+x[3] for x in b[:3])
import sys
for root, vs in sorted(fams.items(), key=lambda x: -len(x[1])):
    print('=== FAMILY', hex(root), len(vs))
    for v in sorted(vs):
        d = VT[v]
        print(' VT', hex(v), len(d['slots']), d['ref'], [ (hex(f), hex(a), ma) for f,a,ma in st[v][:4]])
        if len(d['slots']) <= 12 or '-v' in sys.argv:
            for i,s in enumerate(d['slots']): print('    ', i, short(s))

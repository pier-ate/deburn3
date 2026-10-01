from interp import *
import sys
fams = pickle.load(open('fams.pkl','rb'))
vs = sorted(fams[int(sys.argv[1],16)])
n = max(len(VT[v]['slots']) for v in vs)
def short(f):
    b = D.get(f, [])
    sz = sum(x[1] for x in b)
    if sz <= 12: return '|'.join(x[2]+' '+x[3] for x in b)
    return f'{sz}b'
print('vtables:', ' '.join(hex(v) for v in vs))
for i in range(n):
    col = [VT[v]['slots'][i] if i < len(VT[v]['slots']) else None for v in vs]
    distinct = collections.OrderedDict()
    for v,c in zip(vs,col): distinct.setdefault(c, []).append(vs.index(v))
    print(f'{i:2d} +{4*i:#05x}', ' ; '.join(f"{hex(c) if c else '-'}({short(c) if c else ''})x{len(m)}" if len(distinct)>1 else f"ALL {hex(c)}({short(c)})" for c,m in distinct.items()))

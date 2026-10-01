from interp import *
import sys
fams = pickle.load(open('fams.pkl','rb'))
def trivial(f):
    b = D.get(f, []); return len(b) <= 3 and sum(x[1] for x in b) <= 10
for root, vs in sorted(fams.items(), key=lambda x:-len(x[1])):
    if len(vs) < 3: continue
    vs = sorted(vs)
    print('family', hex(root), len(vs))
    print('        ' + ' '.join(f'{v & 0xffff:04x}' for v in vs))
    for a in vs:
        row = []
        for b in vs:
            sa, sb = VT[a]['slots'], VT[b]['slots']
            row.append(sum(1 for i in range(min(len(sa),len(sb))) if sa[i]==sb[i] and not trivial(sa[i])))
        print(f'{a:08x} ' + ' '.join(f'{x:4d}' for x in row))

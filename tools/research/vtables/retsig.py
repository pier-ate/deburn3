from interp import *
def retn(f, depth=0):
    rs = set()
    for a,sz,m,o in D.get(f, []):
        if m == 'ret': rs.add(int(o,0) if o else 0)
        elif m == 'jmp' and o.startswith('0x') and depth < 3:
            t = int(o,16)
            if t in D and t != f and not (f <= t < f + sum(x[1] for x in D[f])):
                rs |= retn(t, depth+1)
    return rs
RET = {}
for v,d in VT.items():
    sig = []
    for s in d['slots']:
        r = retn(s)
        sig.append(next(iter(r)) if len(r)==1 else ('?' if not r else tuple(sorted(r))))
    RET[v] = sig
pickle.dump(RET, open('retsig.pkl','wb'))
if __name__ == '__main__':
    g = collections.defaultdict(list)
    for v,s in RET.items(): g[tuple(s)].append(v)
    for s,l in sorted(g.items(), key=lambda x:-len(x[1])):
        if len(l) > 1: print(len(l), s if len(s)<20 else (s[:20],'...'), [hex(x) for x in sorted(l)][:12])

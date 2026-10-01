from interp import *
stores, calls, entry_c = pickle.load(open('interp.pkl','rb'))
# lower bound: max this-relative access in slot functions
maxacc = {}
def fmax(f):
    if f in maxacc: return maxacc[f]
    best = [0, None]
    def rec(kind, ff, a, *rest):
        if kind == 'mem':
            ma, sz = rest
            if ma and ma[0]=='a' and ma[1]=='ecx' and 0 <= ma[2] < 0x200000:
                if ma[2]+sz > best[0]: best[0] = ma[2]+sz; best[1] = a
    e = {r: ('a', r, 0) for r in REGS}
    run(f, e, rec, want_mem=True)
    maxacc[f] = tuple(best); return maxacc[f]
lower = {}
for v,d in VT.items():
    m = max((fmax(s) for s in d['slots']), key=lambda x:x[0])
    lower[v] = m
# container placement: (container func, base) -> sorted offsets
place = collections.defaultdict(list)
for f,a,ma,v,dst in stores:
    if ma and ma[0] in ('a','c'):
        key = (f, ma[1] if ma[0]=='a' else 'abs')
        place[key].append((ma[2] if ma[0]=='a' else ma[1], v, a))
upper = collections.defaultdict(list)
for key, l in place.items():
    l = sorted(set(l))
    for i,(o,v,a) in enumerate(l):
        nxt = [x[0] for x in l if x[0] > o]
        if nxt: upper[v].append(min(nxt)-o)
pickle.dump((lower, {k:min(x) for k,x in upper.items()}), open('sizes.pkl','wb'))
for v in sorted(VT):
    print(hex(v), len(VT[v]['slots']), 'lower', hex(lower[v][0]), 'upper', hex(min(upper[v])) if upper.get(v) else '-')

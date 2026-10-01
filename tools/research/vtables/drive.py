from interp import *
VTS = set(VT)
slotfuncs = set(x for d in VT.values() for x in d['slots'])
entry_c = {}   # f -> {reg/('s',i): ('c',k)}
def entry_state(f):
    e = {r: ('a', r, 0) for r in REGS}
    for k,v in entry_c.get(f, {}).items():
        if isinstance(k,str): e[k] = v
    return e
def mkrec(stores, calls):
    def rec(kind, f, a, *rest):
        if kind == 'store':
            ma, v, dst = rest
            if v and v[0]=='c' and v[1] in VTS: stores.append((f, a, ma, v[1], dst))
        else:
            calls.append((f, a) + tuple(rest))
    return rec
for it in range(4):
    stores, calls = [], []
    rec = mkrec(stores, calls)
    for f in D:
        run(f, entry_state(f), rec)
    # propagate constants
    agg = collections.defaultdict(lambda: collections.defaultdict(set))
    ncall = collections.Counter()
    for f, a, o, args, sargs in calls:
        if not o.startswith('0x'): continue
        t = int(o,16)
        ncall[t] += 1
        for r,v in args.items(): agg[t][r].add(v if v and v[0]=='c' else None)
    new = {}
    for t, d in agg.items():
        if t in slotfuncs: continue
        e = {}
        for r, s in d.items():
            if len(s)==1 and None not in s: e[r] = next(iter(s))
        if e: new[t] = e
    print('iter', it, 'funcs with const entry regs', len(new), 'stores', len(stores))
    if new == entry_c: break
    entry_c = new
pickle.dump((stores, calls, entry_c), open('interp.pkl','wb'))

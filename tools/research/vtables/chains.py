from interp import *
stores, calls, entry_c = pickle.load(open('interp.pkl','rb'))
byf = collections.defaultdict(list)
for f,a,ma,v,dst in stores: byf[f].append((a,ma,v,dst))
edges = collections.Counter()
for f, l in byf.items():
    ins = D[f]
    idx = {x[0]:i for i,x in enumerate(ins)}
    last = {}
    for a,ma,v,dst in sorted(l):
        pm = parse_mem(dst); base = pm[0] if pm else None
        if dst in last:
            pa, pv = last[dst]
            # base reg modified between?
            mod = False
            for x in ins[idx[pa]+1: idx[a]]:
                d0 = x[3].split(',')[0].strip()
                if base and (d0 == base or SUB.get(d0)==base): mod = True
                if x[2].startswith('j') or x[2]=='call' and base in ('eax','ecx','edx'): mod = mod or x[2]=='call'
            if not mod and pv != v: edges[(pv, v, f)] += 1
        last[dst] = (a, v)
for (b,d,f),n in sorted(edges.items()): print('base', hex(b), '-> derived', hex(d), 'in', hex(f), n)
pickle.dump(edges, open('edges.pkl','wb'))

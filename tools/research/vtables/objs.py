from interp import *
stores, calls, entry_c = pickle.load(open('interp.pkl','rb'))
starts_d, drefs = pickle.load(open('starts.pkl','rb'))
callers = collections.defaultdict(list)
for f,a,o,args,sargs in calls:
    if o.startswith('0x'): callers[int(o,16)].append((f,a,args,sargs))
def resolve(F, v, depth=0, seen=None):
    """v: ('a',R,off) or ('s',i,off) relative to F entry. Returns set of (absaddr, path)"""
    out = set()
    if depth > 6: return out
    for g,a,args,sargs in callers.get(F, []):
        if v[0]=='a': cv = args.get(v[1])
        else: cv = sargs[v[1]] if v[1] < len(sargs) else None
        if not cv: continue
        cv = addv(cv, v[2])
        if cv[0]=='c': out.add((cv[1], (hex(a),)))
        elif cv[0] in ('a','s'):
            for k,p in resolve(g, cv, depth+1): out.add((k, (hex(a),)+p))
    return out
objvt = collections.defaultdict(set); objsrc = collections.defaultdict(set)
for f,a,ma,v,dst in stores:
    if not ma: continue
    if ma[0]=='c': objvt[ma[1]].add(v); objsrc[ma[1]].add((hex(f),hex(a)))
    elif ma[0] in ('a','s'):
        for k,p in resolve(f, ma):
            objvt[k].add(v); objsrc[k].add((hex(f),hex(a))+p)
for v,l in drefs.items():
    if v in VT:
        for loc in l: objvt[loc].add(v); objsrc[loc].add(('static-data',))
print('objects with known vtables', len(objvt))
for k in (0x550cb0, 0x4cfb20, 0x567170, 0x4d0770, 0x556010, 0x57bcfc):
    print(hex(k), [hex(x) for x in objvt.get(k,[])], list(objsrc.get(k,[]))[:2])
pickle.dump((dict(objvt), dict(objsrc)), open('objs.pkl','wb'))

from interp import *
stores, calls, entry_c = pickle.load(open('interp.pkl','rb'))
starts_d, drefs = pickle.load(open('starts.pkl','rb'))
objvt = collections.defaultdict(set)
for f,a,ma,v,dst in stores:
    if ma and ma[0]=='c': objvt[ma[1]].add(v)
for v,l in drefs.items():
    if v in VT:
        for loc in l: objvt[loc].add(v)
cre = re.compile(r'dword ptr \[(e[a-z][a-z])(?: \+ (0x[0-9a-f]+|\d+))?\]$')
res = []
for f,a,o,args,sargs in calls:
    if not (0x11000 <= a < 0x1CF05E): continue
    m = cre.match(o)
    if not m: continue
    r = m.group(1); n = int(m.group(2),0) if m.group(2) else 0
    val = args.get(r)
    shaped = bool(val and val[0]=='m' and val[2]==0 and args.get('ecx') == val[1])
    k='other'; obj=None
    if val and val[0]=='m':
        inner = val[1]
        if inner[0]=='c': k='global-obj'; obj=inner[1]+val[2]
        elif inner[0]=='a': k='this-rel'; obj=(inner[1], inner[2]+val[2])
        elif inner[0]=='s': k='stackarg-rel'; obj=('arg',inner[1],inner[2]+val[2])
        elif inner[0]=='m': k='ptr-from-mem'; obj=inner
        else: k='opaque'
    res.append(dict(f=f,a=a,r=r,n=n,k=k,obj=obj,shaped=shaped,val=val,ecx=args.get('ecx')))
print('indirect call sites', len(res), 'vtable-shaped (vptr=[ecx+0])', sum(x['shaped'] for x in res))
print(collections.Counter((x['k'],x['shaped']) for x in res))
pickle.dump((res, dict(objvt)), open('vcalls.pkl','wb'))
sh = [x for x in res if x['shaped']]
print('shaped slot offsets', sorted(collections.Counter(x['n'] for x in sh).items()))

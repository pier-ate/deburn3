from interp import *
import objs as O
res, _ = pickle.load(open('vcalls.pkl','rb'))
objvt, objsrc = pickle.load(open('objs.pkl','rb'))
slotof = collections.defaultdict(set)
for v,d in VT.items():
    for i,s in enumerate(d['slots']): slotof[s].add(v)
att = []
for x in res:
    if not x['shaped']: continue
    vts = set(); how = None
    if x['k']=='global-obj':
        vts = objvt.get(x['obj'], set()); how='global'
    elif x['k'] in ('this-rel','stackarg-rel'):
        o = x['obj']
        rel = ('a', o[0], o[1]) if x['k']=='this-rel' else ('s', o[1], o[2])
        if x['k']=='this-rel' and o[0]=='ecx' and o[1]==0 and x['f'] in slotof:
            vts = slotof[x['f']]; how='self'
        else:
            for k,p in O.resolve(x['f'], rel):
                vts |= objvt.get(k, set()); how='resolved'
    if vts: att.append((x['f'], x['a'], x['n'], tuple(sorted(vts)), how))
ok = sum(1 for f,a,n,vts,how in att if all(n//4 < len(VT[v]['slots']) for v in vts))
print('attributed', len(att), 'slot-in-range', ok, collections.Counter(h for *_,h in att))
for f,a,n,vts,how in att:
    if not all(n//4 < len(VT[v]['slots']) for v in vts): print('BAD', hex(f),hex(a),n,[hex(v) for v in vts],how)
pickle.dump(att, open('attrib.pkl','wb'))

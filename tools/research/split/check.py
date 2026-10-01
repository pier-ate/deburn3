import sys,pickle,bisect; sys.path.insert(0,'build/agent_split')
from common import *
FE=pickle.load(open(ROOT+'build/agent_split/features.pkl','rb'))
D=pickle.load(open(ROOT+'build/agent_split/dp.pkl','rb'))
T=pickle.load(open(ROOT+'build/agent_split/tus.pkl','rb'))
st=FE['starts']
code=[t for t in T if t['n_funcs']>0]
lo=[int(t['start_va'],16) for t in code]
def tu_of(va): return code[bisect.bisect_right(lo,va)-1]
# violations
viol=collections.defaultdict(list)
for i,ev in D['EV'].items():
    t=tu_of(st[i])
    for k,w in ev.items():
        if w>=0.5 and t['xcu_segment']!=k:
            viol[k].append((st[i],t['xcu_segment'],round(w,2),[a if a=='ctor' else hex(a) for a in D['EVADDR'][(i,k)][:3]]))
print('segments with off-TU evidence >=0.5:',len(viol),' functions:',sum(len(v) for v in viol.values()))
for k in sorted(viol):
    print(k, [(hex(a),s,w,ad) for a,s,w,ad in viol[k]][:6])
# order check of anchored TUs
prev=-1; inv=0
for t in code:
    s=t['xcu_segment']
    if s=='' : continue
    if s<prev: inv+=1; print('order inversion',t['tu_index'],s,prev)
    prev=max(prev,s)
print('inversions',inv)
# one class per file: I11/I13 classes in frontend
vt=FE['vt_info']
per=collections.Counter(); split=0; n=0
for v,info in vt.items():
    fs=[st[j] for j in info['nontriv']]
    if not fs or not (0x60000<=min(fs)<0x105000): continue
    if info['n']>2: continue
    tus={tu_of(x)['tu_index'] for x in fs}
    n+=1
    if len(tus)>1: split+=1
    for x in tus: per[x]+=1
print('frontend 1-2 slot classes',n,'split across TUs',split,'TUs holding them',len(per),'max per TU',max(per.values()), collections.Counter(per.values()))

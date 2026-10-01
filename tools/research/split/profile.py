import sys,pickle; sys.path.insert(0,'build/agent_split')
from common import *
FE=pickle.load(open(ROOT+'build/agent_split/features.pkl','rb'))
A=pickle.load(open(ROOT+'build/agent_split/aff.pkl','rb'))
D=pickle.load(open(ROOT+'build/agent_split/dp.pkl','rb'))
st=FE['starts']; ce=FE['code_end']; cross=A['cross']
vtof={}
for v,info in FE['vt_info'].items():
    for j in info['slots']: vtof.setdefault(j,[]).append(v)
inst={}
for v,fs in FE['vt_install'].items():
    for i in fs: inst.setdefault(i,[]).append(v)
lo,hi=int(sys.argv[1],16),int(sys.argv[2],16)
for i in range(len(st)):
    if lo<=st[i]<hi:
        ev={k:round(w,2) for k,w in D['EV'].get(i,{}).items() if w>=0.05}
        print('%6.2f | %06x %5x lab=%3d ev=%s vt=%s inst=%s'%(cross[i],st[i],ce[i]-st[i],D['lab'][i],ev,
              ','.join('%x'%v for v in vtof.get(i,[]))[:40], ','.join('%x'%v for v in inst.get(i,[]))[:40]))

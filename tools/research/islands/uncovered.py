from common import *
import pickle,bisect
best,cov=pickle.load(open('best.pkl','rb'))
F={f['va']:f for f in load_funcs()}; fs=sorted(F)
a,b=int(sys.argv[1],16),int(sys.argv[2],16); mn=int(sys.argv[3]) if len(sys.argv)>3 else 1
s=None; tot=0
for v in range(a,b+1):
    u = v<b and v not in cov and byte(v)!=0xcc
    if u and s is None: s=v
    if not u and s is not None:
        if v-s>=mn:
            i=bisect.bisect_right(fs,s)-1; f=F[fs[i]]
            print(hex(s),hex(v),v-s,'in',f['name'][:60],hex(f['va']),f['size'], rd(s,min(12,v-s)).hex())
            tot+=v-s
        s=None
print('total',tot)

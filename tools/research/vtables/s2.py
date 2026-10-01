from common import *
import collections
sec=[s for s in SECS if s['name']=='.rdata'][0]
c=collections.Counter(); ex=[]
for va in range(sec['va'], sec['va']+sec['rsize']-3,4):
    v=u32(va)
    if GAME[0]<=v<GAME[1] and v not in FUNCS:
        f=func_of(v)
        c[(v%16==0, f is not None)]+=1
        if len(ex)<30 and v%16==0: ex.append((hex(va),hex(v),hex(f) if f else None))
print(c); print(ex)

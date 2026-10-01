import sys,pickle; sys.path.insert(0,'C:/Users/user/Projects/burnout3recomp/build/agent_split')
from common import *
E=pickle.load(open(ROOT+'build/agent_xcu/entries2.pkl','rb'))
SEGS=pickle.load(open(ROOT+'build/agent_xcu/final_segs.pkl','rb'))
BSS0=0x41A7AC
def seg_dests():
    out=[]
    for k,(a,b) in enumerate(SEGS):
        d=[]
        for i in range(a,b+1): d+=E[i]['dests']
        out.append(sorted(set(d)))
    return out
def clusters(ds,gap=0x400):
    cl=[]
    for x in ds:
        if cl and x-cl[-1][1]<=gap: cl[-1][1]=x
        else: cl.append([x,x])
    return cl
BL={'H1':[5],'H2':[6,7],'H3':[8],'H4':[10,11],'H5':[1,2,3,4,0,12,14,0,15,13,16],
    'H6':[1,2,22,19,3,4,21,9,9,24,25,26,27,23,28,29,30,31,20,17,32,33,34,35,18,36],'H7':[37,38]}
def tile(s):
    out=[]; i=0
    order=sorted(BL.items(), key=lambda t:-len(t[1]))
    while i<len(s):
        for name,b in order:
            if s[i:i+len(b)]==b: out.append((name,i,len(b))); i+=len(b); break
        else:
            out.append((None,i,1)); i+=1
    return out
def dest_class():
    """dest addr -> (seg, block name or None)"""
    out={}
    for k,(a,b) in enumerate(SEGS):
        s=[E[i]['cid'] for i in range(a,b+1)]
        for name,i,l in tile(s):
            for j in range(i,i+l):
                for d in E[a+j]['dests']:
                    out[d]=(k,name)
    return out

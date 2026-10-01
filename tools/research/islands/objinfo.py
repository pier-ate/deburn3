import sys, os, struct, collections, pickle
sys.path.insert(0, r'C:\Users\user\Projects\burnout3recomp\tools')
from libmatch import archive_members
LIBDIR=r'C:\Users\user\Projects\burnout3recomp\sdk\xdk5849\XDK\xbox\lib'
def sections(obj):
    machine, nsec, _, symptr, nsym, optsz, _ = struct.unpack_from("<HHIIIHH", obj, 0)
    if machine != 0x14C: return None
    strtab = symptr + nsym*18
    syms = {}
    i=0
    while i<nsym:
        o=symptr+i*18; raw=obj[o:o+8]
        if raw[:4]==b"\0\0\0\0":
            so=strtab+struct.unpack_from("<I",raw,4)[0]; nm=obj[so:obj.index(b"\0",so)].decode('latin1')
        else: nm=raw.rstrip(b"\0").decode('latin1')
        value,secn,typ,cls,naux=struct.unpack_from("<IhHBB",obj,o+8)
        if secn>0 and value==0 and cls in (2,3) and (typ&0x20 or cls==2): syms.setdefault(secn,nm)
        i+=1+naux
    out=[]
    for s in range(nsec):
        o=20+optsz+s*40
        name=obj[o:o+8].rstrip(b"\0").decode('latin1')
        size,rawptr,relptr,_,nrel,_,chars=struct.unpack_from("<IIIIHHI",obj,o+16)
        if chars & 0x20 and size:
            al = 1 << (((chars>>20)&0xF)-1) if (chars>>20)&0xF else 16
            out.append(dict(sec=s+1,name=name,sym=syms.get(s+1,f"{name}#{s+1}"),size=size,align=al,comdat=bool(chars&0x1000)))
    return out
if __name__=='__main__':
    res={}
    for lib in sys.argv[1:]:
        data=open(os.path.join(LIBDIR,lib),'rb').read()
        for m,obj in archive_members(data):
            ss=sections(obj)
            if ss is None: continue
            res[(lib,m)]=ss
    pickle.dump(res,open('objinfo.pkl','wb'))
    c=collections.Counter()
    for (lib,m),ss in res.items():
        for s in ss: c[(lib,s['comdat'],s['align'])]+=1
    for k,v in sorted(c.items()): print(k,v)

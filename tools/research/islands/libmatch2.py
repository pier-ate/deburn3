# libmatch variant: no dedup by symbol name (dedup by identical masked body), min size configurable
from common import *
sys.path.insert(0, ROOT+'/tools')
from libmatch import archive_members, coff_code_sections, pattern
import csv
MIN=int(sys.argv[1]); out=sys.argv[2]; libs=sys.argv[3:]
secs=[(s['name'], s['va'], X.d[s['raw']:s['raw']+s['rsize']]) for s in X.sections if s['name']!='.rdata' and s['name']!='.data']
rows=[]
for lib in libs:
    data=open(ROOT+'/sdk/xdk5849/XDK/xbox/lib/'+lib,'rb').read()
    seen=set(); tot=found=0
    for member,obj in archive_members(data):
        for name,body,mask in coff_code_sections(obj):
            if len(body)<MIN: continue
            key=(bytes(b if not mk else 0 for b,mk in zip(body,mask)),mask)
            if key in seen: continue
            seen.add(key); tot+=1
            rx,anchor,aoff=pattern(body,mask)
            if len(anchor)<4: continue
            locs=[]
            for sname,sva,sdata in secs:
                p=sdata.find(anchor)
                while p>=0:
                    st=p-aoff
                    if st>=0 and rx.fullmatch(sdata,st,st+len(body)): locs.append(sva+st)
                    p=sdata.find(anchor,p+1)
            if locs: found+=1
            for va in locs: rows.append((f"{va:#010x}",name,lib,member,len(body),len(locs)))
    print(lib,tot,found)
with open(out,'w',newline='') as f:
    w=csv.writer(f); w.writerow(["address","symbol","lib","member","size","occurrences"]); w.writerows(sorted(rows))

from common import *
sys.path.insert(0, ROOT+'/tools')
from libmatch import archive_members, coff_code_sections
import struct
lib,member_sub,sym,va=sys.argv[1],sys.argv[2],sys.argv[3],int(sys.argv[4],16)
data=open(ROOT+'/sdk/xdk5849/XDK/xbox/lib/'+lib,'rb').read()
for m,obj in archive_members(data):
    if member_sub not in m: continue
    for name,body,mask in coff_code_sections(obj):
        if name==sym:
            x=rd(va,len(body))
            diffs=[i for i in range(len(body)) if not mask[i] and body[i]!=x[i]]
            print(name,len(body),'diffs',len(diffs),[ (hex(va+i),hex(body[i]),hex(x[i])) for i in diffs[:20]])

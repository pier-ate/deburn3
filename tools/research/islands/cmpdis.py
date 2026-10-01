from common import *
sys.path.insert(0, ROOT+'/tools')
from libmatch import archive_members, coff_code_sections
from capstone import *
md=Cs(CS_ARCH_X86,CS_MODE_32)
lib,msub,sym,va,n=sys.argv[1],sys.argv[2],sys.argv[3],int(sys.argv[4],16),int(sys.argv[5])
data=open(ROOT+'/sdk/xdk5849/XDK/xbox/lib/'+lib,'rb').read()
for m,obj in archive_members(data):
    if msub in m:
        for name,body,mask in coff_code_sections(obj):
            if name==sym:
                a=[f"{i.mnemonic} {i.op_str}" for i in md.disasm(body,0)]
                b=[f"{i.mnemonic} {i.op_str}" for i in md.disasm(rd(va,n),va)]
                import difflib
                for l in difflib.unified_diff(a,b,lineterm='',n=1): print(l)

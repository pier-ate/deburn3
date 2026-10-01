from common import *
import pickle, struct, sys
from capstone import *
md=Cs(CS_ARCH_X86,CS_MODE_32)
F=load_funcs()
allva=sorted(f['va'] for f in F)
def branch_targets(lo,hi):
    t=set()
    for i in md.disasm(rd(lo,hi-lo),lo):
        if i.mnemonic.startswith('j') and i.op_str.startswith('0x'):
            t.add(int(i.op_str,16))
    # jump-table dwords
    b=rd(lo,hi-lo)
    for k in range(0,len(b)-3):
        v=struct.unpack_from('<I',b,k)[0]
        if lo<=v<hi: t.add(v)
    return t
def check(va):
    # parent = nearest preceding 16-aligned function start
    parent=max(a for a in allva if a<va and a%16==0)
    # end: next 16-aligned function start after va
    nxt=min(a for a in allva if a>va and a%16==0)
    t=branch_targets(parent,nxt)
    # does linear disasm from parent hit va as an instruction boundary?
    return parent,nxt,(va in t)
lo,hi=int(sys.argv[1],16),int(sys.argv[2],16)
for f in F:
    if lo<=f['va']<hi and f['va']%16:
        p,n,ok=check(f['va'])
        print(hex(f['va']),f['name'],'parent',hex(p),'next',hex(n),'targeted' if ok else 'NOT-TARGETED')

from common import *
import pickle
from capstone import *
md=Cs(CS_ARCH_X86,CS_MODE_32)
rows=pickle.load(open('rows.pkl','rb'))
def dis(va,n=4):
    out=[]
    for i in md.disasm(rd(va,64),va):
        out.append(f"{i.mnemonic} {i.op_str}")
        if len(out)>=n: break
    return '; '.join(out)
for lo,hi,lab in [(0x11000,0x1CF05E,'game'),(0x1D7030,0x20F9AE,'rw')]:
    print('==',lab)
    for i,(f,gap,k) in enumerate(rows):
        if lo<=f['va']<hi and f['va']%16:
            pf=rows[i-1][0]
            print(hex(f['va']),f['size'],f['name'],f['src'],'callers',f['ncallers'],'gap',gap,k,'| prev',hex(pf['va']),pf['size'],'|',dis(f['va']),'|| prevtail',rd(f['va']-4,4).hex())

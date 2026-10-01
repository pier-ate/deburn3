from common import *
import capstone, pickle, time
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
out = {}
t=time.time()
for f in FSTARTS:
    if not (0x11000 <= f < 0x2CC200): continue
    sz = int(FUNCS[f]['size'])
    code = rd(f, sz)
    out[f] = [(i.address, i.size, i.mnemonic, i.op_str) for i in md.disasm(code, f)]
pickle.dump(out, open('dis_ghidra.pkl','wb'))
print(len(out), time.time()-t)

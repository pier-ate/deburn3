import sys, capstone
sys.path.insert(0, 'research/esc27')
from c2opt import d, va2off
from c2refs import names
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
va = int(sys.argv[1], 16); n = int(sys.argv[2])
for i in md.disasm(d[va2off(va):va2off(va) + n * 8], va):
    s = i.op_str
    for v, nm in names.items():
        s = s.replace(hex(v), 'inl' + nm)
    print(f'{i.address:08x} {i.mnemonic} {s}')
    n -= 1
    if n <= 0: break

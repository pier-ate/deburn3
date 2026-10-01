"""List small loops in a DLL's .text whose body matches all given regexes.
usage: python findloops.py DLL maxlen regex [regex ...]"""
import struct, sys, re, capstone
path, maxlen, pats = sys.argv[1], int(sys.argv[2]), [re.compile(p) for p in sys.argv[3:]]
d = open(path, "rb").read()
pe = struct.unpack_from("<I", d, 0x3c)[0]
opt = struct.unpack_from("<H", d, pe + 20)[0]
ib = struct.unpack_from("<I", d, pe + 24 + 28)[0]
vs, va, rs, ro = struct.unpack_from("<IIII", d, pe + 24 + opt + 8)
code = d[ro:ro + vs]
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
ins = []; off = 0
while off < len(code):
    n0 = len(ins)
    for i in md.disasm(code[off:], ib + va + off):
        ins.append(i); off = i.address - (ib + va) + i.size
    if len(ins) == n0 or off < len(code):
        off += 1
idx = {i.address: k for k, i in enumerate(ins)}
for k, i in enumerate(ins):
    if i.mnemonic.startswith("j") and i.mnemonic != "jmp" and i.op_str.startswith("0x"):
        t = int(i.op_str, 16)
        if i.address - 80 < t < i.address and t in idx:
            body = ins[idx[t]:k + 1]
            txt = " ; ".join(f"{b.mnemonic} {b.op_str}" for b in body)
            if len(body) <= maxlen and all(p.search(txt) for p in pats):
                print(hex(t), txt)

"""Scan a compiler DLL for small byte-loop hash functions (linear sweep with capstone)."""
import struct, sys, re, capstone
path = sys.argv[1]
d = open(path, "rb").read()
pe = struct.unpack_from("<I", d, 0x3c)[0]
opt = struct.unpack_from("<H", d, pe + 20)[0]
ib = struct.unpack_from("<I", d, pe + 24 + 28)[0]
o = pe + 24 + opt
vs, va, rs, ro = struct.unpack_from("<IIII", d, o + 8)
code = d[ro:ro + vs]
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
ins = []
off = 0
while off < len(code):
    got = False
    for i in md.disasm(code[off:], ib + va + off):
        ins.append(i); off = i.address - (ib + va) + i.size; got = True
    if not got or off < len(code):
        off += 1
idx = {i.address: k for k, i in enumerate(ins)}
for k, i in enumerate(ins):
    if i.mnemonic.startswith("j") and i.mnemonic != "jmp" and i.op_str.startswith("0x"):
        t = int(i.op_str, 16)
        if i.address - 64 < t < i.address and t in idx:
            body = ins[idx[t]:k + 1]
            txt = " ; ".join(f"{b.mnemonic} {b.op_str}" for b in body)
            if (re.search(r"mov[sz]x \w+, byte ptr", txt)
                    and re.search(r"(shl|rol|ror|shr|sar) \w+, (0x)?[0-9a-f]+|imul \w+, \w+, |lea \w+, \[\w+ \+ \w+\*[248]", txt)
                    and len(body) < 20):
                print(hex(t), txt)

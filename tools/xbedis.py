"""Tiny XBE disassembly helper: xbedis.py <xbe> <va> [count] | --callers <va>
A worktree has no orig/: `orig/default.xbe` then means the one of the main checkout."""
import os, struct, sys, capstone
import repo_paths
if len(sys.argv) < 3:
    sys.exit(__doc__)
path = sys.argv[1]
if not os.path.exists(path) and path.replace("\\", "/") == "orig/default.xbe":
    path = repo_paths.orig("default.xbe")
d = open(path, 'rb').read()
base = struct.unpack_from('<I', d, 0x104)[0]
nsec, secha = struct.unpack_from('<II', d, 0x11C)
secs = []
for i in range(nsec):
    fl, va, vsz, raw, rsz = struct.unpack_from('<IIIII', d, secha - base + i*56)
    secs.append((va, vsz, raw, rsz))
def read(va, n):
    for sva, vsz, raw, rsz in secs:
        if sva <= va < sva + rsz:
            o = raw + va - sva; return d[o:o+min(n, sva+rsz-va)]
    raise ValueError(hex(va))
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
if sys.argv[2] == '--callers':
    tgt = int(sys.argv[3], 16)
    sva, vsz, raw, rsz = secs[0]  # .text
    text = d[raw:raw+rsz]
    for i in range(len(text)-5):
        if text[i] in (0xE8, 0xE9):
            if sva + i + 5 + struct.unpack_from('<i', text, i+1)[0] == tgt:
                print(f"{'call' if text[i]==0xE8 else 'jmp '} from {sva+i:#010x}")
else:
    va = int(sys.argv[2], 16); n = int(sys.argv[3]) if len(sys.argv) > 3 else 30
    for ins in md.disasm(read(va, 0x1000), va):
        print(f"{ins.address:#010x}  {ins.bytes.hex():<20} {ins.mnemonic} {ins.op_str}")
        n -= 1
        if n <= 0: break

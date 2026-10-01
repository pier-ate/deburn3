import struct, sys
import os, glob
ISO = os.environ.get("B3_ISO") or glob.glob(os.path.join(os.path.dirname(__file__), "..", "*.iso"))[0]
BASE = 0x18300000
f = open(ISO, 'rb')
def rd(off, n): f.seek(BASE+off); return f.read(n)
hdr = rd(0x10000, 0x800)
root_sec, root_size = struct.unpack_from('<II', hdr, 0x14)
files = []
def walk(sec, size, path):
    data = rd(sec*0x800, size)
    stack = [0]; seen=set()
    while stack:
        o = stack.pop()
        if o in seen or o*4 >= len(data): continue
        seen.add(o)
        l, r, s, sz, attr, nl = struct.unpack_from('<HHIIBB', data, o*4)
        if l == 0xFFFF: continue
        name = data[o*4+14:o*4+14+nl].decode('latin1')
        p = path + '/' + name
        if attr & 0x10:
            if sz: walk(s, sz, p)
            files.append((p+'/', 0, s))
        else:
            files.append((p, sz, s))
        if l: stack.append(l)
        if r: stack.append(r)
walk(root_sec, root_size, '')
mode = sys.argv[1] if len(sys.argv)>1 else 'list'
if mode == 'list':
    tot=0
    for p, sz, s in sorted(files):
        tot+=sz; print(f"{sz:>12}  {p}")
    print("files:", len(files), "total bytes:", tot)
elif mode == 'extract':
    want = sys.argv[2]; out = sys.argv[3]
    for p, sz, s in files:
        if p.lower() == want.lower():
            open(out,'wb').write(rd(s*0x800, sz)); print("wrote", out, sz)

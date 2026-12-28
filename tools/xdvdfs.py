import struct, sys
import os, glob
import repo_paths                   # a worktree reads the disc image of its main checkout
ISO = os.environ.get("B3_ISO") or next(iter(glob.glob(os.path.join(glob.escape(repo_paths.INPUT_ROOT), "*.iso"))), None)
if not ISO:
    sys.exit("no disc image: put the .iso into " + repo_paths.INPUT_ROOT + " or set B3_ISO")
BASE = 0x18300000
f = open(ISO, 'rb')
# a trimmed XISO (tools/webpack_game.py) or another layout: the partition starts where the signature is
for _b in (0x18300000, 0, 0xFD90000, 0x2080000):
    f.seek(_b + 0x10000)
    if f.read(20) == b'MICROSOFT*XBOX*MEDIA':
        BASE = _b
        break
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
elif mode == 'extract-all':
    # the whole game partition into a folder (the PC port reads it as its D: drive)
    dest = sys.argv[2] if len(sys.argv) > 2 else 'disc'
    n = tot = 0
    for p, sz, s in sorted(files):
        target = os.path.join(dest, *p.strip('/').split('/'))
        if p.endswith('/'):
            os.makedirs(target, exist_ok=True)
            continue
        os.makedirs(os.path.dirname(target), exist_ok=True)
        with open(target, 'wb') as o:
            left, off = sz, s * 0x800
            while left > 0:
                chunk = rd(off, min(left, 1 << 22)); o.write(chunk); off += len(chunk); left -= len(chunk)
        n += 1; tot += sz
    print(f"wrote {n} files, {tot} bytes into {dest}")

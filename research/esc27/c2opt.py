"""esc27: locate c2.dll's -inl* option table entries and the code that reads their variables."""
import struct, re, sys, capstone
d = open('sdk/xdk5849/XDK/xbox/bin/vc71/C2.Dll', 'rb').read()
pe = struct.unpack_from('<I', d, 0x3C)[0]
nsec = struct.unpack_from('<H', d, pe + 6)[0]; opt = struct.unpack_from('<H', d, pe + 20)[0]
base = struct.unpack_from('<I', d, pe + 24 + 28)[0]; sh = pe + 24 + opt
secs = []
for i in range(nsec):
    nm = d[sh+i*40:sh+i*40+8].rstrip(b'\0'); vsz, va, rsz, raw = struct.unpack_from('<4I', d, sh+i*40+8)
    secs.append((nm, va, vsz, raw, rsz))
def off2va(o):
    for nm, va, vsz, raw, rsz in secs:
        if raw <= o < raw + rsz: return base + va + o - raw
def va2off(v):
    for nm, va, vsz, raw, rsz in secs:
        if base + va <= v < base + va + rsz: return raw + v - base - va
if __name__ == '__main__':
    for m in re.finditer(rb'-inl[A-Za-z0-9]*#?\x00', d):
        sva = off2va(m.start()); s = m.group()[:-1].decode()
        refs = [o for o in range(0, len(d) - 4, 1) if d[o:o+4] == struct.pack('<I', sva)] if True else []
        print(s, hex(sva), [hex(off2va(r)) + ':' + ' '.join(hex(x) for x in struct.unpack_from('<4I', d, r)) for r in refs])

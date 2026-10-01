import struct, sys, datetime
d = open(sys.argv[1],'rb').read()
base = struct.unpack_from('<I', d, 0x104)[0]
def va(a): return a - base
def cstr(o):
    e = d.index(b'\0', o); return d[o:e].decode('latin1')
hsz, isz, ihsz, ts, certa, nsec, secha = struct.unpack_from('<IIIIIII', d, 0x108)
print(f"base={base:#x} imagesize={isz:#x} timestamp={datetime.datetime.fromtimestamp(ts, datetime.timezone.utc)}")
entry = struct.unpack_from('<I', d, 0x128)[0]
print(f"entry(enc)={entry:#x} retail-xor={entry^0xA8FC57AB:#x}")
for name, off in [('debug path',0x14C),('debug file',0x150)]:
    a = struct.unpack_from('<I', d, off)[0]; print(name, repr(cstr(va(a))) if a else None)
c = va(certa)
tid = struct.unpack_from('<I', d, c+8)[0]
title = d[c+12:c+12+80].decode('utf-16le').rstrip('\0')
print(f"title id={tid:#010x} name={title!r} region={struct.unpack_from('<I',d,c+0xA0)[0]:#x} ver={struct.unpack_from('<I',d,c+0xAC)[0]:#x}")
print("sections:")
for i in range(nsec):
    o = va(secha) + i*56
    fl, vaddr, vsz, raddr, rsz, nameaddr = struct.unpack_from('<IIIIII', d, o)
    print(f"  {cstr(va(nameaddr)):10} va={vaddr:#010x} vsz={vsz:#9x} raw={raddr:#9x} rsz={rsz:#9x} flags={fl:#x}")
nlib, liba = struct.unpack_from('<II', d, 0x160)
print("libraries:")
for i in range(nlib):
    o = va(liba)+i*16
    nm = d[o:o+8].rstrip(b'\0').decode(); mj,mn,bd,fl = struct.unpack_from('<HHHH', d, o+8)
    print(f"  {nm:8} {mj}.{mn}.{bd} flags={fl:#x}")

import struct, capstone, sys
sys.path.insert(0, 'research/esc27')
from c2opt import d, secs, base, va2off
names = {0x10881960:'userinl',0x10881968:'fcsa',0x1088196c:'crmax',0x10881970:'ocsa4',0x10881974:'ocsa3',0x10881978:'ocsa2',
 0x1088197c:'ocsa1',0x10881980:'nlw',0x1088195c:'nobr',0x10881984:'nold',0x10881988:'noln',0x1088198c:'nild',0x10881990:'niln',
 0x10881994:'d',0x10881998:'ld',0x1088199c:'flcsw',0x108819a0:'fcsw',0x108819a4:'T',0x108819a8:'S'}
if __name__ == "__main__":
  for v, n in sorted(names.items()):
      print(n, hex(v), struct.unpack_from('<i', d, va2off(v))[0])
if __name__ == "__main__":
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    nm, va, vsz, raw, rsz = [s for s in secs if s[0] == b'.text'][0]
    code = d[raw:raw + rsz]
    for v, n in names.items():
        pat = struct.pack('<I', v)
        i = code.find(pat)
        while i >= 0:
            print('ref', n, hex(base + va + i))
            i = code.find(pat, i + 1)

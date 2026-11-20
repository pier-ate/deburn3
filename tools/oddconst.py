"""List the .rdata float constants a game function uses that are not the nearest float of a short
decimal: a hint that the source folded an expression of literals (1.2f - 1.0f = 0.20000005, esc38,
0xC4450). The harness masks constant addresses, so a wrong literal value is invisible to it.

usage: python tools/oddconst.py 0x<va> [0x<va> ...]   (default: the VAs in build/esc/xmm.txt)
Most hits are unit factors (180/pi, 1/255, 30 mph in m/s); judge by eye."""
import sys, struct, re, csv
import os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from xbe import Xbe
import capstone
from xbedata import read
import repo_paths
x=Xbe(repo_paths.orig('default.xbe'))
sizes={int(r['va'],16):int(r['size']) for r in csv.DictReader(open(repo_paths.build_map('functions.csv')))}
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
def f32(v): return struct.unpack('<f',struct.pack('<f',v))[0]
def short(v):
    if v != v or abs(v) > 3e38: return 0
    for d in range(1,7):
        if f32(float('%.*g'%(d,v)))==v: return d
    return 99
vas=[int(a,16) for a in (sys.argv[1:] or [l.split()[0] for l in open('build/esc/xmm.txt')])]
for va in vas:
    n=sizes.get(va,0x300); code,_=read(x,va,n)
    hits=set()
    for i in md.disasm(code,va):
        for m in re.finditer(r'dword ptr \[(0x[0-9a-f]+)\]', i.op_str):
            a=int(m.group(1),16)
            if 0x390000<=a<0x3c0000:
                v=struct.unpack('<f',read(x,a,4)[0])[0]
                if short(v)>5 and abs(v)<1e6 and abs(v)>1e-6: hits.add((a,v))
    if hits: print('%#x'%va, ' '.join('%#x=%r'%h for h in sorted(hits)))

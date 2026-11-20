"""Field-offset scanner: linear register-tag tracking over game functions.
usage: fieldscan.py <tu decomp .c> <rulesfile-ish preset> [--va 0x..]
Presets:
  partfx : ROOT = reg that loads both [r+0x14] and [r+0x18]; ROOT+0x10->OWN, OWN+0x40->SRC, ROOT+0x14->POSE, ROOT+0x18->MODEL
  custom via --root-regs  'va:reg,...'   (reg holding the root at function entry)
"""
import re, sys, struct, collections, capstone
from capstone import x86
import os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths
XBE = repo_paths.orig('default.xbe')
MINHIT = int(os.environ.get('MINHIT', '2'))
d = open(XBE, 'rb').read()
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
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.detail = True

def funcs_of(cfile):
    out = []
    for m in re.finditer(r'==== (\S+) @ 0x([0-9a-fA-F]+)\s+size 0x([0-9a-fA-F]+)', open(cfile).read()):
        out.append((int(m.group(2), 16), int(m.group(3), 16), m.group(1)))
    return out

FAM = {'eax':'eax','ax':'eax','al':'eax','ah':'eax','ebx':'ebx','bx':'ebx','bl':'ebx','bh':'ebx','ecx':'ecx','cx':'ecx','cl':'ecx','ch':'ecx',
       'edx':'edx','dx':'edx','dl':'edx','dh':'edx','esi':'esi','si':'esi','edi':'edi','di':'edi','ebp':'ebp','esp':'esp'}

def scan(va, size, chain, roots, acc, rootdisps=(0x14, 0x18)):
    """chain: {(tag, disp): newtag}; roots: set of regs tagged ROOT at entry (or 'auto')."""
    insns = list(md.disasm(read(va, size), va))
    if roots == 'auto':
        cnt = collections.defaultdict(set)
        for ins in insns:
            for op in ins.operands:
                if op.type == x86.X86_OP_MEM and op.mem.base and op.mem.index == 0:
                    r = ins.reg_name(op.mem.base)
                    if op.mem.disp in rootdisps and ins.mnemonic == 'mov':
                        cnt[r].add(op.mem.disp)
        roots = {r for r, s in cnt.items() if len(s) >= MINHIT and r not in ('esp', 'ebp')}
    tags = {r: ('CAR' if rootdisps[0] == 0xCC0 else 'ROOT') for r in roots}
    slots = {}
    for ins in insns:
        ops = ins.operands
        if ins.mnemonic == 'mov' and len(ops) == 2 and ops[0].type == x86.X86_OP_MEM and ops[1].type == x86.X86_OP_REG            and ins.reg_name(ops[0].mem.base) in ('esp', 'ebp') and ops[0].mem.index == 0:
            k = (ins.reg_name(ops[0].mem.base), ops[0].mem.disp)
            t = tags.get(FAM.get(ins.reg_name(ops[1].reg)))
            if t: slots[k] = t
            else: slots.pop(k, None)
        if ins.mnemonic == 'mov' and len(ops) == 2 and ops[0].type == x86.X86_OP_REG and ops[1].type == x86.X86_OP_MEM            and ops[1].mem.base and ins.reg_name(ops[1].mem.base) in ('esp', 'ebp') and ops[1].mem.index == 0:
            k = (ins.reg_name(ops[1].mem.base), ops[1].mem.disp)
            dst = FAM.get(ins.reg_name(ops[0].reg))
            if k in slots and dst:
                tags[dst] = slots[k]; continue
        # record memory accesses
        for op in ops:
            if op.type == x86.X86_OP_MEM and op.mem.base and op.mem.index == 0:
                r = FAM.get(ins.reg_name(op.mem.base))
                if r in tags:
                    acc[tags[r]][op.mem.disp].add((op.size, ins.mnemonic, va))
            elif op.type == x86.X86_OP_MEM and op.mem.base and op.mem.index:
                r = FAM.get(ins.reg_name(op.mem.base))
                if r in tags:
                    acc[tags[r]][op.mem.disp].add((op.size, ins.mnemonic + '[idx*%d]' % op.mem.scale, va))
        # update tags
        if len(ops) >= 1 and ops[0].type == x86.X86_OP_REG:
            dst = FAM.get(ins.reg_name(ops[0].reg))
            if dst is None:
                continue
            new = None
            if ins.mnemonic in ('mov',) and len(ops) == 2:
                s = ops[1]
                if s.type == x86.X86_OP_MEM and s.mem.base and s.mem.index == 0:
                    sr = FAM.get(ins.reg_name(s.mem.base))
                    if sr in tags:
                        new = chain.get((tags[sr], s.mem.disp))
                elif s.type == x86.X86_OP_REG:
                    sr = FAM.get(ins.reg_name(s.reg))
                    new = tags.get(sr)
            elif ins.mnemonic == 'lea' and ops[1].mem.index == 0 and ops[1].mem.base:
                sr = FAM.get(ins.reg_name(ops[1].mem.base))
                if sr in tags and ops[1].mem.disp == 0:
                    new = tags[sr]
            if ins.mnemonic in ('cmp', 'test', 'push'):
                continue
            if ins.mnemonic.startswith('j') or ins.mnemonic == 'call':
                if ins.mnemonic == 'call':
                    for r in ('eax', 'ecx', 'edx'):
                        tags.pop(r, None)
                continue
            if new: tags[dst] = new
            else: tags.pop(dst, None)
        elif ins.mnemonic == 'call':
            for r in ('eax', 'ecx', 'edx'):
                tags.pop(r, None)
    return roots

def main():
    cfile, preset = sys.argv[1], sys.argv[2]
    only = [int(x, 16) for x in sys.argv[3:]]
    if preset == 'partfx':
        chain = {('ROOT', 0x10): 'DEF', ('DEF', 0x40): 'MODEL', ('ROOT', 0x14): 'DMG', ('ROOT', 0x18): 'MODEL'}
    acc = collections.defaultdict(lambda: collections.defaultdict(set))
    import glob
    files = glob.glob(cfile)
    if preset == 'car':
        chain = {('CAR', 0xCC0): 'DEF', ('CAR', 0xCC4): 'DMG', ('DEF', 0x40): 'MODEL'}
    for f in files:
      for va, size, name in funcs_of(f):
        if only and va not in only: continue
        if preset == 'car':
            r = scan(va, size, chain, 'auto', acc, (0xCC0, 0xCC4))
        else:
            scan(va, size, chain, 'auto', acc)
    for tag in sorted(acc):
        print('=== %s' % tag)
        for disp in sorted(acc[tag]):
            s = acc[tag][disp]
            sizes = sorted({x[0] for x in s}); mn = sorted({x[1] for x in s}); vas = sorted({x[2] for x in s})
            print('  +0x%04X sz=%s %-40s %s' % (disp & 0xffffffff, sizes, ','.join(mn)[:40], ' '.join('%X' % v for v in vas[:8]) + (' ...%d' % len(vas) if len(vas) > 8 else '')))
main()

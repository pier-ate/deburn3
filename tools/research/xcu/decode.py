import sys, struct, pickle, re
sys.path.insert(0, 'tools')
from xbe import Xbe
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_MEM, X86_OP_IMM
x = Xbe('orig/default.xbe')
T0, T1 = 0x3B2390, 0x3BFDAC
tab = struct.unpack('<%dI' % ((T1-T0)//4), x.read_va(T0, T1-T0))
print(len(tab), sum(1 for t in tab if t == 0))
md = Cs(CS_ARCH_X86, CS_MODE_32); md.detail = True
entries = []
for i, t in enumerate(tab):
    if t == 0:
        entries.append(dict(i=i, va=0, ins=[], kind='null', dests=[], srcs=[], fp=('NULL',))); continue
    code = x.read_va(t, 0x400)
    ins = []; 
    for ii in md.disasm(code, t):
        ins.append(ii)
        if ii.mnemonic in ('ret', 'jmp') : break
        if len(ins) > 300: break
    # stores: memory destination op[0] mem with no base, in write instruction
    dests=[]; srcs=[]; fp=[]
    for ii in ins:
        ops = ii.operands
        s = ii.mnemonic
        parts=[]
        for k, op in enumerate(ops):
            if op.type == X86_OP_MEM and op.mem.base == 0 and op.mem.index == 0:
                a = op.mem.disp & 0xffffffff
                is_store = (k == 0 and len(ops) == 2 and s.startswith(('mov','fst','fistp')) ) or (k==0 and s in ('fstp','fst','fistp'))
                if is_store:
                    dests.append(a); parts.append('[D]')
                else:
                    srcs.append(a); parts.append('[%x]' % a)
            elif op.type == X86_OP_MEM:
                parts.append('m(%d,%d,%x)' % (op.mem.base, op.mem.index, op.mem.disp & 0xffffffff))
            elif op.type == X86_OP_IMM:
                v = op.imm & 0xffffffff
                if s == 'call' or s=='jmp': parts.append('%x' % v)
                elif 0x10000 <= v < 0x800000 and s in ('mov','push'): parts.append('I'); 
                else: parts.append('%x' % v)
            else:
                parts.append(ii.reg_name(op.reg))
        fp.append(s + ' ' + ','.join(parts))
    entries.append(dict(i=i, va=t, n=len(ins), dests=dests, srcs=srcs, fp=tuple(fp),
        text=[f'{a.address:x}: {a.mnemonic} {a.op_str}' for a in ins]))
pickle.dump(entries, open('build/agent_xcu/entries.pkl','wb'))
from collections import Counter
c = Counter(e['fp'] for e in entries)
print('distinct fp', len(c))
for f, n in c.most_common(15): print(n, f)

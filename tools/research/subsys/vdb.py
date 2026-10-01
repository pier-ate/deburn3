import sys, csv, struct, collections, json
sys.path.insert(0, 'tools')
from xbe import Xbe
import capstone
from capstone import x86 as X
x = Xbe('orig/default.xbe')
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.detail = True
funcs = {int(r['va'], 16): int(r['size']) for r in csv.DictReader(open('build/map/functions.csv'))}
def u32(a):
    try: return struct.unpack('<I', x.read_va(a, 4))[0]
    except Exception: return None
def cstr(a):
    try:
        b = x.read_va(a, 300); return b[:b.index(0)].decode('latin1')
    except Exception: return None
def f32(v): return struct.unpack('<f', struct.pack('<I', v))[0] if v is not None else None
REG_GRP, REG_VAR = 0x1aedb0, 0x1aee20
callers = collections.Counter()
for r in csv.DictReader(open('build/map/calls.csv')):
    if int(r['callee_va'], 16) in (REG_GRP, REG_VAR) and int(r['caller_va'], 16) not in (REG_VAR,):
        callers[int(r['caller_va'], 16)] += 1
out = []
for fva in sorted(callers):
    code = x.read_va(fva, funcs[fva])
    regs = {}; stack = []; last = None; ent = set()
    def val(op, ins):
        if op.type == X.X86_OP_IMM: return op.imm & 0xffffffff
        if op.type == X.X86_OP_REG: return regs.get(ins.reg_name(op.reg))
        if op.type == X.X86_OP_MEM:
            if op.mem.base == 0 and op.mem.index == 0:
                a = op.mem.disp & 0xffffffff
                return ('mem', a)
            return None
    def resolve(v):
        if isinstance(v, tuple) and v[0] == 'mem':
            return u32(v[1]) if v[1] < 0x3b2360 + 0x6844c else None
        return v
    for ins in md.disasm(code, fva):
        m = ins.mnemonic; ops = ins.operands
        if m == 'push':
            stack.append(val(ops[0], ins))
        elif m == 'pop':
            if stack: stack.pop()
        elif m in ('mov', 'lea') and ops[0].type == X.X86_OP_REG:
            r = ins.reg_name(ops[0].reg)
            if last is not None and last['kind'] == 'direct':
                if m == 'mov' and ops[1].type == X.X86_OP_REG and ins.reg_name(ops[1].reg) in ent: ent.add(r)
                elif r in ent: ent.discard(r)
            if m == 'lea':
                regs[r] = None
            else:
                regs[r] = val(ops[1], ins)
        elif m == 'xor' and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg:
            regs[ins.reg_name(ops[0].reg)] = 0
        elif m == 'add' and ops[0].type == X.X86_OP_REG:
            regs[ins.reg_name(ops[0].reg)] = None
        elif m == 'sub' and ops[0].type == X.X86_OP_REG and ins.reg_name(ops[0].reg) == 'esp':
            stack += [None] * (ops[1].imm // 4)
        elif m == 'call' and ops[0].type == X.X86_OP_IMM:
            t = ops[0].imm
            if t == REG_GRP:
                a = stack[-3:][::-1] if len(stack) >= 3 else [None]*3
                name = cstr(resolve(a[0])) if resolve(a[0]) else None
                grp = cstr(resolve(a[1])) if resolve(a[1]) else None
                last = dict(func=fva, site=ins.address, kind='direct', name=name, group=grp, cfg=cstr(resolve(regs.get('ebx'))) if resolve(regs.get('ebx')) else None, flags=resolve(a[2]))
                out.append(last); del stack[-3:]
                ent = {'eax'}
            elif t == REG_VAR:
                a = stack[-6:][::-1] if len(stack) >= 6 else [None]*6
                name = cstr(resolve(regs.get('edx'))) if resolve(regs.get('edx')) else None
                grp = cstr(resolve(regs.get('ecx'))) if resolve(regs.get('ecx')) else None
                var = resolve(a[1]); cfg = resolve(a[2])
                rec = dict(func=fva, site=ins.address, kind='var', name=name, group=grp, cfg=cstr(cfg) if cfg else None,
                           var=var, type=2, rmin=f32(resolve(a[3])) if isinstance(resolve(a[3]), int) else None,
                           rmax=f32(resolve(a[4])) if isinstance(resolve(a[4]), int) else None, count=resolve(a[5]))
                if isinstance(var, int):
                    rec['default'] = f32(u32(var))
                out.append(rec); del stack[-6:]
            else:
                pass
            for r_ in ('eax', 'ecx', 'edx'): regs[r_] = None
            if t not in (REG_GRP,) : ent = set()
        elif m == 'mov' and ops[0].type == X.X86_OP_MEM and last is not None and last['kind'] == 'direct':
            # mov byte [esi+0x1e], type / mov [esi], var / [esi+0x1c] count
            if ops[0].mem.base and ins.reg_name(ops[0].mem.base) in ent:
                d = ops[0].mem.disp; v = val(ops[1], ins)
                if d == 0x1e and v: last['type'] = resolve(v)
                elif d == 0: 
                    last['var'] = v
                    if isinstance(v, int):
                        raw_ = u32(v); last['default_raw'] = raw_
                        last['default'] = f32(raw_) if last.get('type') in (2, None) else raw_
                elif d == 0x1c: last['count'] = v
                elif d == 4: last['rmax_reg'] = v
                elif d == 8: last['rmin_reg'] = v
        elif m == 'movss' and ops[0].type == X.X86_OP_MEM and last is not None and last['kind']=='direct' and ops[0].mem.base and ins.reg_name(ops[0].mem.base) in ent and ops[0].mem.disp==0x1e: pass
        elif m == 'ret': break
# fix types: direct type-1 int defaults
for r in out:
    if r['kind']=='direct' and r.get('type')==1 and r.get('default_raw') is not None: r['default']=r['default_raw']
    if r['kind']=='direct' and r.get('type')==2 and r.get('default_raw') is not None: r['default']=f32(r['default_raw'])
with open('build/agent_subsys/vdb_entries.csv','w',newline='') as f:
    w=csv.writer(f); w.writerow(['func','site','cfg','group','name','type','var','default','count','rmin','rmax'])
    for r in out:
        v=r.get('var'); w.writerow([hex(r['func']),hex(r['site']),r.get('cfg') or '',r.get('group'),r.get('name'),r.get('type'),hex(v) if isinstance(v,int) else '',r.get('default'),r.get('count'),r.get('rmin'),r.get('rmax')])
json.dump(out, open('build/agent_subsys/vdb.json', 'w'), indent=1)
print(len(out))
c = collections.Counter((r.get('cfg'), r.get('type')) for r in out)
for k, v in sorted(c.items(), key=lambda kv: str(kv)): print(k, v)
print(sum(1 for r in out if not r.get('name')), 'unnamed', sum(1 for r in out if not r.get('group')), 'nogroup')

from common import *
import pickle, collections, re
D = pickle.load(open('dis.pkl','rb'))
VT = pickle.load(open('vt.pkl','rb'))
REGS = ['eax','ebx','ecx','edx','esi','edi','ebp']
SUB = {'al':'eax','ah':'eax','ax':'eax','bl':'ebx','bh':'ebx','bx':'ebx','cl':'ecx','ch':'ecx','cx':'ecx',
       'dl':'edx','dh':'edx','dx':'edx','si':'esi','di':'edi','bp':'ebp'}
memre = re.compile(r'\[([^\]]+)\]')
def parse_mem(s):
    """returns (basereg or None, disp) or None if indexed"""
    m = memre.search(s)
    if not m: return None
    e = m.group(1).replace(' ', '')
    if '*' in e: return None
    parts = re.findall(r'[+-]?[^+-]+', e)
    base = None; disp = 0; nreg = 0
    for p in parts:
        sg = -1 if p[0]=='-' else 1
        p = p.lstrip('+-')
        if p.startswith('0x') or p.isdigit(): disp += sg*int(p, 0)
        else:
            nreg += 1; base = p
    if nreg > 1: return None
    return (base, disp)
def addv(v, k):
    if v is None: return None
    if k == 0: return v
    if v[0]=='c': return ('c', (v[1]+k) & 0xffffffff)
    if v[0] in ('a','s'): return (v[0], v[1], v[2]+k)
    if v[0] == 'u': return ('u+', v, k)
    if v[0] == 'u+': return ('u+', v[1], v[2]+k)
    return ('u+', v, k)
def run(f, entry, record, want_mem=False):
    ins = D[f]
    # loop heads
    back = {}
    for a,sz,m,o in ins:
        if m.startswith('j') and o.startswith('0x'):
            t = int(o,16)
            if f <= t <= a: back[t] = max(back.get(t,0), a)
    loopw = {}
    for t,e in back.items():
        w = set()
        for a,sz,m,o in ins:
            if t <= a <= e:
                d = o.split(',')[0].strip()
                if d in REGS: w.add(d)
                if d in SUB: w.add(SUB[d])
                if m == 'call': w |= {'eax','ecx','edx'}
                if m.startswith(('rep','movs','stos','lods')): w |= {'esi','edi','ecx','eax'}
        loopw[t] = w
    st = dict(entry); espoff = 0; stack = {}
    def val_of(opnd):
        opnd = opnd.strip()
        if opnd in REGS: return st.get(opnd)
        if re.fullmatch(r'0x[0-9a-f]+|\d+', opnd): return ('c', int(opnd,0))
        if '[' in opnd:
            pm = parse_mem(opnd)
            if pm is None: return None
            b, d = pm
            if b == 'esp':
                return stack.get(espoff+d) if espoff+d < 0 else ('s', (espoff+d-4)//4, 0) if (espoff+d) >= 4 else None
            bv = ('c',0) if b is None else st.get(b)
            if bv is None: return None
            if bv[0] in ('c','a','s','u','u+'): return ('m', addv(bv, d), 0)
            return ('m', ('u+', bv, d), 0)
        return None
    def memaddr(opnd):
        pm = parse_mem(opnd)
        if pm is None: return None
        b, d = pm
        if b == 'esp': return ('stk', espoff+d)
        bv = ('c',0) if b is None else st.get(b)
        if bv is None: return None
        return addv(bv, d) if bv[0] in ('c','a','s','u','u+') else ('m*', bv, d)
    pending = collections.defaultdict(list)   # target -> [(st, espoff, stack)]
    dead = False
    def merge(states, a):
        base = dict(states[0][0]); eo = states[0][1]; stk = dict(states[0][2])
        for s2, e2, k2 in states[1:]:
            for r in REGS:
                if base.get(r) != s2.get(r): base[r] = ('u', a, r)
            for k in list(stk):
                if k2.get(k) != stk[k]: stk[k] = None
        return base, eo, stk
    for a,sz,m,o in ins:
        if a in pending or dead:
            states = list(pending.pop(a, []))
            if not dead: states.append((st, espoff, stack))
            if states:
                st, espoff, stack = merge(states, a)
            else:
                st = {r: ('u', a, r) for r in REGS}
            dead = False
        if a in loopw:
            for r in loopw[a]: st[r] = ('u', a, r)
        ops = [x.strip() for x in o.split(',')] if o else []
        dst = ops[0] if ops else ''
        if m != 'lea' and '[' in o and want_mem:
            for op_ in ops:
                if '[' in op_:
                    ma_ = memaddr(op_)
                    szw = op_.split(' ptr')[0] if ' ptr' in op_ else 'dword'
                    record('mem', f, a, ma_, {'byte':1,'word':2,'dword':4,'qword':8,'xmmword':16,'tbyte':10}.get(szw,4))
        if m == 'mov' and len(ops)==2:
            if dst in REGS:
                st[dst] = val_of(ops[1]) or ('u', a, dst)
            elif '[' in dst:
                v = val_of(ops[1])
                ma = memaddr(dst)
                if ma and ma[0]=='stk': stack[ma[1]] = v
                record('store', f, a, ma, v, dst)
            elif dst in SUB: st[SUB[dst]] = ('u', a, SUB[dst])
        elif m == 'lea' and dst in REGS:
            ma = memaddr(ops[1]); st[dst] = ma if ma and ma[0] in ('c','a','s','u','u+') else ('u', a, dst)
        elif m in ('add','sub') and dst in REGS and len(ops)==2 and re.fullmatch(r'0x[0-9a-f]+|\d+', ops[1]):
            k = int(ops[1],0); st[dst] = addv(st.get(dst), k if m=='add' else -k)
        elif m == 'xor' and dst in REGS and ops[1]==dst: st[dst] = ('c',0)
        elif m == 'push':
            espoff -= 4; stack[espoff] = val_of(dst)
        elif m == 'pop':
            if dst in REGS: st[dst] = stack.get(espoff) or ('u', a, dst)
            espoff += 4
        elif m in ('add','sub') and dst == 'esp':
            try: k=int(ops[1],0); espoff += k if m=='add' else -k
            except: pass
        elif m == 'call':
            args = {r: st.get(r) for r in REGS}
            sargs = [stack.get(espoff+4*i) for i in range(6)]
            record('call', f, a, o, args, sargs)
            for r in ('eax','ecx','edx'): st[r] = ('u', a, r)
        elif m == 'jmp' and o.startswith('0x') and int(o,16) in D and int(o,16) != f:
            record('call', f, a, o, {r: st.get(r) for r in REGS}, [stack.get(espoff+4*i) for i in range(6)])
        elif m == 'jmp' and '[' in o:
            record('call', f, a, o, {r: st.get(r) for r in REGS}, [stack.get(espoff+4*i) for i in range(6)])
        elif m.startswith('ret'):
            dead = True
        else:
            U = lambda r: ('u', a, r)
            if dst in REGS: st[dst] = U(dst)
            elif dst in SUB: st[SUB[dst]] = U(SUB[dst])
            if m in ('cdq',): st['edx']=U('edx')
            if m in ('mul','div','idiv') or (m=='imul' and len(ops)==1): st['eax']=U('eax'); st['edx']=U('edx')
            if m.startswith(('rep','movs','stos','lods','scas','cmps')): st['esi']=U('esi'); st['edi']=U('edi'); st['ecx']=U('ecx')
            if m == 'xchg':
                for r in ops:
                    if r in REGS: st[r]=U(r)
        if m.startswith('j') and o.startswith('0x'):
            t = int(o,16)
            if t > a: pending[t].append((dict(st), espoff, dict(stack)))
            if m == 'jmp': dead = True
        elif m == 'jmp': dead = True

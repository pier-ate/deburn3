from common import *
import pickle, collections, re
D = pickle.load(open('dis.pkl','rb'))
RS, RE = 0x36B7C0, 0x3B2354
TS, TE = 0x11000, 0x2CC200
def slotok(v):
    return v in CODESTARTS
def _old_slotok(v):
    if v is None or not (TS <= v < TE): return False
    if v in FUNCS: return True
    return v % 16 == 0 and func_of(v) is None
hexre = re.compile(r'0x[0-9a-f]+$')
cands = collections.defaultdict(list)
for f, ins in D.items():
    for a, sz, m, o in ins:
        if m != 'mov' or '*' in o: continue
        mm = hexre.search(o)
        if not mm: continue
        v = int(mm.group(0), 16)
        if RS <= v < RE and o.count(',')==1 and not o.split(',')[1].strip().startswith('dword ptr'):
            if slotok(u32(v)):
                cands[v].append((a, f, o))
print(len(cands))
inrunmiss = [hex(v) for v in cands if not is_code_ptr(u32(v))]
print('starts whose slot0 not Ghidra game/rw start', inrunmiss)
# isolated ones: vtable start with next slot not code
iso=[hex(v) for v in cands if not slotok(u32(v+4))]
print('1-slot isolated', iso)
pickle.dump(dict(cands), open('cands.pkl','wb'))

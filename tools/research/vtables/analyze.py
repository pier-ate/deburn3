from common import *
import pickle, collections, re
D = pickle.load(open('dis.pkl','rb'))
RS, RE = 0x36B7C0, 0x3B2354
TS, TE = 0x11000, 0x2CC200
def slotok(v):
    return v in CODESTARTS
def _old_slotok(v):
    if v is None or not (TS <= v < TE): return False
    if not (GAME[0] <= v < GAME[1] or RW[0] <= v < RW[1]): return v in FUNCS
    if v in FUNCS: return True
    return v % 16 == 0 and func_of(v) is None
def widechar(v): return (v & 0xFF00FF00) == 0
runs, _ = pickle.load(open('runs.pkl','rb'))
cands = pickle.load(open('cands.pkl','rb'))
starts_d, drefs = pickle.load(open('starts.pkl','rb'))
starts = {}
for v,l in cands.items():
    s0 = u32(v)
    if s0 % 16 or (widechar(s0) and not slotok(u32(v+4))): continue
    starts[v] = 'code'
for v in drefs:
    starts.setdefault(v, 'data')
# extents
VT = {}
for v in sorted(starts):
    slots = []; a = v
    while True:
        slots.append(u32(a)); a += 4
        if a in starts or not slotok(u32(a)): break
    VT[v] = dict(slots=slots, ref=starts[v])
# unreferenced heads of runs
covered = set()
for v,d in VT.items():
    for i in range(len(d['slots'])): covered.add(v+4*i)
for s,n in runs:
    a = s
    while a < s+4*n:
        if a in covered: a += 4; continue
        b = a
        while b < s+4*n and b not in covered: b += 4
        VT[a] = dict(slots=[u32(x) for x in range(a,b,4)], ref='none')
        a = b
pickle.dump(VT, open('vt.pkl','wb'))
print(len(VT), sum(len(d['slots']) for d in VT.values()))
print(collections.Counter(d['ref'] for d in VT.values()))
for v,d in sorted(VT.items()):
    if d['ref']=='none': print('unref', hex(v), len(d['slots']), region(d['slots'][0]))
# drop wide-char false positives
for v in list(VT):
    s = VT[v]['slots']
    if sum(widechar(x) for x in s) * 2 >= len(s): del VT[v]
pickle.dump(VT, open('vt.pkl','wb'))
print('after widechar filter', len(VT), sum(len(d['slots']) for d in VT.values()), collections.Counter(d['ref'] for d in VT.values()))

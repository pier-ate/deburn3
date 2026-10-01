from common import *
import capstone, pickle, csv, re
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
tx = [s for s in SECS if s['name']=='.text'][0]
T = X.d[tx['raw']:tx['raw']+tx['rsize']]
def b(va): return T[va-0x11000]
# direct call targets
calltargets = set()
for r in csv.DictReader(open(r'C:\Users\user\Projects\burnout3recomp\build\map\calls.csv')):
    calltargets.add(int(r['callee_va'],16))
aligned_regions = [(0x11000,0x1CF05E),(0x1D7030,0x20F9AE),(0x257580,0x2CC200)]
starts = set()
for lo,hi in aligned_regions:
    for a in range((lo+15)&~15, hi, 16):
        if a == lo or b(a-1) == 0xCC and b(a) != 0xCC: starts.add(a)
        elif a in FUNCS and a in calltargets: starts.add(a)
# rdata pointers to aligned code addresses (vtable slots / fn tables)
extra = set()
rd_ = [s for s in SECS if s['name'] in ('.rdata','.data')]
for s in rd_:
    for va in range(s['va'], s['va']+s['rsize']-3, 4):
        v = u32(va)
        if any(lo<=v<hi for lo,hi in aligned_regions) and v%16==0 and v in FUNCS: extra.add(v)
def disas_all(starts):
    ss = sorted(starts); out = {}
    for i,s in enumerate(ss):
        hi = next(h for l,h in aligned_regions if l<=s<h)
        e = min(ss[i+1] if i+1<len(ss) else hi, hi)
        lst = []
        for ins in md.disasm(T[s-0x11000:e-0x11000], s):
            if ins.mnemonic == 'int3': break
            lst.append((ins.address, ins.size, ins.mnemonic, ins.op_str))
        # truncate at embedded switch tables
        tabs = []
        for a_,sz_,m_,o_ in lst:
            for h in re.findall(r'0x[0-9a-f]+', o_):
                t_ = int(h,16)
                if s < t_ < e and '[' in o_ and ('*' in o_ or m_.startswith('movzx')) : tabs.append(t_)
        if tabs:
            cut = min(tabs); lst = [x for x in lst if x[0] < cut]
        out[s] = lst
    return ss, out
ss, out = disas_all(starts)
import bisect
ok = set()
for v in extra - starts:
    i = bisect.bisect_right(ss, v) - 1
    lst = out[ss[i]]
    prev = [x for x in lst if x[0] < v]
    if not prev: ok.add(v); continue
    pv = int.from_bytes(T[v-4-0x11000:v-0x11000],'little')
    if v-0x4000 <= pv < v: ok.add(v); continue   # preceded by a switch-table entry
    last = prev[-1]
    if last[0] + last[1] == v and (last[2].startswith('ret') or last[2] == 'jmp'): ok.add(v)
    elif last[0] + last[1] < v: ok.add(v)   # beyond function's int3 end
print('extra accepted', len(ok), 'rejected', [hex(x) for x in sorted(extra - starts - ok)])
starts |= ok
ss, out = disas_all(starts)
# keep Ghidra for packed regions
old = pickle.load(open('dis_ghidra.pkl','rb'))
for f,l in old.items():
    if not any(lo<=f<hi for lo,hi in aligned_regions): out[f] = l
pickle.dump(out, open('dis2.pkl','wb'))
pickle.dump(set(ss), open('mystarts.pkl','wb'))
g = set(f for f in FUNCS if any(lo<=f<hi for lo,hi in aligned_regions[:2]))
m = set(f for f in ss if f < 0x257580)
print('mine', len(m), 'ghidra', len(g), 'mine-only', len(m-g), 'ghidra-only', len(g-m))
print('ghidra-only sample', [hex(x) for x in sorted(g-m)[:30]])

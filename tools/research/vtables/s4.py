from common import *
import pickle, collections
runs, refs = pickle.load(open('runs.pkl','rb'))
inrun = {}
for s,n in runs:
    for t in range(s, s+4*n, 4): inrun[t]=s
# .data refs
dsec=[s for s in SECS if s['name']=='.data'][0]
drefs=collections.defaultdict(list)
for va in range(dsec['va'], dsec['va']+dsec['rsize']-3, 4):
    v=u32(va)
    if v in inrun or (0x36B7C0<=v<0x3B2354 and any(s-8<=v<s for s,_ in runs)): drefs[v].append(va)
print('data refs into runs', {hex(k):[hex(x) for x in v] for k,v in drefs.items()})
# kinds of code refs into runs
kinds=collections.Counter()
for t,l in refs.items():
    if t in inrun:
        for a,m,o,f in l:
            k = m+' '+('[idx]' if '*' in o else ('mem' if '[' in o else 'imm'))
            kinds[k]+=1
print(kinds)
# refs landing in run interior that are not 'mov [..], imm'
for t,l in sorted(refs.items()):
    if t in inrun:
        for a,m,o,f in l:
            if not (m=='mov' and o.startswith('dword ptr [') and o.endswith(hex(t))):
                print(hex(t), hex(a), m, o, region(a))

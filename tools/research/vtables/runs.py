from common import *
import pickle, re, collections
D = pickle.load(open('dis.pkl','rb'))
RS, RE = 0x36B7C0, 0x3B2354
runs = []
va = RS
while va < RE:
    if is_code_ptr(u32(va)):
        s = va
        while va < RE and is_code_ptr(u32(va)): va += 4
        runs.append((s, (va - s)//4))
    else: va += 4
runs = [r for r in runs if r[1] >= 2]
print('runs', len(runs), 'slots', sum(n for _,n in runs))
# imm refs from code to .rdata
refs = collections.defaultdict(list)  # target -> [(insn addr, mnem, op_str, func)]
hexre = re.compile(r'0x[0-9a-f]+')
for f, ins in D.items():
    for a, sz, m, o in ins:
        for h in hexre.findall(o):
            v = int(h, 16)
            if RS <= v < RE: refs[v].append((a, m, o, f))
pickle.dump((runs, dict(refs)), open('runs.pkl','wb'))
for s,n in []:
    inside = [(hex(t), len(refs[t]), refs[t][0][1]+' '+refs[t][0][2]) for t in range(s, s+4*n, 4) if t in refs]
    print(hex(s), n, region(u32(s)), inside[:6])

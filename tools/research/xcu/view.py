import pickle, sys
from collections import Counter
E = pickle.load(open('build/agent_xcu/entries2.pkl','rb'))
cuts, dcuts = pickle.load(open('build/agent_xcu/seg4.pkl','rb'))
cnt = Counter(e['cid'] for e in E)
a,b=int(sys.argv[1]),int(sys.argv[2])
for e in E[a:b]:
    i=e['i']
    d=','.join('%x'%v for v in e['dests'][:2])
    fp=e['fp']
    if len(fp)==3 and fp[0].startswith('movss xmm0,[') and fp[1]=='movss [D],xmm0': s='K'+fp[0][12:-1]
    else: s=' | '.join(fp[:-1])[:100]
    m=('F' if i in cuts else ' ')+('D' if i in dcuts else ' ')
    print(f"{i:5d} c{e['cid']:<4d} n={cnt[e['cid']]:<4d} {d:16s} {s}")
    if m.strip(): print('      ---- cut', m)

import pickle, sys
from collections import Counter
E = pickle.load(open('build/agent_xcu/entries.pkl','rb'))
c = Counter(e['fp'] for e in E)
def short(e):
    fp = e['fp']
    if len(fp)==3 and fp[0].startswith('movss xmm0,[') and fp[1]=='movss [D],xmm0': return 'K'+fp[0][12:-1]
    return ' | '.join(fp[:-1])[:110]
a, b = int(sys.argv[1]), int(sys.argv[2])
for e in E[a:b]:
    d = ','.join('%x'%v for v in e['dests'][:3])
    print(f"{e['i']:5d} {e['va']:06x} n={c[e['fp']]:4d} D={d:20s} {short(e)}")

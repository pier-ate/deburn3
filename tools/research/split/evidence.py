# Segment evidence per function + monotone DP alignment of functions to XCU segments.
import sys, pickle, bisect
sys.path.insert(0, 'C:/Users/user/Projects/burnout3recomp/build/agent_split')
from common import *
from array import array

FE = pickle.load(open(ROOT + 'build/agent_split/features.pkl', 'rb'))
starts = FE['starts']; N = len(starts)
own = FE['own']; own_lo = [o[0] for o in own]
K = 527  # segment 527 is the null terminator

def owner(a):
    j = bisect.bisect_right(own_lo, a) - 1
    best = None
    # intervals may nest (seg hull vs .data cluster); take the narrowest containing one
    for jj in range(max(0, j - 3), min(len(own), j + 2)):
        lo, hi, k, kind = own[jj]
        if lo <= a < hi:
            if best is None or hi - lo < best[1] - best[0]:
                best = (lo, hi, k, kind)
    return best

# big container objects: only their constructor is evidence (users are global)
CONTAINERS = [(0x4A71A0, 0x4D53C0), (0x54FF30, 0x557590), (0x559390, 0x567100), (0x567170, 0x567B0C),
              (0x572980, 0x5A37B0), (0x60EA00, 0x752D90), (0x40E120, 0x40F270)]

def in_container(a):
    return any(lo <= a < hi for lo, hi in CONTAINERS)

from segown import clusters, dest_class
DC = dest_class()
DCL = {k: clusters([x for x in ds if x >= 0x41A7AC], 0x40) for k, ds in enumerate(FE['seg_dests'])}
def near_dest(a, k):
    return any(lo - 0x40 <= a <= hi + 0x44 for lo, hi in DCL[k])
# per-segment object-interior weight: low when the object's users are spread over the program
OBJW = {}
_ou = collections.defaultdict(set)
for a, U in FE['data_users'].items():
    o = owner(a)
    if o and o[3] == 'bss' and o[2] < K and not near_dest(a, o[2]):
        _ou[o[2]] |= U
for k, U in _ou.items():
    us = sorted(U); span = starts[us[-1]] - starts[us[0]]
    OBJW[k] = 1.0 if span <= 0x8000 else (0.3 if span <= 0x20000 else 0.03)
EV = collections.defaultdict(lambda: collections.defaultdict(float))   # i -> k -> weight
EVADDR = collections.defaultdict(list)
for a, U in FE['data_users'].items():
    o = owner(a)
    if not o or in_container(a):
        continue
    k = o[2]
    if k >= K:
        continue
    us = sorted(U)
    span = starts[us[-1]] - starts[us[0]]
    loc = 1.0 if span <= 0x6000 else (0.3 if span <= 0x20000 else 0.05)
    if o[3] == 'bss' and not near_dest(a, k):
        # interior of a hull, away from the TU's dest clusters: a (usually global) object
        loc *= OBJW.get(k, 0.2)
    base = 4.0 if DC.get(a, (0, None))[1] else 1.0
    w = base * loc / len(us)
    for i in us:
        EV[i][k] += w
        EVADDR[(i, k)].append(a)
for i in list(EV):
    for k in EV[i]:
        EV[i][k] = min(EV[i][k], 3.0)
for k, va in FE['ctor_seg'].items():
    i = starts.index(va)
    EV[i][k] += 3.0
    EVADDR[(i, k)].append('ctor')

def dp():
    score = [0.0] * K
    back = []
    for i in range(N):
        arg = array('i', [0]) * K
        pm = [0.0] * K
        cur = 0
        for k in range(K):
            if score[k] >= score[cur]:
                cur = k
            arg[k] = cur
            pm[k] = score[cur]
        for k, w in EV[i].items():
            pm[k] += w
        score = pm
        back.append(arg)
    lab = [0] * N
    k = max(range(K), key=lambda x: score[x])
    best = score[k]
    for i in range(N - 1, -1, -1):
        lab[i] = k
        k = back[i][k]
    return lab, best

if __name__ == '__main__':
    lab, s = dp()
    tot = sum(sum(v.values()) for v in EV.values())
    print('score', s, 'of total evidence', tot)
    pickle.dump(dict(lab=lab, EV={i: dict(v) for i, v in EV.items()}, EVADDR=dict(EVADDR)),
                open(ROOT + 'build/agent_split/dp.pkl', 'wb'))
    # core ranges
    core = collections.defaultdict(list)
    for i in range(N):
        if EV[i].get(lab[i], 0) > 0:
            core[lab[i]].append(i)
    print('anchored segs', len(core))
    for k in sorted(core)[:400]:
        c = core[k]
        print(k, hex(starts[c[0]]), hex(starts[c[-1]]), len(c), FE['segrows'][k]['header_blocks'])

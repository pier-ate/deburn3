# Derive TU boundaries from DP anchors + affinity cuts. Output: build/agent_split/split.pkl
import sys, pickle, bisect
sys.path.insert(0, 'C:/Users/user/Projects/burnout3recomp/build/agent_split')
from common import *

FE = pickle.load(open(ROOT + 'build/agent_split/features.pkl', 'rb'))
A = pickle.load(open(ROOT + 'build/agent_split/aff.pkl', 'rb'))
D = pickle.load(open(ROOT + 'build/agent_split/dp.pkl', 'rb'))
st = FE['starts']; N = len(st); cross = A['cross']; lab = D['lab']; EV = D['EV']
K = 527
T_STRONG = 0.05   # near-zero affinity: always a boundary
T_CUT = 0.30      # boundary unless evidence says otherwise
T_LOOSE = 3.00    # usable local minimum when segments need room

subs = FE['subs']
sub_start = set()
for lo, hi, name, conf in subs:
    if lo in st:
        sub_start.add(st.index(lo))

core = collections.defaultdict(list)
for i in range(N):
    if EV.get(i, {}).get(lab[i], 0) > 0:
        core[lab[i]].append(i)
anch = sorted(core)

def is_local_min(g):
    return (g <= 1 or cross[g] <= cross[g - 1]) and (g >= N - 1 or cross[g] <= cross[g + 1])

def eff(g):
    # effective cross: subsystem-range starts are weak extra evidence for a boundary
    return cross[g] * (0.6 if g in sub_start else 1.0)

cuts = {}   # gap g (boundary before function g) -> reason
# 1) mandatory cuts between consecutive anchored cores
for a, b in zip(anch, anch[1:]):
    a1 = core[a][-1]; b0 = core[b][0]
    g = min(range(a1 + 1, b0 + 1), key=lambda g: (eff(g), -g))
    cuts[g] = ('anchor', a, b)
# 2) affinity cuts outside cores
incore = set()
for k, c in core.items():
    for g in range(c[0] + 1, c[-1] + 1):
        incore.add(g)
for g in range(1, N):
    if g in incore or g in cuts:
        continue
    if eff(g) <= T_CUT:
        cuts[g] = ('aff',)

def zones():
    """yield (A, B, gaps between A's core end and B's core start)"""
    bounds = [(-1, None, 0)] + [(k, core[k][0], core[k][-1]) for k in anch] + [(K, N, None)]
    out = []
    for (ka, a0, a1), (kb, b0, b1) in zip(bounds, bounds[1:]):
        lo = (a1 + 1) if a1 is not None else 1
        hi = b0 if b0 is not None else N
        out.append((ka, kb, lo, hi))
    return out

report = []
for ka, kb, lo, hi in zones():
    m = kb - ka - 1                      # unanchored segments in this zone
    zc = sorted(g for g in cuts if lo <= g <= hi)
    p = len(zc) - 1 if ka >= 0 and kb < K else len(zc)  # pieces strictly between the anchored pieces
    if ka < 0:
        p = len(zc)  # pieces before the first anchor (excluding the anchored one)
    if kb >= K:
        p = len(zc)
    report.append((ka, kb, m, p, lo, hi))


# ---- reconcile pieces with the number of segments per zone ----
final_cuts = {}
for g, r in cuts.items():
    if r[0] == 'anchor':
        final_cuts[g] = r
zone_info = []
seg_piece = {}   # seg -> list of (lo_gap, hi_gap) assigned piece(s)
for ka, kb, lo, hi in zones():
    m = kb - ka - 1
    if ka < 0: m = 0            # nothing precedes seg 0 in link order
    if kb >= K: m = K - 1 - ka  # tail segments after the last anchor
    anchor_gaps = [g for g in final_cuts if lo <= g <= hi]
    cand = sorted(g for g, r in cuts.items() if r[0] == 'aff' and lo <= g <= hi)
    # p = number of unanchored pieces between the two anchored pieces given a cut set
    def npieces(cs):
        return len(cs) + len(anchor_gaps) - (1 if (ka >= 0 and kb < K) else 0)
    chosen = list(cand)
    if npieces(chosen) < m:
        extra = [g for g in range(lo, hi + 1) if g not in chosen and g not in anchor_gaps and g not in incore
                 and 0 < g < N and is_local_min(g) and eff(g) <= T_LOOSE]
        extra.sort(key=eff)
        while npieces(chosen) < m and extra:
            chosen.append(extra.pop(0))
    # surplus pieces are kept: they become TUs without an XCU segment (no merging by count)
    for g in chosen:
        final_cuts[g] = ('aff-loose' if g not in cuts else 'aff', round(eff(g), 3))
    zone_info.append((ka, kb, m, npieces(chosen), lo, hi))

# ---- build pieces; merge small surplus pieces (parsimony) ----
ce = FE['code_end']
SMALL = 0x200
def build_pieces():
    gaps = sorted(set(final_cuts) | {0, N})
    return [(a, b) for a, b in zip(gaps, gaps[1:]) if b > a]
def pbytes(p): return sum(ce[i] - st[i] for i in range(p[0], p[1]))
coreidx = {}
for k, c in core.items():
    for i in c: coreidx[i] = k
merged = 0
for ka, kb, m, p, lo, hi in zone_info:
    while True:
        pcs = build_pieces()
        plo = [pc[0] for pc in pcs]
        pa = bisect.bisect_right(plo, core[ka][-1]) - 1 if ka >= 0 else -1
        pb = bisect.bisect_right(plo, core[kb][0]) - 1 if kb < K else len(pcs)
        free = list(range(pa + 1, pb))
        if len(free) <= m:
            break
        small = [x for x in free if pbytes(pcs[x]) < SMALL]
        if not small:
            break
        x = min(small, key=lambda x: pbytes(pcs[x]))
        a, b = pcs[x]
        # merge across the boundary with more affinity (higher cross); never remove an anchor cut
        opts = []
        if a > 0 and final_cuts.get(a, ('',))[0] != 'anchor': opts.append((cross[a], a))
        if b < N and final_cuts.get(b, ('',))[0] != 'anchor': opts.append((cross[b], b))
        if not opts:
            break
        g = max(opts)[1]
        del final_cuts[g]
        merged += 1
print('merged small pieces', merged)
pieces = build_pieces()
def piece_of(i):
    import bisect
    return bisect.bisect_right([p[0] for p in pieces], i) - 1
plab = [None] * len(pieces)
for k, c in core.items():
    plab[piece_of(c[0])] = k
TU = []
for ka, kb, m, p, lo, hi in zone_info:
    # unanchored pieces strictly between anchored pieces of ka and kb
    pa = piece_of(core[ka][-1]) if ka >= 0 else -1
    pb = piece_of(core[kb][0]) if kb < K else len(pieces)
    free = list(range(pa + 1, pb))
    segs = list(range(ka + 1, kb)) if ka >= 0 else []
    if kb >= K: segs = list(range(ka + 1, K))
    if not free:
        for k in segs:
            TU.append(dict(seg=k, piece=None, after=pa, zone=(ka, kb), how='codeless'))
        continue
    if len(segs) >= len(free):
        # one-to-one in order; leftover segments have no code of their own
        for r, pi in enumerate(free):
            plab[pi] = ('interp', segs[r], (ka, kb))
        for k in segs[len(free):]:
            TU.append(dict(seg=k, piece=None, after=free[-1], zone=(ka, kb), how='codeless'))
    else:
        # more pieces than segments: spread segments proportionally; the rest are non-XCU TUs
        n = len(free); mm = len(segs)
        idx = [round((r + 0.5) * n / mm - 0.5) for r in range(mm)] if mm else []
        for r, pi in enumerate(free):
            plab[pi] = ('nonxcu', None, (ka, kb))
        for r, x in enumerate(idx):
            plab[free[x]] = ('interp', segs[r], (ka, kb))
pickle.dump(dict(cuts=final_cuts, allcuts=cuts, core=dict(core), anch=anch, zone_info=zone_info, pieces=pieces,
                 plab=plab, codeless=TU), open(ROOT + 'build/agent_split/split.pkl', 'wb'))
if __name__ == '__main__':
    import collections as C
    print('pieces', len(pieces), 'codeless segs', len(TU))
    c = C.Counter((x[0] if isinstance(x, tuple) else 'anchored') for x in plab)
    print(c)
    for z in zone_info:
        if abs(z[2] - z[3]) >= 3: print('zone', z[0], z[1], 'm', z[2], 'p', z[3], hex(st[z[4]-1]) if z[4] else '', hex(st[z[5]]) if z[5] < N else 'end')

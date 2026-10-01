# Pairwise affinity between nearby functions and the boundary "cross" score.
import sys, pickle, bisect
sys.path.insert(0, 'C:/Users/user/Projects/burnout3recomp/build/agent_split')
from common import *

FE = pickle.load(open(ROOT + 'build/agent_split/features.pkl', 'rb'))
starts = FE['starts']; N = len(starts); code_end = FE['code_end']
DECAY = 0.93
W = 80  # max index distance for an affinity pair
CONTAINERS = [(0x4A71A0, 0x4D53C0), (0x54FF30, 0x557590), (0x559390, 0x567100), (0x567170, 0x567B0C),
              (0x572980, 0x5A37B0), (0x60EA00, 0x752D90), (0x40E120, 0x40F270)]
def in_container(a):
    return any(lo <= a < hi for lo, hi in CONTAINERS)

def build():
    aff = collections.defaultdict(float)   # (i,j) i<j -> weight
    kinds = collections.defaultdict(collections.Counter)
    def add(i, j, w, kind):
        if i == j or abs(i - j) > W:
            return
        if i > j:
            i, j = j, i
        w *= DECAY ** (j - i - 1)
        aff[(i, j)] += w
        kinds[(i, j)][kind] += w
    callers = FE['callers']
    for i, cs in FE['calls'].items():
        for j in cs:
            n = len(callers.get(j, ()))
            w = 1.5 if n <= 2 else (1.0 if n <= 4 else 3.0 / n)
            add(i, j, w, 'call')
    for i, ps in FE['fptr'].items():
        for j in ps:
            add(i, j, 1.0, 'fptr')
    # global objects: LTCG turns g_obj.field into an absolute address, so members of one global look like
    # separate statics. Group referenced .data/.bss addresses into runs; wide runs = objects (weak evidence).
    addrs = sorted(a for a in FE['data_users'] if a >= 0x3B2360)
    objmember = set()
    run = [addrs[0]]
    def flush(run):
        if run[-1] - run[0] >= 0x80 and len(run) >= 4:
            users = set()
            for a in run: users |= FE['data_users'][a]
            us = sorted(users)
            if starts[us[-1]] - starts[us[0]] > 0x3000:
                objmember.update(run)
    for a in addrs[1:]:
        if a - run[-1] <= 0x20: run.append(a)
        else: flush(run); run = [a]
    flush(run)
    print('object-member addresses', len(objmember))
    for a, U in FE['data_users'].items():
        if in_container(a) or len(U) < 2 or len(U) > 8:
            continue
        us = sorted(U)
        # .rdata floats are pooled program-wide: weaker
        base = 0.5 if 0x36B7C0 <= a < 0x3B2360 and a not in FE['strings'] else 1.0
        if a in objmember: base = 0.2
        w = base / (len(us) - 1)
        for x in range(len(us)):
            for y in range(x + 1, len(us)):
                add(us[x], us[y], w, 'data')
    # vtables: non-trivial slot functions of one class; installer <-> trivial/inline virtuals
    slot_owners = collections.Counter()
    for v, info in FE['vt_info'].items():
        for j in set(info['slots']): slot_owners[j] += 1
    for v, info in FE['vt_info'].items():
        # only the class's own overrides (slot functions used by this vtable alone) live in its file
        nt = sorted(j for j in set(info['nontriv']) if slot_owners[j] == 1)
        for x in range(len(nt)):
            for y in range(x + 1, len(nt)):
                add(nt[x], nt[y], 1.0, 'vtable')
    # installer (constructor) <-> slot functions of the vtables it installs, when nearby
    # (inline virtuals are emitted next to the inlined constructor)
    seen = set()
    for v, users in FE['vt_install'].items():
        for i in users:
            for j in set(FE['vt_info'][v]['slots']):
                if abs(i - j) <= 30 and code_end[j] - starts[j] <= 0x20 and (i, j) not in seen:
                    seen.add((i, j))
                    add(i, j, 2.0, 'inline-virtual')
    return aff, kinds

def cross_scores(aff):
    # cross[g] = sum of affinity over pairs (i < g <= j)
    diff = [0.0] * (N + 2)
    for (i, j), w in aff.items():
        diff[i + 1] += w
        diff[j + 1] -= w
    cross = [0.0] * (N + 1)
    acc = 0.0
    for g in range(N + 1):
        acc += diff[g]
        cross[g] = acc
    return cross

if __name__ == '__main__':
    aff, kinds = build()
    cross = cross_scores(aff)
    pickle.dump(dict(aff=dict(aff), kinds={k: dict(v) for k, v in kinds.items()}, cross=cross),
                open(ROOT + 'build/agent_split/aff.pkl', 'wb'))
    z = sum(1 for g in range(1, N) if cross[g] == 0)
    print('pairs', len(aff), 'zero-cross gaps', z, 'of', N - 1)
    for t in (0.25, 0.5, 1.0):
        print(t, sum(1 for g in range(1, N) if cross[g] <= t))

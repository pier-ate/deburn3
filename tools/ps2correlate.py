"""Correlate a named build of the same game (PS2 CodeWarrior map, parsed by tools/ps2map.py) with the
unnamed Xbox functions, and propose names.  Mechanical evidence only; precision over recall.

  python tools/ps2correlate.py                 # reads build/ps2/*.csv + Xbox tables, writes build/ps2/
  python tools/ps2correlate.py --report        # also print the summary and a spot-check table

Inputs (Xbox side; any target with the same tables works):
  build/map/functions.csv   va,size            build/map/calls.csv  caller_va,callee_va,site_va
  config/tu_split.csv       provisional TUs    config/vtables.csv + config/vtable_slots.csv
  config/symbols.csv        existing names (only used for the spot-check, never as evidence)
Inputs (named side): build/ps2/symbols.csv, calltree.csv, vtables.csv (from ps2map.py)

Method (docs/research/ps2-map.md, section 3):
  1. Chains: Smith-Waterman alignment of the whole named function sequence (files in link order,
     then alphabetical; functions in source order = reverse of CodeWarrior's emission order) against
     the Xbox sequence, scored by the log-likelihood ratio of the two sizes.  A chain is accepted when
     the call-tree edges between its aligned functions are confirmed by Xbox calls far above a
     Poisson null with the local call density as mean.
  2. Vtable seeds (slot counts + methods on the vtable's own slots) and per-file seeds (size-fit
     placements, or placements forced through a call-tree neighbour of a matched function).
  3. Propagation along call-tree children/parents, file-order gaps and call-site order.
  4. Grading, recomputed until stable: high = >= 2 call confirmations, or 1 + order support;
     medium = 1 call + order/placement support, or a tight order sandwich; low = a hint.
  5. TUs: every named file with real support inside a provisional Xbox TU, with its address span.
  --decoy keeps files in emission order (destroying true order-preserving placements) to measure
  false positives.  Outputs: build/ps2/func_names.csv, tu_names.csv, vtable_names.csv, correlate.log.
"""
import argparse
import bisect
import collections
import csv
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ps2map  # noqa: E402

GAME_LO, GAME_HI = 0x11000, 0x1CF05E
SIG_TRUE, SIG_RAND = 0.30, 1.30
BOOT_P = 1e-3   # bootstrap round: intra-file edges only (conservative local-density null)
NULL_SHUFFLES = 5
CHAIN_P = 1e-6
CHAIN_P_WEAK = 2e-3   # weaker chains: their pairs still need per-pair call evidence to rise above low
SEED_P = 1e-5   # ~600 files x 6 placements: family-wise false-seed rate ~ 4%


def _llr(d):
    t = -0.5 * (d / SIG_TRUE) ** 2 - math.log(SIG_TRUE * 2.5066)
    r = -0.5 * (d / SIG_RAND) ** 2 - math.log(SIG_RAND * 2.5066)
    return max(-4.0, t - r)


LLR = [_llr(k / 100.0) for k in range(600)]


def size_llr(a, b):
    d = int(abs(math.log(max(a, 1)) - math.log(max(b, 1))) * 100)
    return LLR[d] if d < 600 else -4.0


def weight(s):
    """How informative a size is: 8-byte stubs say nothing, >1 KB functions a lot."""
    return max(0.0, min(1.0, (math.log(max(s, 1)) - math.log(24)) / math.log(40)))


# ----------------------------------------------------------------------------------------------
# Loading
# ----------------------------------------------------------------------------------------------

class Xbox:
    def __init__(self, root):
        self.va, self.size = [], []
        for r in csv.DictReader(open(os.path.join(root, 'build/map/functions.csv'))):
            v = int(r['va'], 16)
            if GAME_LO <= v < GAME_HI:
                self.va.append(v); self.size.append(max(1, int(r['size'])))
        order = sorted(range(len(self.va)), key=lambda i: self.va[i])
        self.va = [self.va[i] for i in order]; self.size = [self.size[i] for i in order]
        self.idx = {v: i for i, v in enumerate(self.va)}
        self.tus = list(csv.DictReader(open(os.path.join(root, 'config/tu_split.csv'))))
        starts = [int(t['start_va'], 16) for t in self.tus]
        self.tu = []
        for v in self.va:
            k = bisect.bisect_right(starts, v) - 1
            self.tu.append(k if k >= 0 and v < int(self.tus[k]['end_va'], 16) else -1)
        calls = collections.defaultdict(list)
        self.callers = collections.defaultdict(set)
        for r in csv.DictReader(open(os.path.join(root, 'build/map/calls.csv'))):
            a, b, s = int(r['caller_va'], 16), int(r['callee_va'], 16), int(r['site_va'], 16)
            if a in self.idx and b in self.idx:
                calls[self.idx[a]].append((s, self.idx[b]))
                self.callers[self.idx[b]].add(self.idx[a])
        # address references to functions (callbacks, function-pointer tables built in code) are
        # call-tree edges on the PS2 side too, so count them like calls
        rp = os.path.join(root, 'build/map/relocs.csv')
        if os.path.exists(rp):
            for r in csv.DictReader(open(rp)):
                if r['type'] != 'DIR32':
                    continue
                t = int(r['target_va'], 16)
                if t not in self.idx:
                    continue
                site = int(r['site_va'], 16)
                k = bisect.bisect_right(self.va, site) - 1
                if k >= 0 and site < self.va[k] + self.size[k] and k != self.idx[t]:
                    calls[k].append((site, self.idx[t]))
                    self.callers[self.idx[t]].add(k)
        self.callees = {}
        for a, l in calls.items():
            seen, out = set(), []
            for s, b in sorted(l):
                if b not in seen:
                    seen.add(b); out.append(b)
            self.callees[a] = out
        self.calleeset = {a: set(l) for a, l in self.callees.items()}
        self.vt = collections.OrderedDict()
        for r in csv.DictReader(open(os.path.join(root, 'config/vtables.csv'))):
            self.vt[int(r['vtable_va'], 16)] = dict(n=int(r['n_slots']), name=r['placeholder_name'], slots=[])
        for r in csv.DictReader(open(os.path.join(root, 'config/vtable_slots.csv'))):
            v = int(r['vtable_va'], 16)
            if v in self.vt:
                self.vt[v]['slots'].append(int(r['func_va'], 16))
        self.slot_of = collections.defaultdict(list)
        for v, d in self.vt.items():
            for k, f in enumerate(d['slots']):
                if f in self.idx:
                    self.slot_of[self.idx[f]].append((v, k))
        self.names = {}
        p = os.path.join(root, 'config/symbols.csv')
        if os.path.exists(p):
            for r in csv.DictReader(open(p, encoding='utf-8')):
                try:
                    self.names[int(r['address'], 16)] = (r['name'], r['confidence'])
                except ValueError:
                    pass

    def calls(self, a, b):
        return b in self.calleeset.get(a, ())


class Named:
    """The named build: functions of game source files in source order, plus the call tree."""

    def __init__(self, d, kinds=('game', 'ps2-game'), decoy=False):
        rows = list(csv.DictReader(open(os.path.join(d, 'symbols.csv'), encoding='utf-8')))
        byfile = collections.OrderedDict()
        seen = set()
        for r in rows:
            if r['section'] != '.text' or r['file_kind'] not in kinds or int(r['size']) <= 0:
                continue
            if r['name'] in ('.text',) or r['address'] in seen:
                continue
            seen.add(r['address'])
            byfile.setdefault(r['file'], []).append(r)
        self.f = []          # function records
        self.files = []      # (file, kind, [ids in source order])
        for fname, l in byfile.items():
            ids = []
            src = l if decoy else list(reversed(l))
            for r in src:  # CodeWarrior (optimised) emits a file's functions in reverse order
                i = len(self.f)
                self.f.append(dict(id=i, file=fname, kind=r['file_kind'], name=r['name'], cls=r['class'],
                                   meth=r['method'], size=int(r['size']), addr=r['address'],
                                   fpos=len(ids), fidx=len(self.files)))
                ids.append(i)
            self.files.append((fname, l[0]['file_kind'], ids))
        key = {}
        bymeth = collections.defaultdict(list)
        for x in self.f:
            key[(x['file'], x['name'].replace(' ', ''))] = x['id']
            bymeth[(x['file'], x['cls'], x['meth'])].append(x['id'])
        # call tree -> parent / ordered children (functions only); vtable members
        self.parent, self.children = {}, collections.defaultdict(list)
        self.vt_members = collections.defaultdict(list)   # class -> [func ids referenced first by its vtable]
        self.vt_of = {}
        nodes = {}
        for r in csv.DictReader(open(os.path.join(d, 'calltree.csv'), encoding='utf-8')):
            nid = self._resolve(r['child'], r['child_file'], key, bymeth)
            if nid is not None:
                nodes[(r['child'], r['child_file'])] = nid
            pnode = (r['parent'], r['parent_file'])
            if nid is None:
                continue
            if r['parent'].startswith('__vt__'):
                dm = ps2map.demangle(r['parent'])
                cls = dm[1] if dm else r['parent']
                self.vt_members[cls].append(nid); self.vt_of[nid] = cls
                continue
            pid = nodes.get(pnode)
            if pid is not None and pid != nid:
                self.parent[nid] = pid
                self.children[pid].append(nid)
        self.vtables = {r['class']: dict(file=r['file'], slots=int(r['slots']))
                        for r in csv.DictReader(open(os.path.join(d, 'vtables.csv'), encoding='utf-8'))}

    @staticmethod
    def _resolve(mangled, f, key, bymeth):
        dm = ps2map.demangle(mangled)
        if not dm:
            return None
        k = key.get((f, dm[0].replace(' ', '')))
        if k is not None:
            return k
        l = bymeth.get((f, dm[1], dm[2]))
        if l and len(l) == 1:
            return l[0]
        return None


# ----------------------------------------------------------------------------------------------
# Stage 1: seeds
# ----------------------------------------------------------------------------------------------

def fit_endpoints(X, sizes, k=6, gp=0.6, gx=0.6):
    """Fitting alignment of one file (all of it) into the Xbox sequence; returns top-k end indices."""
    lx = X._lx; wx = X._wx; n = len(lx)
    lp = [math.log(max(1, s)) for s in sizes]; wp = [weight(s) for s in sizes]
    prev = [0.0] * (n + 1)
    for j in range(len(sizes)):
        cur = [0.0] * (n + 1)
        cur[0] = prev[0] - gp * wp[j]
        lpj, wpj, gpj = lp[j], wp[j], gp * wp[j]
        for i in range(1, n + 1):
            d = int(abs(lx[i - 1] - lpj) * 100)
            ww = wx[i - 1] if wx[i - 1] < wpj else wpj
            m = prev[i - 1] + ww * (LLR[d] if d < 600 else -4.0)
            a = prev[i] - gpj
            b = cur[i - 1] - gx * wx[i - 1]
            cur[i] = m if (m >= a and m >= b) else (a if a >= b else b)
        prev = cur
    L = max(3, len(sizes))
    order = sorted(range(1, n + 1), key=lambda i: -prev[i])
    out = []
    for i in order:
        if all(abs(i - q) > L for q, _ in out):
            out.append((i, prev[i]))
        if len(out) >= k:
            break
    return out


def align_window(X, sizes, lo, hi, gp=0.6, gx=0.6, end_free=True):
    """Align all of `sizes` to X[lo:hi]; returns (score, [(j, xi or None)])."""
    lx, wx = X._lx, X._wx
    n, m = hi - lo, len(sizes)
    lp = [math.log(max(1, s)) for s in sizes]; wp = [weight(s) for s in sizes]
    H = [[0.0] * (n + 1) for _ in range(m + 1)]
    P = [bytearray(n + 1) for _ in range(m + 1)]
    for j in range(1, m + 1):
        H[j][0] = H[j - 1][0] - gp * wp[j - 1]; P[j][0] = 1
        for i in range(1, n + 1):
            xi = lo + i - 1
            d = int(abs(lx[xi] - lp[j - 1]) * 100)
            ww = min(wx[xi], wp[j - 1])
            mm = H[j - 1][i - 1] + ww * (LLR[d] if d < 600 else -4.0)
            a = H[j - 1][i] - gp * wp[j - 1]
            b = H[j][i - 1] - gx * wx[xi]
            if mm >= a and mm >= b:
                H[j][i] = mm; P[j][i] = 0
            elif a >= b:
                H[j][i] = a; P[j][i] = 1
            else:
                H[j][i] = b; P[j][i] = 2
    i = max(range(n + 1), key=lambda q: H[m][q]) if end_free else n
    score = H[m][i]
    j, out = m, []
    while j > 0:
        p = P[j][i]
        if p == 0 and i > 0:
            out.append((j - 1, lo + i - 1)); i -= 1; j -= 1
        elif p == 1 or i == 0:
            out.append((j - 1, None)); j -= 1
        else:
            i -= 1
    return score, out[::-1]


def verify(X, N, pairs, S=None):
    """Count call-tree edges that the Xbox call graph confirms for one candidate placement.

    Intra edges join two functions of the placement; cross edges join a placement function to a
    function already matched elsewhere (S).  Returns (confirmed, tested, expected, pvalue):
    `expected` is the chance count (intra: the caller's partner is a random member of the placement,
    i.e. local call density; cross: a random Xbox function, i.e. degree / N), pvalue the Poisson tail.
    Neighbouring Xbox functions call each other often, so raw counts mislead without the null."""
    m = {p: x for p, x in pairs if x is not None}
    xs = set(m.values())
    n_all = len(X.va)
    conf, test, exp = 0, 0, 0.0
    for p, x in m.items():
        q = N.parent.get(p)
        if q in m:
            test += 1
            if X.calls(m[q], x):
                conf += 1
            k = len(X.calleeset.get(m[q], set()) & xs)
            exp += k / max(1, len(xs) - 1)
        elif S is not None and q in S.p2x:
            test += 1
            if X.calls(S.p2x[q], x):
                conf += 1
            exp += len(X.calleeset.get(S.p2x[q], ())) / n_all
        if S is not None:
            for c in N.children.get(p, ()):
                if c in S.p2x and c not in m:
                    test += 1
                    if X.calls(x, S.p2x[c]):
                        conf += 1
                    exp += len(X.callers.get(S.p2x[c], ())) / n_all
    return conf, test, exp, poisson_tail(conf, exp)


def poisson_tail(k, lam):
    if k <= 0:
        return 1.0
    lam = max(lam, 1e-3)
    term = math.exp(-lam); s = term
    for i in range(1, k):
        term *= lam / i; s += term
    return max(0.0, 1.0 - s)


# ----------------------------------------------------------------------------------------------
# Matching state
# ----------------------------------------------------------------------------------------------

class State:
    """Current matching.  level: 3 = call-confirmed (>= 2 call edges, or 1 + an order sandwich),
    2 = one call edge + order, or an order sandwich between level-3 pairs; 1 = tentative.
    Only level >= 2 pairs count as call partners and only level-3 pairs as order anchors, so a run of
    wrong pairs cannot vouch for itself through file order alone."""

    def __init__(self, X, N):
        self.X, self.N = X, N
        self.p2x, self.x2p = {}, {}
        self.level, self.why, self.stage = {}, {}, {}
        self.vtmap = {}   # Xbox vtable va -> PS2 class

    def add(self, p, x, level, why, stage):
        if p in self.p2x or x in self.x2p:
            return False
        self.p2x[p] = x; self.x2p[x] = p
        self.level[p] = level; self.why[p] = why; self.stage[p] = stage
        return True

    def drop(self, p):
        x = self.p2x.pop(p); del self.x2p[x]
        self.level.pop(p, None); self.why.pop(p, None); self.stage.pop(p, None)


def placements(X, N, k=8):
    """Candidate placements of every source file: top-k fitting-alignment windows."""
    out = {}
    for fi, (fn, kind, ids) in enumerate(N.files):
        sizes = [N.f[i]['size'] for i in ids]
        if sum(weight(s) for s in sizes) < 0.5:
            continue
        lst = []
        # null: best fitting score of the same sizes in shuffled order (order is what a true
        # placement shares with its counterpart; sizes alone fit anywhere)
        rng = random.Random(fi)
        null = []
        for _ in range(NULL_SHUFFLES):
            q = sizes[:]; rng.shuffle(q)
            null.append(fit_endpoints(X, q, k=1)[0][1])
        mu = sum(null) / len(null)
        sd = max(0.5, (sum((v - mu) ** 2 for v in null) / len(null)) ** 0.5)
        for end, sc in fit_endpoints(X, sizes, k=k):
            lo = max(0, end - 3 * len(sizes) - 8)
            score, pairs = align_window(X, sizes, lo, end)
            lst.append(((sc - mu) / sd, [(ids[j], x) for j, x in pairs]))
        out[fi] = lst
    return out


def anchored_placements(X, N, S, fi, maxanch=12):
    """Placements of file fi forced through an Xbox function that a matched call-tree neighbour
    points at (parent matched -> its callees; child matched -> its callers)."""
    fn, kind, ids = N.files[fi]
    anchors = []
    for k, p in enumerate(ids):
        if p in S.p2x:
            continue
        cand = set()
        q = N.parent.get(p)
        if q in S.p2x:
            cand |= set(X.callees.get(S.p2x[q], ()))
        for c in N.children.get(p, ()):
            if c in S.p2x:
                cand |= X.callers.get(S.p2x[c], set())
        for x in cand:
            if x in S.x2p:
                continue
            sl = size_llr(N.f[p]['size'], X.size[x])
            if sl > 0:
                anchors.append((sl, k, x))
    anchors.sort(reverse=True)
    out = []
    for sl, k, x in anchors[:maxanch]:
        pre, post = ids[:k], ids[k + 1:]
        pairs = []
        if pre:
            lo = max(0, x - 3 * len(pre) - 8)
            _, pp = align_window(X, [N.f[i]['size'] for i in pre], lo, x)
            pairs += [(pre[j], xi) for j, xi in pp]
        pairs.append((ids[k], x))
        if post:
            hi = min(len(X.va), x + 1 + 3 * len(post) + 8)
            _, pp = align_window_start(X, [N.f[i]['size'] for i in post], x + 1, hi)
            pairs += [(post[j], xi) for j, xi in pp]
        out.append((-1.0, pairs))   # score -1 marks an anchored placement (one edge chosen, not found)
    return out


def align_window_start(X, sizes, lo, hi):
    """Like align_window but anchored at lo (reverse both sequences and reuse it)."""
    # reverse trick: align reversed sizes to the reversed window, end-free = start-free here
    rev = _RevX(X, lo, hi)
    score, pairs = align_window(rev, list(reversed(sizes)), 0, hi - lo)
    m = len(sizes)
    return score, [(m - 1 - j, None if xi is None else hi - 1 - xi) for j, xi in reversed(pairs)]


class _RevX:
    def __init__(self, X, lo, hi):
        self._lx = list(reversed(X._lx[lo:hi])); self._wx = list(reversed(X._wx[lo:hi]))


def vt_seed(X, N, S, log):
    """Pair PS2 classes with Xbox vtables: slot counts must agree, and the class's source file,
    aligned into the address window of the vtable's own (unshared) slot functions, must put methods
    of that class on slots of that vtable.  Mutual best pairs with >= 3 such slot hits seed the
    matching (their pairs enter at level 2 and are re-graded like any other)."""
    shared = collections.Counter()
    for v, d in X.vt.items():
        for f in set(d['slots']):
            shared[f] += 1
    own = {}
    for v, d in X.vt.items():
        o = sorted({X.idx[f] for f in d['slots'] if f in X.idx and shared[f] == 1})
        if o:
            own[v] = o
    fileidx = {fn: fi for fi, (fn, kind, ids) in enumerate(N.files)}
    res = []
    for cls, info in N.vtables.items():
        sc = info['slots']
        fi = fileidx.get(info['file'])
        if fi is None or sc < 3:
            continue
        ids = N.files[fi][2]
        for v, o in own.items():
            n = X.vt[v]['n']
            if not (-2 <= n - sc <= (10 if sc >= 40 else 2)):
                continue
            span = o[-1] - o[0]
            if span > 3 * len(ids) + 40:
                continue
            lo = max(0, o[0] - len(ids) - 4); hi = min(len(X.va), o[-1] + len(ids) + 5)
            score, pairs = align_window(X, [N.f[i]['size'] for i in ids], lo, hi)
            pairs = [(ids[j], x) for j, x in pairs if x is not None]
            slots = set(o)
            hits = sum(1 for p, x in pairs if x in slots and (N.f[p]['cls'] == cls or N.vt_of.get(p) == cls))
            conf, test, exp, pv = verify(X, N, pairs)
            res.append((hits + conf, hits, conf, score, cls, v, pairs))
    best_c = {}; best_v = {}
    for r in sorted(res, key=lambda r: (-r[0], -r[3])):
        best_c.setdefault(r[4], r); best_v.setdefault(r[5], r)
    acc = 0
    for cls, r in best_c.items():
        tot, hits, conf, score, _, v, pairs = r
        if best_v.get(v) is not r or hits < 3:
            continue
        # margin: the runner-up for this class / this vtable must be clearly worse
        alt = [q for q in res if (q[4] == cls) != (q[5] == v) and (q[4] == cls or q[5] == v)]
        if alt and max(q[0] for q in alt) >= tot - 1:
            log.append('vt-ambiguous %s ~ %s (%d hits, %d calls)' % (cls, X.vt[v]['name'], hits, conf))
            continue
        S.vtmap[v] = cls
        n_add = 0
        for p, x in pairs:
            if size_llr(N.f[p]['size'], X.size[x]) >= -0.5 and S.add(p, x, 3, 'vtable placement', 'vtseed'):
                n_add += 1
        acc += 1
        log.append('VTSEED %s (%d slots) ~ %s (%d slots): %d slot hits, %d calls, +%d'
                   % (cls, N.vtables[cls]['slots'], X.vt[v]['name'], X.vt[v]['n'], hits, conf, n_add))
    relax(X, N, S)
    return acc


def file_orders(N):
    """Orderings of the named source files to try against the Xbox link order.  The Xbox project
    links some folders in the same order as the PS2 link map and others alphabetically (see
    docs/research/ps2-map.md), so both are tried; within a file, source order is kept."""
    link = list(range(len(N.files)))
    alpha = sorted(link, key=lambda i: (N.files[i][0].lower(), i))
    return {'link': link, 'alpha': alpha}


def smith_waterman(X, N, S, order, gap, min_score=8.0):
    """Local alignments of the named function sequence (files in `order`) against the Xbox sequence,
    skipping functions already matched.  Returns [(score, [(p, x), ...])] (non-overlapping)."""
    P = [p for fi in order for p in N.files[fi][2] if p not in S.p2x]
    xs = [i for i in range(len(X.va)) if i not in S.x2p]
    lx = [X._lx[i] for i in xs]; wx = [X._wx[i] for i in xs]
    n = len(xs)
    prev = [0.0] * (n + 1)
    ptr, best = [], []
    for j, p in enumerate(P):
        cur = [0.0] * (n + 1); pr = bytearray(n + 1)
        lpj = math.log(N.f[p]['size']); wpj = weight(N.f[p]['size']); gpj = gap * wpj + 0.05
        for i in range(1, n + 1):
            d = int(abs(lx[i - 1] - lpj) * 100)
            ww = wx[i - 1] if wx[i - 1] < wpj else wpj
            a = prev[i - 1] + ww * (LLR[d] if d < 600 else -4.0)
            b = prev[i] - gpj
            c = cur[i - 1] - gap * wx[i - 1] - 0.05
            if a >= b and a >= c and a > 0:
                cur[i] = a; pr[i] = 1
            elif b >= c and b > 0:
                cur[i] = b; pr[i] = 2
            elif c > 0:
                cur[i] = c; pr[i] = 3
        ptr.append(pr); prev = cur
        mi = max(range(n + 1), key=cur.__getitem__)
        best.append((cur[mi], j, mi))
    usedj, usedi, out = set(), set(), []
    for sc, j, i in sorted(best, reverse=True):
        if sc < min_score:
            break
        if j in usedj or i in usedi:
            continue
        pairs, jj, ii = [], j, i
        while jj >= 0 and ii > 0:
            t = ptr[jj][ii]
            if t == 0 or jj in usedj or ii in usedi:
                break
            if t == 1:
                pairs.append((jj, ii - 1)); jj -= 1; ii -= 1
            elif t == 2:
                jj -= 1
            else:
                ii -= 1
        if len(pairs) < 4:
            continue
        for a, b in pairs:
            usedj.add(a); usedi.add(b)
        out.append((sc, [(P[a], xs[b]) for a, b in reversed(pairs)]))
    return out


_SEEN_CHAINS = set()


def chain_seed(X, N, S, log, gaps=(3.0, 2.0), rounds=4):
    """Seeds from long order-preserving chains across files (both file orderings).  A chain is
    accepted when its call-tree edges are confirmed far above chance (p < CHAIN_P, >= 5 edges)."""
    acc = 0
    for rnd in range(rounds):
        got = 0
        for name, order in file_orders(N).items():
            for gap in gaps:
                for sc, pairs in smith_waterman(X, N, S, order, gap):
                    pr = [(p, x) for p, x in pairs if p not in S.p2x and x not in S.x2p]
                    conf, test, exp, pv = verify(X, N, pr, S)
                    if conf >= 2 and pv < 1e-2:
                        log.append('chain-cand r%d %s gap %.0f score %.1f n %d conf %d/%d exp %.2f p %.1e %06X-%06X %s'
                                   % (rnd, name, gap, sc, len(pr), conf, test, exp, pv, X.va[pr[0][1]], X.va[pr[-1][1]],
                                      ' '.join(f for f, _ in collections.Counter(N.f[p]['file'] for p, _ in pr).most_common(4))))
                    sig = (pr[0][1], pr[-1][1]) if pr else None
                    if sig in _SEEN_CHAINS:
                        continue
                    if (conf >= 5 and pv < CHAIN_P) or (conf >= 3 and pv < CHAIN_P_WEAK):
                        _SEEN_CHAINS.add(sig)
                        files = collections.Counter(N.f[p]['file'] for p, _ in pr)
                        n_add = sum(1 for p, x in pr if size_llr(N.f[p]['size'], X.size[x]) >= -0.5
                                    and S.add(p, x, 3, 'chain placement', 'chain-%s-%s'
                                              % (name, 'strong' if conf >= 5 and pv < CHAIN_P else 'weak')))
                        got += 1
                        log.append('CHAIN %s gap %.0f score %.1f: %d pairs, conf %d/%d exp %.2f p %.1e, %06X-%06X, '
                                   '%d files (%s)' % (name, gap, sc, n_add, conf, test, exp, pv, X.va[pr[0][1]],
                                                      X.va[pr[-1][1]], len(files),
                                                      ' '.join(f for f, _ in files.most_common(6))))
                relax(X, N, S)
        print('chain round %d: +%d chains, %d pairs' % (rnd, got, len(S.p2x)))
        acc += got
        if not got:
            break
    return acc


def seed(X, N, S, log, cands, pthr=SEED_P, rounds=12):
    """Grow the matching one source file at a time: accept the placement with the strongest call-edge
    evidence (intra-file + edges to already matched functions), propagate, re-score, repeat."""
    placed = set()
    total = 0
    for rnd in range(rounds):
        scored = []
        for fi in range(len(N.files)):
            if fi in placed:
                continue
            lst = list(cands.get(fi, []))
            if rnd > 0:
                lst += anchored_placements(X, N, S, fi)
            res = []
            for score, pairs in lst:
                pr = [(p, x) for p, x in pairs if x is not None and p not in S.p2x and x not in S.x2p]
                if not pr:
                    continue
                conf, test, exp, pv = verify(X, N, pr, S)
                if score == -1.0:   # the anchor edge was selected, so it is expected, not evidence
                    exp += 1.0; pv = poisson_tail(conf, exp)
                res.append((pv, -score, conf, test, exp, pr))
            if not res:
                continue
            res.sort()
            nxt = res[1][0] if len(res) > 1 else 1.0
            scored.append((res[0], nxt, fi))
        scored.sort(key=lambda t: t[0][0])
        acc = 0
        for (pv, nscore, conf, test, exp, pr), nxt, fi in scored:
            fn = N.files[fi][0]
            if rnd == 0 or len(log) < 4000 and pv < 1e-2:
                xs_ = [x for _, x in pr]
                loc = X.tus[X.tu[xs_[0]]]['provisional_path'] if X.tu[xs_[0]] >= 0 else '?'
                log.append('cand r%d %-40s conf %d/%d exp %.2f p %.1e (next p %.1e) z %.1f @%06X %s'
                           % (rnd, fn, conf, test, exp, pv, nxt, -nscore, X.va[xs_[0]], loc))
            thr = BOOT_P if rnd == 0 else pthr
            z = -nscore
            ok = (conf >= 3 and pv < thr) or (conf >= 3 and pv < 1e-2 and z >= 2.5)                 or (conf >= 2 and pv < 1e-2 and z >= 4.0)
            if ok and nxt > 10 * pv:
                # re-verify against the current state (earlier acceptances this round may conflict)
                pr2 = [(p, x) for p, x in pr if p not in S.p2x and x not in S.x2p]
                c2, t2, e2, pv2 = verify(X, N, pr2, S)
                if -nscore == -1.0:
                    e2 += 1.0; pv2 = poisson_tail(c2, e2)
                if c2 < conf or pv2 > 2 * pv:
                    continue
                n_add = 0
                for p, x in pr2:
                    if size_llr(N.f[p]['size'], X.size[x]) < -1.0:
                        continue
                    if S.add(p, x, 3, 'seed placement', 'seed'):
                        n_add += 1
                placed.add(fi); acc += 1
                log.append('SEED r%d %-40s conf %d/%d exp %.2f p %.1e +%d' % (rnd, fn, c2, t2, e2, pv2, n_add))
        total += acc
        relax(X, N, S)
        propagate(X, N, S)
        log.append('round %d: +%d files, %d pairs' % (rnd, acc, len(S.p2x)))
        print('round %d: +%d files, %d pairs' % (rnd, acc, len(S.p2x)))
        if not acc:
            break
    return total


def evaluate(X, N, S, p, x):
    """Evidence for the hypothetical pair (p, x) given the current matching (p itself excluded)."""
    calls = []
    q = N.parent.get(p)
    if q in S.p2x and S.level[q] >= 2 and S.p2x[q] != x and X.calls(S.p2x[q], x):
        calls.append('caller ' + N.f[q]['name'])
    for c in N.children.get(p, ()):
        if c in S.p2x and S.level[c] >= 2 and S.p2x[c] != x and X.calls(x, S.p2x[c]):
            calls.append('callee ' + N.f[c]['name'])
    site = False
    if q in S.p2x and S.level[q] >= 2 and calls and calls[0].startswith('caller'):
        site = callsite_sandwich(X, N, S, q, p, x)
    f = N.f[p]
    for v, k_ in X.slot_of.get(x, ()):
        c = S.vtmap.get(v)
        if c and (f['cls'] == c or N.vt_of.get(p) == c):
            calls.append('vtable slot %d of %s = %s' % (k_, X.vt[v]['name'], c))
            break
    ids = N.files[f['fidx']][2]; k = f['fpos']
    sides, bad = [], False
    for rng, sign in ((range(k - 1, -1, -1), -1), (range(k + 1, len(ids)), 1)):
        for j in rng:
            q = ids[j]
            if q in S.p2x and q != p:
                y = S.p2x[q]
                d = abs(j - k)
                good = (y - x) * sign > 0 and abs(y - x) <= 2 * d + 2
                near = d <= 6 and abs(y - x) <= d + 3
                if S.level[q] >= 3:
                    if good and near:
                        sides.append((sign, d, abs(y - x)))
                    elif not good:
                        bad = True
                    break
                elif not good and S.level[q] >= 2:
                    bad = True
                    break
    sandwich = len(sides) == 2
    gapfit = sandwich and (sides[0][1] + sides[1][1]) <= 3 * (sides[0][2] + sides[1][2])         and (sides[0][2] + sides[1][2]) <= 3 * (sides[0][1] + sides[1][1]) + 4
    st = S.stage.get(p, '') if S.p2x.get(p) == x else ''
    placed = st.startswith(('seed', 'chain', 'vtseed'))
    strong = placed and not st.endswith('weak') and not st.startswith('vtseed')
    return dict(calls=calls, sandwich=sandwich, gapfit=gapfit, adjacent=len(sides) >= 1, bad=bad,
                site=site, placed=placed, strong=strong, sl=size_llr(f['size'], X.size[x]))


def callsite_sandwich(X, N, S, q, p, x):
    """p is a call-tree child of matched q.  True when p's nearest matched siblings (in q's
    reference order) map to callees of q's image that bracket x in call-site order, with no more
    unmatched callees in between than unmatched siblings + 1."""
    sib = N.children.get(q, [])
    ce = X.callees.get(S.p2x[q], [])
    pos = {y: i for i, y in enumerate(ce)}
    if x not in pos or p not in sib:
        return False
    k = sib.index(p)
    before = next(((j, S.p2x[c]) for j, c in reversed(list(enumerate(sib[:k])))
                   if c in S.p2x and S.level[c] >= 2 and S.p2x[c] in pos), None)
    after = next(((j, S.p2x[c]) for j, c in enumerate(sib) if j > k and c in S.p2x and S.level[c] >= 2
                  and S.p2x[c] in pos), None)
    if before is None and after is None:
        return False
    lo = pos[before[1]] if before else -1
    hi = pos[after[1]] if after else len(ce)
    if not (lo < pos[x] < hi):
        return False
    gap_s = (after[0] if after else len(sib)) - (before[0] if before else -1) - 1
    gap_c = sum(1 for y in ce[lo + 1:hi] if y not in S.x2p)
    return before is not None and after is not None and gap_c <= gap_s + 1


def grade(e):
    """Level from evidence (see State).  Call edges are the strong, position-independent evidence;
    file order (sandwich / adjacency to call-confirmed pairs) and membership of an edge-verified
    placement are supporting evidence; size is a filter."""
    if e['bad'] or e['sl'] < -0.5:
        return 0
    nc = len(e['calls'])
    if nc >= 2 or (nc >= 1 and (e['sandwich'] or (e['strong'] and e['adjacent']))):
        return 3
    if nc >= 1 and (e['adjacent'] or e['strong']) and e['sl'] >= 0.5:
        return 2
    if nc >= 1 and e['site'] and e['sl'] >= -1.0:
        return 2
    if e['sandwich'] and e['gapfit'] and e['sl'] >= 0.8:
        return 2
    if e['strong'] and e['adjacent'] and e['sl'] >= 0.8:
        return 2   # inside an edge-verified placement, next to a call-confirmed pair of its file
    if (nc >= 1 or e['adjacent']) and e['sl'] >= 1.2:
        return 1
    if e['strong'] and e['sl'] >= 0.8:
        return 1   # inside a strongly verified placement only
    return 0


def describe(e):
    parts = ['size_llr=%.2f' % e['sl']]
    if e['calls']:
        parts.append('calls[%s]' % '; '.join(e['calls'][:3]))
    if e.get('site'):
        parts.append('callsite:sandwich')
    if e.get('placed'):
        parts.append('placement')
    if e['sandwich']:
        parts.append('order:sandwich')
    elif e['adjacent']:
        parts.append('order:adjacent')
    return ' '.join(parts)


def relax(X, N, S, rounds=12):
    """Re-grade every pair against the others (synchronously, from the current optimistic levels)
    until stable, i.e. the greatest self-consistent assignment; pairs at level 0 are dropped."""
    for _ in range(rounds):
        new = {}
        for p, x in S.p2x.items():
            e = evaluate(X, N, S, p, x)
            new[p] = (grade(e), describe(e))
        changed = 0
        for p, (lv, why) in new.items():
            S.why[p] = why
            if lv != S.level[p]:
                changed += 1
                if lv == 0:
                    S.drop(p)
                else:
                    S.level[p] = lv
        if not changed:
            break


def candidates(X, N, S):
    cand = collections.defaultdict(set)
    for p, x in list(S.p2x.items()):
        if S.level[p] < 2:
            continue
        for c in N.children.get(p, ()):
            if c not in S.p2x:
                cand[c].update(y for y in X.callees.get(x, ()) if y not in S.x2p)
        q = N.parent.get(p)
        if q is not None and q not in S.p2x:
            cand[q].update(y for y in X.callers.get(x, ()) if y not in S.x2p)
        if S.level[p] < 3:
            continue
        f = N.f[p]; ids = N.files[f['fidx']][2]; k = f['fpos']
        for j in range(k + 1, len(ids)):
            q = ids[j]
            if q in S.p2x:
                break
            d = j - k
            cand[q].update(y for y in range(x + 1, min(len(X.va), x + 3 * d + 5)) if y not in S.x2p)
        for j in range(k - 1, -1, -1):
            q = ids[j]
            if q in S.p2x:
                break
            d = k - j
            cand[q].update(y for y in range(max(0, x - 3 * d - 4), x) if y not in S.x2p)
    return cand


def propagate(X, N, S, rounds=30):
    for rnd in range(rounds):
        scored = []
        for p, xs in candidates(X, N, S).items():
            ev = []
            for x in xs:
                e = evaluate(X, N, S, p, x)
                lv = grade(e)
                if lv:
                    ev.append((lv, len(e['calls']), e['sl'], x, e))
            if not ev:
                continue
            ev.sort(key=lambda t: (-t[0], -t[1], -t[2]))
            if len(ev) > 1 and ev[1][:2] == ev[0][:2] and ev[0][2] - ev[1][2] < 0.5:
                continue   # ambiguous: two candidates with the same support and similar size
            scored.append((ev[0], p))
        scored.sort(key=lambda t: (-t[0][0], -t[0][1], -t[0][2]))
        added = 0
        for (lv, nc, sl, x, e), p in scored:
            if p in S.p2x or x in S.x2p:
                continue
            e2 = evaluate(X, N, S, p, x)
            lv2 = grade(e2)
            if lv2:
                S.add(p, x, lv2, describe(e2), 'prop'); added += 1
        relax(X, N, S)
        if not added:
            break


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', default='.')
    ap.add_argument('--ps2', default='build/ps2')
    ap.add_argument('--out', default='build/ps2')
    ap.add_argument('--report', action='store_true')
    ap.add_argument('--decoy', action='store_true',
                    help='false-positive control: keep each file in emission (reverse source) order, so true '
                         'order-preserving placements disappear; whatever is still matched estimates noise')
    a = ap.parse_args()
    X = Xbox(a.root)
    X._lx = [math.log(s) for s in X.size]; X._wx = [weight(s) for s in X.size]
    N = Named(a.ps2, decoy=a.decoy)
    if a.decoy:
        a.out = os.path.join(a.out, 'decoy')
    print('xbox: %d game functions, %d TUs; named: %d functions in %d files, %d tree edges, %d vt members'
          % (len(X.va), len(X.tus), len(N.f), len(N.files), len(N.parent), len(N.vt_of)))
    S = State(X, N)
    log = []
    cands = placements(X, N)
    nc = chain_seed(X, N, S, log)
    nv = vt_seed(X, N, S, log)
    print('chains first: %d; vtable seeds: %d classes; pairs %d' % (nc, nv, len(S.p2x)))
    for outer in range(4):
        before = len(S.p2x)
        nc = chain_seed(X, N, S, log)
        n = seed(X, N, S, log, cands)
        propagate(X, N, S)
        print('pass %d: %d chains, %d files, pairs %d' % (outer, nc, n, len(S.p2x)))
        if len(S.p2x) <= before:
            break
    write(X, N, S, a.out, log, a.report)


def write(X, N, S, out, log, report):
    os.makedirs(out, exist_ok=True)
    rows = []
    for p, x in S.p2x.items():
        f = N.f[p]
        lv = S.level[p]
        ev = [S.why[p], 'via=' + S.stage[p]]
        if f['kind'] == 'ps2-game' and lv > 2:
            # a PS2-only implementation (DirtySock, VU, IOP...): the Xbox has a different
            # implementation of the same interface, so sizes and order are weak evidence
            lv = 2; ev.append('capped:ps2-specific-file')
        lvl = {3: 'high', 2: 'medium', 1: 'low'}[lv]
        if p in N.vt_of:
            ev.append('vt:%s' % N.vt_of[p])
        rows.append(dict(va=X.va[x], name=f['name'], file=f['file'], conf=lvl, ps2_size=f['size'],
                         x_size=X.size[x], tu=X.tu[x], ev=' '.join(ev), p=p, x=x))
    rows.sort(key=lambda r: r['va'])
    with open(os.path.join(out, 'func_names.csv'), 'w', newline='', encoding='utf-8') as fh:
        w = csv.writer(fh)
        w.writerow(['xbox_va', 'proposed_name', 'ps2_file', 'confidence', 'xbox_size', 'ps2_size', 'xbox_tu',
                    'existing_name', 'evidence'])
        for r in rows:
            nm = X.names.get(r['va'], ('', ''))[0]
            w.writerow(['0x%06X' % r['va'], r['name'], r['file'], r['conf'], r['x_size'], r['ps2_size'],
                        X.tus[r['tu']]['provisional_path'] if r['tu'] >= 0 else '', nm, r['ev']])
    # TU proposals: an Xbox provisional TU may hold several source files (the split is provisional),
    # so every file with real support is listed with its address span
    W = {'high': 3, 'medium': 2, 'low': 1}
    by_tu = collections.defaultdict(list)
    for r in rows:
        if r['tu'] >= 0:
            by_tu[r['tu']].append(r)
    tu_rows = []
    for t, rs in sorted(by_tu.items()):
        per = collections.OrderedDict()
        for r in sorted(rs, key=lambda r: r['va']):
            d = per.setdefault(r['file'], dict(high=0, medium=0, low=0, lo=r['va'], hi=r['va']))
            d[r['conf']] += 1; d['hi'] = r['va']
        tot = sum(W[r['conf']] for r in rs)
        sup = [(f, d) for f, d in per.items() if d['high'] >= 1 or d['medium'] >= 2]
        nf = int(X.tus[t]['n_funcs'])
        if sup:
            names = '+'.join(f for f, _ in sup)
            hi = sum(d['high'] for _, d in sup); md = sum(d['medium'] for _, d in sup)
            share = sum(W['high'] * d['high'] + W['medium'] * d['medium'] + d['low'] for _, d in sup) / tot
            weakest = min(sup, key=lambda fd: (fd[1]['high'], fd[1]['medium']))[1]
            if weakest['high'] >= 2 and share >= 0.8:
                lvl = 'high'
            elif share >= 0.6:
                lvl = 'medium'
            else:
                lvl = 'low'
        else:
            (best, d), = sorted(per.items(), key=lambda fd: -(fd[1]['medium'] * 2 + fd[1]['low']))[:1]
            names, lvl, share = best, 'low', 0.0
        ev = '; '.join('%s %06X-%06X h%d/m%d/l%d' % (f, d['lo'], d['hi'], d['high'], d['medium'], d['low'])
                       for f, d in per.items())
        note = ' | SPLIT: provisional TU spans %d source files' % len(sup) if len(sup) > 1 else ''
        tu_rows.append([t, X.tus[t]['provisional_path'], names, lvl,
                        'matched %d/%d funcs; %s%s' % (len(rs), nf, ev, note)])
    with open(os.path.join(out, 'tu_names.csv'), 'w', newline='', encoding='utf-8') as fh:
        w = csv.writer(fh)
        w.writerow(['tu_index', 'provisional_path', 'proposed_file', 'confidence', 'evidence'])
        w.writerows(tu_rows)
    # vtables: classes of the methods (level >= 2) sitting in each Xbox vtable's slots
    vv = collections.defaultdict(collections.Counter)
    for r in rows:
        if r['conf'] == 'low':
            continue
        cls = N.f[r['p']]['cls']
        for v, k in X.slot_of.get(r['x'], ()):
            if cls:
                vv[v][(cls, r['conf'])] += 1
    with open(os.path.join(out, 'vtable_names.csv'), 'w', newline='', encoding='utf-8') as fh:
        w = csv.writer(fh)
        w.writerow(['vtable_va', 'placeholder', 'n_slots', 'proposed_class', 'ps2_slots', 'confidence', 'evidence'])
        for v in sorted(set(vv) | set(S.vtmap)):
            c = collections.Counter()
            for (cls, lv), n in vv[v].items():
                c[cls] += n
            if S.vtmap.get(v):
                c[S.vtmap[v]] += 0
            if not c:
                continue
            cls, n = c.most_common(1)[0]
            nhigh = vv[v][(cls, 'high')]
            agree = n / max(1, sum(c.values()))
            lvl = 'high' if nhigh >= 2 and agree == 1.0 else ('medium' if n >= 2 and agree >= 0.75 else 'low')
            w.writerow(['0x%06X' % v, X.vt[v]['name'], X.vt[v]['n'], cls,
                        N.vtables.get(cls, {}).get('slots', ''), lvl,
                        'slot methods: ' + ' '.join('%s:%d' % kv for kv in c.most_common(4))
                        + ('; vtable-seed' if v in S.vtmap else '')
                        + '; (shared base-class slots also vote, so a derived class may show its base)'])
    with open(os.path.join(out, 'correlate.log'), 'w', encoding='utf-8') as fh:
        fh.write('\n'.join(log) + '\n')
    # summary
    fc = collections.Counter(r['conf'] for r in rows)
    tc = collections.Counter(r[3] for r in tu_rows)
    print('functions: %d (high %d, medium %d, low %d)' % (len(rows), fc['high'], fc['medium'], fc['low']))
    print('TUs: %d (high %d, medium %d, low %d)' % (len(tu_rows), tc['high'], tc['medium'], tc['low']))
    # edge-consistency estimate over all matched pairs
    tot = ok = 0
    for p, x in S.p2x.items():
        q = N.parent.get(p)
        if q in S.p2x:
            tot += 1; ok += X.calls(S.p2x[q], x)
    print('tree edges between matched functions confirmed by Xbox direct calls: %d/%d' % (ok, tot))
    for line in diagnostics(X, N, S, {r['p']: r['conf'] for r in rows}):
        print(line)
    if report:
        print('\nspot-check: high-confidence proposals at addresses that already have a name')
        hs = [r for r in rows if r['conf'] == 'high' and r['va'] in X.names
              and not any(t in X.names[r['va']][0] for t in ('FUN_', 'Func_', 'Func1', 'sub_', 'Vfn', 'Slot'))]
        step = max(1, len(hs) // 20)
        for r in hs[::step][:20]:
            print('  0x%06X  %-36s %s' % (r['va'], X.names[r['va']][0][:36], r['name'][:90]))


def diagnostics(X, N, S, conf):
    """Validation that does not reuse the acceptance evidence.

    vtable coherence: a PS2 function first referenced by class C's vtable, matched to an Xbox function
    that sits in vtable V's slots, votes V -> C; a correct matching maps each V to one class (or its
    bases), so the share of votes agreeing with V's majority class estimates precision for those pairs.
    class coherence: functions of one PS2 class should land in few Xbox TUs."""
    out = []
    votes = collections.defaultdict(collections.Counter)
    who = collections.defaultdict(list)
    for p, x in S.p2x.items():
        if p in N.vt_of and x in X.slot_of:
            for v, k in X.slot_of[x]:
                votes[v][N.vt_of[p]] += 1
                who[v].append((p, conf.get(p)))
    agree = tot = 0
    by = collections.Counter(); byok = collections.Counter()
    for v, c in votes.items():
        top, n = c.most_common(1)[0]
        tot += sum(c.values()); agree += n
        for p, lv in who[v]:
            by[lv] += 1
            byok[lv] += N.vt_of[p] == top
    out.append('vtable coherence: %d/%d slot matches agree with the majority class of their vtable (%d vtables)'
               % (agree, tot, len(votes)) + ''.join(' %s %d/%d' % (k, byok[k], by[k]) for k in ('high', 'medium', 'low')))
    return out


if __name__ == '__main__':
    main()

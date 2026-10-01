"""Joint feasibility of a .bss order model over a chosen set of original TUs (shared header names).
Interval propagation with clamped bounds; reports the first TU whose addition makes it infeasible."""
import sys
from collections import defaultdict
from orig_fit2 import get_seqs
from predict import bucket

def solve(seqs, T, desc=True, tie_fwd=True):
    tr = (lambda x: x) if desc else (lambda x: 1023 - x)
    lo = defaultdict(int); hi = defaultdict(lambda: 1023)
    for _ in range(500):
        changed = False
        for seg, vs in seqs:
            for (u, ku, nu, _), (v, kv, nv, _) in zip(vs, vs[1:]):
                Su, Sv = tr(T(nu)), tr(T(nv))
                d = 0 if ((ku < kv) == tie_fwd) else 1
                need = min(lo[v], Sv) + d
                if Su < need or need > 1023: return False, seg, (u, v)
                if lo[u] < need: lo[u] = need; changed = True
                cap = min(hi[u], Su) - d
                if cap < 0 and Sv > cap: return False, seg, (u, v)
                if Sv > cap and hi[v] > cap: hi[v] = cap; changed = True
                if lo[v] > hi[v]: return False, seg, (v,)
                if lo[u] > hi[u]: return False, seg, (u,)
        if not changed:
            return True, dict(lo), dict(hi)
    return None, None, None

MODELS = {
    "name only (asc)": (lambda n: 1023, False),
    "name only (desc)": (lambda n: 1023, True),
    "desc min $S": (lambda n: bucket(f"$S{n}"), True),
}

if __name__ == "__main__":
    seqs = get_seqs()
    byseg = dict(seqs)
    for name, (T, desc) in MODELS.items():
        for tie in (True, False):
            acc = []
            first_fail = None
            for seg, vs in seqs:
                ok, *_ = solve(acc + [(seg, vs)], T, desc, tie)
                if ok:
                    acc.append((seg, vs))
                elif first_fail is None:
                    first_fail = seg
            print(f"{name:18s} tie_fwd={tie}: {len(acc)}/{len(seqs)} TUs jointly consistent (greedy); first rejected seg {first_fail}")

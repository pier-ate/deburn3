"""Per-TU numbering offset: fit the bulk with c=22, then for each remaining TU find the offsets c'
that keep the whole system consistent (TU-specific T)."""
from collections import defaultdict
from orig_fit2 import get_seqs
from predict import bucket

def solve_multi(items):
    """items: list of (seg, vs, c)."""
    lo = defaultdict(int); hi = defaultdict(lambda: 1023)
    for _ in range(500):
        changed = False
        for seg, vs, c in items:
            for (u, ku, nu, _), (v, kv, nv, _) in zip(vs, vs[1:]):
                Su, Sv = bucket(f"$S{nu + c}"), bucket(f"$S{nv + c}")
                d = 0 if ku < kv else 1
                need = min(lo[v], Sv) + d
                if Su < need or need > 1023: return False
                if lo[u] < need: lo[u] = need; changed = True
                cap = min(hi[u], Su) - d
                if cap < 0: return False
                if Sv > cap and hi[v] > cap: hi[v] = cap; changed = True
                if lo[v] > hi[v] or lo[u] > hi[u]: return False
        if not changed: return True
    return None

if __name__ == "__main__":
    seqs = dict(get_seqs())
    REJ = [25, 26, 83, 84, 89, 92, 93, 107, 155, 228, 240, 249, 280, 283, 290, 301, 303, 304, 305, 315, 322, 328, 363, 392, 397, 398, 465, 471]
    base = [(s, v, 22) for s, v in seqs.items() if s not in REJ]
    for s in REJ:
        good = [c for c in range(0, 160, 2) if solve_multi(base + [(s, seqs[s], c)])]
        print(s, good[:12])

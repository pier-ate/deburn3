"""Feasibility of order models on the original XBE's per-TU initialiser destinations.
For a model, eff(v) = comb(b(v), T(n_v)) and the .bss order is eff descending/ascending with ties by
initialiser order (fwd or rev). Header constants share b across TUs. Interval propagation on b."""
import os, pickle, csv, sys
from collections import defaultdict
import orig_check
from orig_check import load
from orig_fit import tu_vars
from predict import bucket

def get_seqs():
    orig_check.split_variants = False
    E = pickle.load(open(os.path.join(orig_check.ROOT, "build", "agent_xcu", "entries2.pkl"), "rb"))
    segs = list(csv.DictReader(open(os.path.join(orig_check.ROOT, "config", "xcu", "xcu_segments.csv"))))
    seqs = []
    for t, s in zip(load(), segs):
        a, b = int(s["first_entry_index"]), int(s["last_entry_index"])
        if t["seg"] == 0 or not t["blocks"]:
            continue
        vs = tu_vars(t, E[a:b + 1]); vs.sort(key=lambda x: x[3])
        seqs.append((t["seg"], vs))
    return seqs

def feasible(seqs, T, comb="min", desc=True, tie_fwd=True, rounds=100):
    """T(n) -> threshold. Works on transformed key so that the order is 'eff descending'."""
    # map to descending-min form: for asc/max use x' = 1023 - x
    tr = (lambda x: x) if desc else (lambda x: 1023 - x)
    if (comb == "min") != desc:
        return None  # only min-desc and max-asc are monotone-equivalent here
    lo = defaultdict(int); hi = defaultdict(lambda: 1023)
    bad = 0
    for _ in range(rounds):
        changed = False; bad = 0
        for seg, vs in seqs:
            for (u, ku, nu, _), (v, kv, nv, _) in zip(vs, vs[1:]):
                Su, Sv = tr(T(nu)), tr(T(nv))
                d = 0 if ((ku < kv) == tie_fwd) else 1
                need = min(lo[v], Sv) + d
                if Su < need: bad += 1; continue
                if lo[u] < need: lo[u] = need; changed = True
                cap = min(hi[u], Su) - d
                if Sv > cap and hi[v] > cap: hi[v] = cap; changed = True
                if lo[v] > hi[v] or lo[u] > hi[u]: bad += 1
        if not changed: break
    return bad

if __name__ == "__main__":
    seqs = get_seqs()
    print("pairs:", sum(len(v) - 1 for _, v in seqs))
    tests = {}
    for fmt in ("$S{}", "_$S{}", "$E{}", "_$E{}"):
        for off in (-1, 0, 1):
            tests[f"{fmt}{off:+d}"] = (lambda n, fmt=fmt, off=off: bucket(fmt.format(n + off)))
    tests["none(1023)"] = lambda n: 1023
    for name, T in tests.items():
        for desc in (True, False):
            for tie in (True, False):
                b = feasible(seqs, T, "min" if desc else "max", desc, tie)
                print(f"{name:12s} {'desc-min' if desc else 'asc-max '} tie_fwd={tie}: violations {b}")

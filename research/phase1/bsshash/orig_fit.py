"""Fit the LTCG dynamic-initialiser .bss model to the original XBE.

Model (docs/research/bss-order.md): inside a module, dynamically initialised globals are laid out in
descending eff = min(bucket(name), bucket("$S<n>")), ties by initialiser order, where $S<n> is the
.CRT$XCU entry symbol of the variable's initialiser (n = 2k for the k-th initialiser of the module when
no initialiser registers a destructor).

Unknowns: bucket of each header constant (shared by every TU that includes the header) and of each
TU-local variable. This script propagates interval constraints over all TUs and reports whether one
assignment of header-constant buckets explains every TU, then builds and verifies such an assignment.
"""
import re, sys
from collections import defaultdict
from orig_check import load, BL
import orig_check
from predict import bucket

BSS_LO, BSS_HI = 0x41A7AC, 0x76B93C
SB = {}
def sbucket(n):
    if n not in SB:
        SB[n] = bucket(f"$S{n}")
    return SB[n]


def tu_vars(t, ents):
    """-> list of (var id, k, S-number, dest) for single-.bss-dest initialisers, in initialiser order."""
    out = []
    n = 0
    for k, ((mid, dests), e) in enumerate(zip(t["members"], ents)):
        n += 1                                  # $E
        txt = " ; ".join(e.get("text") or [])
        if "call 0x24334d" in txt:              # atexit: destructor thunk takes a number
            n += 1
        n += 1                                  # $S
        d = dests
        if not d:
            m = re.search(r"mov e[a-z]x, (0x[0-9a-f]+)", txt) or re.search(r"push (0x[0-9a-f]{6})", txt)
            d = [int(m.group(1), 16)] if m else []
        if len(d) == 1 and BSS_LO <= d[0] < BSS_HI:
            vid = mid if mid else f"L{t['seg']}.{k}"
            out.append((vid, k, n, d[0]))
    return out


def main():
    orig_check.split_variants = False
    import pickle, os
    E = pickle.load(open(os.path.join(orig_check.ROOT, "build", "agent_xcu", "entries2.pkl"), "rb"))
    import csv
    segs = list(csv.DictReader(open(os.path.join(orig_check.ROOT, "config", "xcu", "xcu_segments.csv"))))
    tus = load()
    seqs = []
    for t, s in zip(tus, segs):
        a, b = int(s["first_entry_index"]), int(s["last_entry_index"])
        if t["seg"] == 0 or not t["blocks"]:
            continue
        vs = tu_vars(t, E[a:b + 1])
        vs.sort(key=lambda x: x[3])           # .bss address order
        seqs.append((t["seg"], vs))
    # interval domains on buckets
    lo = defaultdict(int); hi = defaultdict(lambda: 1023)
    def eff_lo(v, S): return min(lo[v], S)
    def eff_hi(v, S): return min(hi[v], S)
    changed = True; it = 0; bad = set()
    while changed and it < 200:
        changed = False; it += 1
        for seg, vs in seqs:
            for (u, ku, nu, _), (v, kv, nv, _) in zip(vs, vs[1:]):
                Su, Sv = sbucket(nu), sbucket(nv)
                d = 0 if ku < kv else 1
                # eff_u >= eff_v + d
                need = eff_lo(v, Sv) + d
                if Su < need:
                    bad.add((seg, u, v)); continue
                if lo[u] < need:
                    lo[u] = need; changed = True
                cap = eff_hi(u, Su) - d
                if Sv > cap and hi[v] > cap:
                    hi[v] = cap; changed = True
                if lo[v] > hi[v] or lo[u] > hi[u]:
                    bad.add((seg, u, v))
    hdr = sorted(v for v in set(lo) | set(hi) if not v.startswith("L"))
    print(f"TUs: {len(seqs)}, propagation rounds: {it}, violated constraints: {len(bad)}")
    for x in sorted(bad)[:20]:
        print("   ", x)
    print("header-constant bucket intervals:")
    for v in sorted(hdr, key=lambda v: (v.split('.')[0], int(v.split('.')[1]))):
        print(f"   {v:7s} [{lo[v]:4d}, {hi[v]:4d}]")
    # build a concrete assignment (lowest feasible bucket) and re-predict every TU
    ok = 0
    mism = []
    for seg, vs in seqs:
        def key(x):
            v, k, n, _ = x
            return (-min(lo[v], sbucket(n)), k)
        pred = sorted(vs, key=key)
        if [x[0] for x in pred] == [x[0] for x in vs]:
            ok += 1
        else:
            mism.append(seg)
    print(f"TUs reproduced with the lowest-bound assignment: {ok}/{len(seqs)}; mismatches: {mism[:30]}")
    return lo, hi, seqs


if __name__ == "__main__":
    main()

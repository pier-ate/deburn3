"""Joint fit over every original TU with $S numbering n = 2k + c; greedy: add TUs while consistent."""
import sys
from orig_fit2 import get_seqs
from orig_fit3 import solve
from predict import bucket
c = int(sys.argv[1]) if len(sys.argv) > 1 else 22
seqs = get_seqs()
T = lambda n: bucket(f"$S{n + c}")
ok, lo, hi = solve(seqs, T, True, True)
print("offset", c, "all TUs jointly consistent:", ok)
if not ok:
    acc = []; rej = []
    for s in seqs:
        r, *_ = solve(acc + [s], T, True, True)
        (acc if r else rej).append(s)
    print(f"greedy: {len(acc)} consistent, rejected {[s for s, _ in rej]}")
    ok, lo, hi = solve(acc, T, True, True)
hdr = sorted(k for k in lo if not k.startswith("L"))
print("header constant bucket intervals:", {k: (lo[k], hi.get(k, 1023)) for k in hdr})

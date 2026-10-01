"""Search a per-program $S numbering offset c (n -> n + c) that makes representative original TUs
jointly consistent with the desc-min model (and the name-only models as a control)."""
from orig_fit2 import get_seqs
from orig_fit3 import solve
from predict import bucket
seqs = dict(get_seqs())
import sys
REP = [int(x) for x in sys.argv[1:]]
sub = [(s, seqs[s]) for s in REP if s in seqs]
for c in range(0, 400):
    for fmt in ("$S{}",):
        ok, *_ = solve(sub, lambda n, c=c: bucket(fmt.format(n + c)), True, True)
        if ok: print("feasible: offset", c, fmt)
for desc in (True, False):
    ok, *_ = solve(sub, lambda n: 1023, desc, True); print("name-only desc" if desc else "name-only asc", ok)
    ok, *_ = solve(sub, lambda n: 1023, desc, False); print("   tie rev", ok)

"""Pairs of original TUs with independent numbering offsets (c1, c2): which combinations are
jointly consistent with the dynamic model (shared header-constant names)?"""
import sys
from orig_fit2 import get_seqs
from orig_pertu import solve_multi
seqs = dict(get_seqs())
a, b = int(sys.argv[1]), int(sys.argv[2])
hits = [(c1, c2) for c1 in range(0, 81, 2) for c2 in range(0, 81, 2)
        if solve_multi([(a, seqs[a], c1), (b, seqs[b], c2)])]
print(a, b, len(hits), "of", 41 * 41, "with c1=22:", [h for h in hits if h[0] == 22])

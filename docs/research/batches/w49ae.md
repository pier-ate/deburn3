w49ae report (see docs/research/batches/w49ae.md for the full write-up)

va | size | status | attempts | note
0x1C28E0 | 735 | NONMATCHING | 3 | 195 -> 195 (operand order of scale2.x * size; reverted)
0x1C23E0 | 939 | NONMATCHING | 3 | 190 -> 190 (spr-first / in-place outline variants 191/192; reverted)
0x1C2D90 | 642 | NONMATCHING | 8 | 188 -> 166 (p = ctx->params, sum hoisted into lineH reused in place)
0x1C3020 | 661 | NONMATCHING | 3 | 182 -> 179 (align before lineH)
0x1891F0 | 1135 | NONMATCHING | 5 | 197 -> 184 (pair-index loop i with separate k)
0x18EA50 | 948 | NONMATCHING | 5 | 203 -> 130 (CVec4 pos copy-initialised: dword copy, not movaps)

0 MATCH gained, 0 lost (whole tree 3528 matched before and after; dependents of render2d_005 re-run).

New rules: see "Proposed RULES.md lines" in docs/research/batches/w49ae.md.
Split corrections: none.
Merge items: none (no shared header changed).
symbols.csv rows: none.

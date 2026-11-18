f5c working report (final). Full write-up: docs/research/batches/f5c.md

va | size | status | attempts | note
0x4BFC0 | 973 | MATCH | 7 forms | 25 -> 0: layer pointer read into a local in its own statement before AddChildAt
0x526C0 | 998 | NONMATCHING | 24 forms | 31 -> 16: two rectMin.Set(0,0) calls; left = scale-slot store scheduling in two palette blocks
0x2B690 | 1112 | NONMATCHING | 30 forms | 34 -> 18: one function-scope `int value` shared with state 6's query result (non-volatile); left = store position + unfolded reload
0x51230 | 1056 | NONMATCHING | 8 forms | 24 -> 24: BONUS SetText store/text loads scheduled after the constant pushes
0x31AB0 | 860 | NONMATCHING | 35 forms | 21 -> 21: XMM rotation one/d/quotient
0x24400 | 842 | NONMATCHING | 11 forms | 27 -> 27: unrolled first iteration loads lap into ECX

New rules: see "Rules worth keeping" in docs/research/batches/f5c.md (three f5c lines).
Split corrections: none.
Merge items for header owners: none.
Helper call changes: hud_008 0x526C0 adds two CVec2::Set expansions (header inline, include/core/vec2.h).
Proposed symbols.csv rows: none.
0 MATCH lost (tuscore --cmp, six TUs).

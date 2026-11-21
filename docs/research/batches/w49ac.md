w49ac (Opus) report
va | size | status | attempts | note
0x16EC70 | 0x389 | NONMATCHING 208 -> 122 | 8 | r0 = m_racer named local first in the loop body (rel + zero-length fallback), second `r` before dir; conv SAME
0x1239C0 | 0x604 | NONMATCHING 219 -> 218 | 6 | CRow3 12-byte struct copy of the normal; fresh list re-read in the hit arm is structurally right but scores 226 (not kept)
0x12A8B0 | 0x34e | NONMATCHING 205 (unchanged) | 4 | (i+0x18)<<7 pose offset / byte-offset angle: 241 / 215 / 226; reverted
0x4A470  | 0x2cf | NONMATCHING 222 (unchanged) | 3 | c.v stores, per-use zero stores: 222; reverted
Counts: matched 0 / attempted 4 / assigned 4. 0 MATCH lost (tuscore --cmp on all four TUs: 0 lost).

New matching rules (details in docs/research/batches/w49ac.md):
- A named local at the top of the loop body for the object the game loads first (m_racer) fixes the load/lea order of the whole first half (0x16EC70 208 -> 122); two locals (early, and re-read after a call) keep `this` in EDI, one local moved it to EBX.
- A 12-byte normal copied as three dwords through two pointers = file-local struct { float x,y,z; } assignment (0x1239C0).
- CastWheelRay 0x123790 this/id swap explained by w16a rules 1 and 6: ok lives in CL in the game (Dot block scratch = EDX/EAX), ours spills it; the game re-reads [this+0x200] after the Dot (EAX clobbered), ours CSEs it (one this-use fewer).

Split corrections: none.
Merge items for header owners: none (no shared header touched).
Proposed symbols.csv rows: none.

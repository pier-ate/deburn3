w49ad report (structural repair, offline frontend). Full write-up: docs/research/batches/w49ad.md

va | size | status | attempts | note
0xEBE20 | 296 insns | NONMATCHING 224 -> 135 | ~9 | loop-invariant locals inside the loop body; driver escape 0x571BA4 instead of 0x571B24; y before the field stores
0xE5570 | 281 insns | NONMATCHING 214 -> 209 | ~7 | isRacer/online order, lobbySlot uninitialised, textIdx if/else
0xF6B40 | 176 insns | NONMATCHING 232 -> 229 | ~5 | FeFindGlyphInt for the in-loop lookup; g_font reload = register pressure
0xB7E60 | 348 insns | NONMATCHING 225 -> 225 | ~4 | asymmetric size sum 236, sprite local 273, named nx identical; unchanged
All four TUs: tuscore --cmp 0 lost, 0 gained.

New matching rules
- Loop-invariant locals (CVec2 constants, hoisted global copies) declared inside the loop body are hoisted by VC
  behind the zero-trip guard (the game's layout); declared before the loop they sit above the guard (0xEBE20 224 -> 146).
- Driver escape: escape the global the game re-reads in the loop, not the one it keeps in a register (0xEBE20 146 -> 141).
- Statement position of a float expression moves its scheduling against the following stores (0xEBE20 141 -> 135).
- `racer + (f ? a : b)` = neg/sbb/and; branching add = `t = racer; if (f) t += a; else t += b;` (0xE5570).
- Uninitialised local read on one path only drops the extra zero store (0xE5570 lobbySlot).
- g_font reloads in BuildFeTextRects are register pressure (Find clobbers ECX), not aliasing (0xF6B40).

Split corrections: none.

Merge items for header owners: none. harness/frontend/widgets/widgets_007.drv.cpp: g_ebeEscape now { &g_fe_571BA4 }.
Candidates to re-check with the same lever (loop-invariant locals before a for that the game has behind the guard):
other widget list builders in widgets_007 / C_vt_003AB500 with a `CVec2 piv(...)` set before a `for (j..)` loop.

Proposed symbols.csv rows: none.

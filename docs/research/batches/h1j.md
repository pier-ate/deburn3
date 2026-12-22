Batch h1j: front-end widgets, second group (C_vt_003AB5A0, C_vt_003AB500, widgets_007)

va | size | status (old -> new score) | attempts | note
0xE3B70 | 0x313 | MATCH (89 -> 0) | 30 | second block's growth is `(size * p0) * 1.0f`; first block's 0.2 through a double conversion (permuter)
0xEAA10 | 0x245 | MATCH (55 -> 0) | 40 | SetListBar called in both arms with every argument, the sprite and y included, written out in each
0xE7A70 | 0x1D0 | NONMATCHING 41 -> 20 | 60 | separate `digits` pointer; the `short` index copy is gone; left: the '+' prefix's two registers
0xE68F0 | 0x276 | NONMATCHING 75 -> 45 | 45 | text cursor set after the count is read; position from temporaries
0xE6320 | 0x38A | NONMATCHING 160 -> 81 | 40 | both bar blocks = one inlined SetSplitBar(spr, anchor, pivot, size, colour)
0xE84E0 | 0x58B | NONMATCHING 134 -> 91 | 30 | prog memory-homed (CONV_EXPOSE), no initial 0; left: horizon / dt re-reads in the row loop
0xCC080 | 0x3BF | NONMATCHING 151 -> 83 | 60 | row set-up as an inline helper; statement order; left: one missing kill of the mode byte
0xCCC90 | 0x265 | NONMATCHING 154 -> 131 | 25 | re-open arm = inlined Func_D5DA0 body; only the zero register's home is left
0xEBE20 | 0x4B2 | NONMATCHING 135 -> 121 | 16 | arrow sprite through an inlined SetGoalImage; left: frame slot order (i lowest, owner highest)
0xED280 | 0x2A7 | NONMATCHING 48 (no change) | 27 | permuter 26, only through empty `if (name) {}` nests (more references to name lower its slot): not kept
0xE7640 | 0x26B | NONMATCHING 75 (no change) | 8 | temp-register rotation only
0xECB60 | 0x2FF | NONMATCHING 45 (no change) | 7 | split-bar helper 56, scalar ky 58-68
0xEB5E0 | 0x83F | NONMATCHING 72 (no change) | 8 | pitch from the global 281-297; trim-loop, temporary and else forms: no change
0xE8BC0 | 0xD21 | not attempted (53) | 0 | read only: 27+ forms in earlier batches, nothing new to test
0xE5B90 | 0x5A7 | not attempted (165) | 0 | f43b tried 16 variants
0xCBE40 | 0x231 | not attempted (31) | 0 | unchanged by the LayoutPrompt edits

New rules (evidence)
1. Both arms of an if call the same inlined set-up helper with EVERY argument written out in each arm (sprite look-up, y, pivot): VC hoists the common part, and the doubled references decide the registers (the pitch, 120.0 and the callback address of 0xEAA10 took the game's homes). Sprite in a local: 44; y in a local: 55-56; both written out: 0. It applies where ours differs only by which loop-invariant constant gets which register. It does not transfer to code without two arms (0xEBE20: y written out twice 180).
2. A sprite colour copied onto itself in the game (`movaps xmm0,[eax+0x10]; movaps [eax+0x10],xmm0`) is an inlined set-up helper with a colour reference parameter (0xE6320 160 -> 112 -> 81).
3. A row-setting helper that takes a pointer to the array element gives the direct `[edi+0x10]` stores and makes VC reload other members (0xCC080 151 -> 119).
4. A growth written `(size * amount) * 1.0f` keeps the extra CVec2 round trip, so a repeated block can be the first block's expression with scale 1 (0xE3B70 89 -> 35).
5. A float factor converted through double (`* (double)g_k3A69B4`) stays in its own register and swaps the addss roles (0xE3B70 35 -> 0; the cast alone is the lever).
6. Text with a sign: set the cursor after the count is read (0xE68F0 -26), or set `digits = text + 1` inside the sign arm (0xE7A70 41 -> 26 -> 20).
7. A clamped fraction the game stores to one slot and re-reads is memory-homed: CONV_EXPOSE plus no initial value (0xE84E0 134 -> 103 -> 91). Exposing its neighbours too was worse (147-198).
8. Re-open arm of 0xCCC90: Func_D5DA0's body inlined, with the saved 64-bit flags and count read in the argument list (154 -> 131).

Split corrections: none.
Merge items: none (no shared header or harness file changed).
symbols.csv rows: none.
Behaviour bugs: none found.

Files changed
src/frontend/widgets/C_vt_003AB5A0.cpp
src/frontend/widgets/C_vt_003AB500.cpp
src/frontend/widgets/widgets_007.cpp

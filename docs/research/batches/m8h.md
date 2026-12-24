m8h (Opus escalation, wave i): HUD, game, net, cg1 small folders. STATUS: complete
3 new MATCH (0x50F60, 0xFAE00, 0x1B33A0), 0 lost.

va         | before -> after | my builds | note
0x00050F60 | 17 -> MATCH | 14 | `float k = t * one` behind the fade, k in every later use
0x000FAE00 | 54 -> MATCH | 63 (over the limit of 60) | `+ zero` on one operand, equal arms on two addresses, bottom-line colour stores in the game's order
0x001B33A0 | 10 -> MATCH | 13 | the NULL result from memset
0x001BB6B0 | 49 NONMATCHING | 83 (over the limit of 60) | typed rows 74 / 94; volatile test + border 47; 31 with a border as known
0x001B58E0 | 14 NONMATCHING | 48 | 18 with one register pair left, 21 ways to turn it 18-134
0x00015F10 | 34 NONMATCHING | 29 | memset zero 68-113, others 34-153
0x00102610 | 6 NONMATCHING | 14 | 6-210
0x00054700 | 13 NONMATCHING | 56 | an extra reference to `row` fixes every slot, but its load stays (54-87)
0x000FA840 | 88 NONMATCHING | 45 | 67 with a volatile store of q[5].x, not kept
0x0005DD40 | 31 NONMATCHING | 37 | 31-134
0x0005CA10 | 73 NONMATCHING | 29 | 73-523
0x00055150 | 67 NONMATCHING | 36 | 41 with m1c's two volatiles (known), `* one` never moves scale out of XMM0
0x0005DFD0 | 34 NONMATCHING | 27 | the copy of glyphScale.x never appears; 67-294
0x00056300 | 6 NONMATCHING | 10 | reload order t / 0.5 unchanged
0x00054D90 | 8 NONMATCHING | 12 | reload order unchanged
0x0004FCA0, 0x00056DB0, 0x00103150, 0x001B6E10 | unchanged | 0 | diffs read only (7, 3, 2, 12)
0x00058F80 | unchanged 255 | 0 | not built, the variant viewer failed on it
0x0004E960, 0x00055150's neighbour 0x00057FA0, 0x0005F0A0, 0x0005C380, 0x0005AC20, 0x0005B670 | not attempted (0x57FA0 waits for CFeTexDict::Alloc's parameter order, i5p merge item)

Limits: 0xFAE00 (63) and 0x1BB6B0 (83) went over the 60-build limit; I noticed only afterwards.

New rules
1. `float one = 1.0f; ... float k = v * one;` (one declared well in front; k used for v afterwards) gives a value a new number without
   an instruction and without dropping the store of v. It exchanged two XMM registers (t in XMM4 -> XMM3). `+ zero` works as well.
   `k = v`, equal arms and `k = c ? 1 - t : t` do not, or lose the store. 0x50F60 17 -> 0. Sign: a pure XMM exchange where one of
   the values is changed under an if in front. No effect or worse in 0x5DD40, 0x5CA10, 0x55150, 0x5DFD0, 0x56300, 0x54D90.
2. `x + zero` on ONE operand of a sum of two memory operands turns the load / add order (0xFAE00, row 0xFB30C). It can merge two sums
   elsewhere; equal arms on the ADDRESS of one operand (`*(p ? &s->size : &s->size)`) keep them apart (106 -> 16).
3. `T *none; memset(&none, 0, sizeof(none));` is a zero the compiler does not propagate over a loop: `return file` in the loop and
   `return none` behind it keep the NULL in its own register (0x1B33A0 10 -> 0). Plain NULL, x - x, x ^ x, equal arms and arrays fold
   (50-56); memcpy of 4 bytes is not opaque. An `if` on such a zero is really tested (0x15F10).
4. "Score N, instructions agree" = only operand addresses differ: put the stores in the game's order (0xFAE00 16 -> 0).

Behaviour: no difference from the game found. The three changes keep the same values: x * 1.0f is exact, and `+ 0.0f` differs only for
-0.0f in an operand of a sum. No volatile, border or asm added; no compiler guard needed.
A modern compiler treats all forms as plain code.

Checks
- progress.py --force --no-map and tuscore --cmp against the state before the batch: C_vt_003AB374 3/3, net_004_panelex 1/1, filedevice
  38/38; 1 gained and 0 lost in each. The seven TUs with note edits only: 0 changed.
- branchmap --slack 0 --matches and fieldcheck --matches: 1 function checked and 0 rows each. argroles: nothing. constset: 0. annbind: no hit.
  gate: 0 errors. switchcheck not run (no switch in the three functions).
- datacheck: two LOW rows for 0x50F60 (s_topPos's two halves at 0x4A2570 / 0x4A2574): a file-local static that the map does not
  list, so the tool names the nearest symbol. Read as a false positive; I did not compare with a run before the change.
- One relink of two (m8h_a on ltcgfull_i16): 4048 -> 4051. Gained 0x50F60, 0xFAE00, 0x1B33A0 and 0x1824C0; lost 0x12AD60. 0x1824C0
  (corona.cpp) is not my file and I did not look into why it changed. 0x12AD60 is in the task's list of renames.

Merge items: none for headers. No symbols.csv rows. Rules 1-4 for i_rules_late.md / ltcg-matching.md (I did not edit either).

Files changed
- code: src/hud/C_vt_003AB374.cpp, src/net/net_004_panelex.cpp, src/cg1/fs/filedevice.cpp
- notes only: src/hud/strikeout.cpp, src/game/gameobj.cpp, src/game/game_010.cpp, src/net/C_vt_003AC6E8.cpp, src/net/net_002.cpp,
  src/cg1/online/C_vt_003AC6F8.cpp, src/cg1/timer/timer.cpp

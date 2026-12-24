m9r (Opus escalation, wave i): rendering, score, HUD and game

va | before -> after | builds | note
0x33740 | 128 -> 0 MATCH | ~117, OVER THE LIMIT of 60 (falling 128, 91, 81, 64, 51, 22, 14, 6, 2, 0; the last ~30 for data order) | ghost loop, see rules 1-4
0x4B4D0 | 161 -> 159 | 30 | `at` formed before col.w. Volatile store of pip.x, then edge, pip.y, step: 137, not kept. Left: halfH * scale.y formed twice in the game
0x488A0 | 62 unchanged | 39 | all rows follow from one load (corners[2].x before k): 62-264
0x4A470 | 106 unchanged | 58 | uScale read volatile at n - 4: 90, not kept; ~35 prologue orders 122-229; equal arms on the tail stores 180-288
0x461C0 | 59 unchanged | 13 | `left` read right after `right` (128) has all 893 instructions, registers and slots of the game, only rows 1-6 off: the likelier source
0x55150 | 24 unchanged | 22 | 14 with n volatile; the reload of hx after the draw call never moves
0x56300 | 6 unchanged | 21 | reload order understood in part, rule 5
0x4A740 | 329 unchanged | 8 | m1b's set-up with both deltas scaled as vectors has the game's frame (432)
0x32020 | 95 unchanged | 12 | k through `* one`, volatile, equal arms 95-225
0x195DD0 | 246 unchanged | 11 | PlaceNear products, rules 111-112: 246-483
0x5DFD0 | 34 unchanged | 9 | pen.x step 293-296
0x54D90 8, 0x4FCA0 7 | unchanged | 0 | diffs read only
0x5CA10 73, 0x5B670 281, 0x48C00 326, 0xF31E0 1287, 0x4E960 8, 0x15F10 34: NOT ATTEMPTED

New rules
1. (0x33740, 53 -> 22) `mov ecx,CHANNEL; imul ecx,SCALE` in the game, `mov ecx,SCALE; imul ecx,CHANNEL` in ours, both in registers: `(r ? r : r) * scale`, the
   factor to be copied as its own condition. Other conditions (i, flicker, bits, a field) did nothing or were worse. Factors in memory: a volatile read.
2. (0x33740, 84 -> 51) A constant loaded early and stored late: volatile read of its pool object (g_k..) into a local at the place of the game's load. Then all other uses
   of that value in the function must read the same object plainly, else the harness counts one address as two ("score 6, instructions agree").
3. (0x33740, 14 -> 6) A BLOCK_BORDER that helped at first must be tested again without it: here it held the last row in place.
4. (0x33740, 71 -> 0) When the literals of a function become pool objects, an XMM pair elsewhere can flip; one `x * one` turns it back. The order of a colour chain
   (`v[3] = v[2] = v[1] = v[0] = c` stores v[0] first) flips the same pair: fix the data order first (datacheck ORDER), then choose `one`.
5. (0x56300) Reloads behind a call stand in the order real local, other variable, literals, opaque const objects. With 0.5f in a real local the order is the game's,
   but the local then has a slot of its own. The same question is open in 0x55150 and 0x54D90.

Merge items: none (no shared header touched).
Behaviour: no difference from the game found, no unset local read. 0x33740 now also stores the vertex colours in the game's order.
Forms: 0x33740 (score 0) has four volatile reads and one equal-arm ternary. Nothing needs a compiler guard.
Split corrections / symbols: none.

Checks: progress --force on the six TUs, tuscore --cmp 0 lost; fieldcheck, argroles, branchmap, datacheck: no rows for the changed functions; annbind clean.
Relink m9r_a (snapshot ltcgfull_i17, render_006 only): gained 0x33740, lost only the known flipper 0xB4B10.
Relink m9r_b (render_006 + C_vt_003AB368): the same (gained 0x33740, lost 0xB4B10); 0x4B4D0 is 153 there. So 0x33740 does not rest on the driver's alignment (rule 98).
Two other Link.Exe processes (7 MB each) were on the list just before m9r_b started; seconds later only mine was left.

Files changed
  code:  src/render/render_006.cpp, src/render/C_vt_003AB368.cpp (one statement moved, notes), harness/render/render_006.drv.cpp (uv table in front of the ghost table),
         harness/render/render_006.consts.nogl.cpp (g_k3A69C0)
  notes: src/render/render_023.cpp, src/hud/strikeout.cpp, src/score/score.cpp, src/game/game_010.cpp

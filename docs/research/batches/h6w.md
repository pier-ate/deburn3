h6w: front-end widgets, fourth pass (Opus)   [complete]

3 new harness MATCHes, 7 improved, 0 lost (progress.py --force --no-map + tuscore.py --cmp on all 13 touched TUs, no DRIFT).
42 assigned: 16 worked on, 5 only read, 21 not reached.

va | size | status (old -> new score) | attempts | note
0xCD350 | 129 insns | MATCH (8 -> 0) | 1 | AB580. Harness only: &g_textBank escaped (source already matched in the whole-program link)
0xCB5F0 | 235 insns | MATCH (31 -> 0) | 4 | AB5C0. Harness only: the real SetText body (src/frontend/render/render_004.cpp) linked
0xC2FC0 | 154 insns | MATCH (6 -> 0) | ~25 + permuter 96 s | AB4B8. m_label[slot] at each use instead of a pointer local
0xD3060 | 307 insns | NONMATCHING (114 -> 26) | ~55 + permuter 360 s | AB5C8. Driver escapes g_font / g_hudFontTextDraw (100); one walking pointer for all columns (73); position = sum of two CVec2 temporaries (26). Left: lea ebx one row early, XMM role of the y sum
0xECB60 | 201 insns | NONMATCHING (45 -> 8) | ~70 + permuter 360 s | widgets_007. Left: only `push esi`, earlier in the game
0xCA8F0 | - | NONMATCHING (57 -> 16) | ~60 | AB4C0. &g_752D80 escaped (30), HelpDropArrow helper (16). Left: 32.0 loaded before size.y/pos, load order at 0xCABDB
0xED280 | 165 insns | NONMATCHING (48 -> 28) | ~75 + permuter 174 s | widgets_007. Frame and stack slots now the game's; left: operand order of the two x products. REACHES 0 ONLY WITH DEAD CODE, not applied: see "For the coordinator"
0xE68F0 | 161 insns | NONMATCHING (45 -> 6; h4 whole-program link 0) | ~50 | AB500. Harness: g_fe_571A14 / g_fe_5719C8 no longer escaped
0xE6320 | 218 insns | NONMATCHING (81 -> 52; h4 whole-program link 8) | same | AB500, same harness change (0xE5570 209 -> 202 too)
0xC4690 | - | NONMATCHING (8) | permuter 600 s | AB480. icon size.x store one group late
0xC1BD0 | - | NONMATCHING (22) | 16 store orders, 26-58 | AB540
0xBCBA0 | - | NONMATCHING (16; 14 with the merge item below) | parameter-order sweep | AB4E0
0xBDD90 | - | NONMATCHING (38) | 29 forms, none better | AB4E0
0xB9620 | - | NONMATCHING (64) | 11 forms, none better | AB4F0
0xC9460 | - | NONMATCHING (63) | 15 forms, none better | AB490
0xDDCF0 | - | NONMATCHING (60) | 13 forms, 60 or 109 | AB4D0
0xE8BC0 53, 0xDAED0 51, 0xE2D80 52, 0xBEC10 33, 0xD0860 27 | read only, no forms tried | the baselines are unchanged (0xDAED0 already has ~55 recorded forms)
not attempted: 0xC4AC0 0xBE250 0xC7CF0 0xF1DB0 0xBAB00 0xD29C0 0xD2020 0xD5AD0 0xD2D50 0xEE490 0xE7640 0xE84E0 0xEB5E0
  0xEBE20 0xE0080 0xCE140 0xCD7F0 0xCE080 0xE3980 0xCC080 0xCCC90
  (escadd.py --each found no helpful single escape for AB480, AB490, AB540, AB4B8, AB558; its AB4E0 run timed out, so partial)

NEW RULES
1. A stale driver escape set hides a source that is already right. Compare with the newest whole-program snapshot first
   (dllcmp.py), then escadd.py --each, and drop suspect escapes TOGETHER: 0xE68F0 single drops gave 16 / 43, both gave 6.
   One added escape each: 0xCD350 8 -> 0, 0xCA8F0 57 -> 30; two for 0xD3060 114 -> 100.
2. No pointer local for an array member used in vector sums: `m_label[slot]->size + pad * 2.0f` (0xC2FC0 6 -> 0; with a local 41).
3. Loop over parallel arrays: which array the strength-reduced base register sits on follows an explicit walking pointer.
   `cell = &m_b[0]; for (..; cell++, row++)` (0xD3060 100 -> 73; `row++, cell++` 83; the pointer for m_b only 289).
4. `p = CVec2(k, k) + CVec2(x, y)` with the k expression written twice is not `CVec2(k + x, y + k)`: 73 -> 26 at 0xD3060
   (a named k 97, the operands swapped 59).
5. Per-iteration scalars belong inside the loop body even when they are loop-invariant; VC hoists them to the game's slots
   (0xECB60 45 -> 20, as in its matched neighbour 0xECE60).
6. esc667's scope rule again: one block per SetImage position (0xECB60 14 -> 11 rows' worth, 0xED280 slots).
7. A char buffer's exact size decides the frame: name[13] 28, name[12] 33, name[14] / [16] 52 (0xED280, before the last form).
8. Two scalars: read both globals first, scale / add in separate statements (0xCA8F0 18 -> 16).

FOR THE COORDINATOR
- 0xED280: `at = *pos + box->pivot * *size;` written three times gives 0 (build/permuter/frontend__widgets__widgets_007__0xed280/best.cpp);
  an unread `off = box->pivot * *size;` gives 6. Both are dead code, so src/ keeps the clean form at 28. Its matched twin
  0x1C4320 (render2d_005) already carries such a line (w2c). Accepting it here is your / the user's decision.
- 0xD3060's walking pointer indexes across member arrays (cell[-3] .. cell[15], named kA .. kG): it reads the neighbours
  m_a .. m_g relative to m_b. Correct for the layout, less readable than m_x[row] (53).

MERGE ITEMS (not applied)
- SetupIcon parameter order (anchor, pivot, size, kind, id, colour, flag): 0xBCBA0 16 -> 14, neutral for 0xD6320 and 0xF9410.
  Files: include/frontend/feicons.h:79, src/frontend/render/render_007.cpp:48, C_vt_003AB570.cpp:191, C_vt_003AB4E0.cpp:1109,
  harness render_007.drv, C_vt_003AB570.d6320.cpp.
- Lead: &g_thousandSep escaped in the AB500 driver gives 0xE7A70 20 -> 13, but the whole-program link has 20: a
  data_cppescape.csv candidate, not a harness fix.

BEHAVIOUR BUGS: none found.   SPLIT CORRECTIONS: none.   SYMBOLS ROWS: none.

CHANGED FILES
harness/frontend/widgets/C_vt_003AB500.drv.cpp
harness/frontend/widgets/C_vt_003AB580.setup.cpp
harness/frontend/widgets/C_vt_003AB5C0.drv.cpp
harness/frontend/widgets/C_vt_003AB4C0.drv.cpp
harness/frontend/widgets/C_vt_003AB5C8.drv.cpp
src/frontend/widgets/C_vt_003AB4B8.cpp
src/frontend/widgets/C_vt_003AB4C0.cpp
src/frontend/widgets/C_vt_003AB5C8.cpp
src/frontend/widgets/widgets_007.cpp
annotations only:
src/frontend/widgets/C_vt_003AB580.cpp
src/frontend/widgets/C_vt_003AB5C0.cpp
src/frontend/widgets/C_vt_003AB500.cpp
src/frontend/widgets/C_vt_003AB4E0.cpp
src/frontend/widgets/C_vt_003AB490.cpp
src/frontend/widgets/C_vt_003AB4F0.cpp
src/frontend/widgets/C_vt_003AB540.cpp
src/frontend/widgets/C_vt_003AB480.cpp
src/frontend/widgets/C_vt_003AB4D0.cpp

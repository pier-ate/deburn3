h5w: front-end widgets, third pass (Opus)

Result: 2 new MATCH, 7 improved or prepared, 2 tried without gain, 2 read only; no MATCH lost in the changed TUs.
Evidence: progress.py --force --no-map on each of the 9 changed TUs, then tuscore.py --cmp against baselines taken
before the first edit. Harness results only; no whole-program link was run.

"with order" = score in a scratch copy with the coordinator's SetPromptText order
(font, pos, pivot, colour, a, b, c, height, text, d, maxWidth). THREE FUNCTIONS WERE WRITTEN FOR THAT ORDER:
0xC3E90 is worse than before in the current tree until it is applied.

va | insns | status (old -> new score in the current tree; with order) | attempts | note
0xC0230 | 312 | MATCH (71 -> 0) | ~25 | carstats. Axle points as CVec2 locals filled x, x, y, y (47); AtanDeg(v.y / v.x) beside k = 1 / v.x (11); +0x48 zeroed before y (0)
0xBC4F0 | 325 | MATCH (96 -> 0) | ~25 | AB508. if / else with the call in both arms (39); CVec2(2, 2) / size (31); pivot member without a pointer local (0)
0xC3E90 | -   | NONMATCHING (39 -> 57; with order 0 = MATCH) | ~105 | AB518. Both prompt vectors as argument temporaries
0xC4690 | -   | NONMATCHING (99 -> 47; with order 8) | ~155 | AB480. Left: icon size.x store one group late
0xCD350 | -   | NONMATCHING (68 -> 33; with order 8) | ~40 | AB580. Bar through SetSplitBar; left: two u / v zero stores two instructions early
0xC2FC0 | -   | NONMATCHING (45 -> 6) | ~55 | AB4B8. Left: one load order in the size.x sum; not permuted
0xCB5F0 | -   | NONMATCHING (62 -> 31; unchanged with the SetText order, 8 forms 31-123) | ~55 | AB5C0. Part of the gain (33 -> 31) is the removed stand-in pin, see below
0xC1BD0 | -   | NONMATCHING (38 -> 22) | ~190 | AB540
0xCA8F0 | 285 | NONMATCHING (98 -> 57) | ~55 | AB4C0. Left: pure register rotation in the pulse loop, two late 32.0 loads
0xEE490 | -   | NONMATCHING (52, unchanged) | 14 | AB548. Free-list address residue, known class
0xD2D50 | 260 | NONMATCHING (63, unchanged) | 17 | AB5C8. Order and grouping of d - a - b - c, statement forms: all 63; returns per arm 316
0xE6320 | -   | NONMATCHING (81, unchanged) | 2 | AB500. The order (81) and temporaries with it (81) move nothing
0xC5670, 0xBEC10, 0xB9620, 0xF1DB0 | - | read only, no builds | 0 |
Not attempted (budget): 0xC4AC0, 0xBCBA0, 0xBDD90, 0xBE250, 0xD3060, 0xC9460, 0xC7CF0, 0xBAB00, 0xD29C0, 0xD0860,
0xD2020, 0xD5AD0, and the leftovers other than 0xE6320.

Rules
1. A prompt call under the new SetPromptText order wants BOTH vectors as argument temporaries, TempVec2(CVec2(..)),
   and the string base or element pointer read into a local before the call. 0xC3E90 32 -> 0, 0xC4690 32 -> 8. A named
   pivot keeps 32 in both; the string read written in the call gives 62-63. Not general: 0xE6320 is unmoved.
2. `*x ? x : "literal"` as an argument loads the pointer after the branch; the game with the count pushed before the
   jump in both arms is an if / else with the call written twice and merged (0xBC4F0 96 -> 39).
3. A member written then passed by address: no pointer local. `CVec2 *p = &m; *p = v;` moves the lea in front of the
   stores (0xBC4F0 31 -> 0). The opposite holds for a sprite's size after pos: a named CVec2 pointer splits the
   copy (0xC4690 64 -> 57, 0xCD350 20 -> 8). Test both.
4. `1 / v.x` kept for later and `v.y / v.x` in the call: write the division, not k * v.y (0xC0230 47 -> 11). VC forms
   the reciprocal product itself and the schedule differs.
5. Scalars the game homes in 8-byte slots are x / y of CVec2 locals (0xC0230 71 -> 47, 0xC2FC0 12 -> 6).
6. One slot used by several blocks and an inlined helper = one function-scope variable; pass it to the helper by
   reference (0xCA8F0 98 -> 83). Same for a reused colour (0xCB5F0 62 -> 48; both colours needed, one alone 70).
7. A bar block written out by hand: use the inlined SetSplitBar(spr, anchor, pivot, size, colour) (0xC4690; 0xCD350
   45 -> 20 with order). Passing size by reference to the member matters: a CVec2 copy gives 163.
8. `cell[i * 2 + k]` instead of `[i][k]` moves the strength-reduced base to the second column (0xC1BD0 38 -> 26).
9. A global vector used in a sum: by reference, not through a local copy (0xC2FC0 45 -> 28).

Harness change
harness/frontend/widgets/C_vt_003AB5C0.drv.cpp: CONV_STACK(pos) removed from the SetText stand-in; the src body has no
such pin. It moved only 0xCB5F0 (33 -> 31).

Merge items: the SetPromptText order (coordinator). After it, re-score 0xC3E90, 0xC4690, 0xCD350.
Behaviour bugs: none found.
Split corrections: none. symbols.csv rows: none.

Changed files
src/frontend/widgets/C_vt_003AB480.cpp
src/frontend/widgets/C_vt_003AB4B8.cpp
src/frontend/widgets/C_vt_003AB4C0.cpp
src/frontend/widgets/C_vt_003AB508.cpp
src/frontend/widgets/C_vt_003AB518.cpp
src/frontend/widgets/C_vt_003AB540.cpp
src/frontend/widgets/C_vt_003AB580.cpp
src/frontend/widgets/C_vt_003AB5C0.cpp
src/frontend/widgets/carstats.cpp
harness/frontend/widgets/C_vt_003AB5C0.drv.cpp

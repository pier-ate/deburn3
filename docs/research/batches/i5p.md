i5p (Opus): large HUD, physics, game, camera drafts (after i4p). STATUS: complete.
No new MATCH, 7 functions improved, 0 lost in the harness. 0x57FA0 is solved but needs a shared-header change (merge item 1).

va | size | status (harness old -> new) | attempts | note
0x15F5E0 | 626 insns | NONMATCHING 440 -> 148 (link 446 -> 154) | ~2,160 | see the annotation: one matrix for eye and pose in mode 1, both node indices read before the first search, named roll, GetZ
0x5AC20 | 610 insns | NONMATCHING 113 -> 79 (link the same) | ~3,770 | `const CVec2 &h = spr->size * 0.5f;` alone gives all of it; the rest is stack slots
0x1C59A0 | 273 insns | NONMATCHING 147 -> 126 (link 149 -> 128) | ~3,000 | MinXY, products by value, a pointer for the uvs; frame still 0x10 small
0x131F60 | 556 insns | NONMATCHING 200 -> 181 (link 208 -> 189) | ~1,950 | the poses as an array of matrices, the barbs scaled in place
0x58F80 | - | NONMATCHING 517 -> 496 (link the same) | ~45 | HudNCpy(src, dst, size); found by i4v's parameter-order sweep
0x5B670 | 730 insns | NONMATCHING 437 -> 420 (link the same) | ~1,820 | edge vector, inv before wh, products and sums by value
0x57FA0 | 239 insns | NONMATCHING 159 -> 150 (link the same); 0 with Alloc declared (layer, parent) | ~3,100 | MERGE ITEM 1. The 71..75 forms are false (ret 0x14 or frame 0x38), do not use them
0x5CA10 | - | NONMATCHING 136, unchanged | ~2,240 | accumulated dot products and in-place products: nothing
0x12D640 | 787 insns | NONMATCHING 257, unchanged | ~900 | pose-pair, swing and rotation helpers; the climber's best is also 257 in the real score
0x55150 | 153 insns | NONMATCHING 67, unchanged | ~1,100 | the climber's best scores 95 in the real score, not applied
0x5C380 | - | NONMATCHING 124, unchanged | 15 | porder (90 s) and const references for halfBlack / e2: nothing
0x57040 | - | NONMATCHING 304, unchanged | porder 90 s | parameter orders only. Link 429 -> 288 by itself with the edited hud_012
0x5DFD0 | - | NONMATCHING 34, unchanged | porder 21 s | parameter orders only
0x15C130 | - | NONMATCHING 210, unchanged | ~1,520 | turn / sign / switch toggle / pose pointer forms
0x54700 | 262 insns | NONMATCHING 13, unchanged | read only | row's slot; i3p already tried ~650 forms
0x15BD10, 0x1634A0 | - | read only | - | 0x15BD10: 20 in the harness, 0 in the link; ptrescape reports nothing for it
0x1C3020 | - | dropped, the coordinator was editing render2d_005.cpp
Not attempted: 0x12E4D0, 0x12B390 (and its 508 in the link), 0x4E450, 0x50A70, 0x130C80, 0x5FD30, 0x50F60, and the ptrescape leads.

RULES (candidates for RULES.md / ltcg-matching.md)
1. `const T &h = expr;` in place of `T h = expr;` for a vector used by the next inlined products can swap an XMM pair (0x5AC20 113 -> 79, 0x15F5E0's `rel`).
2. A named scalar passed to a by-value matrix call (`float roll = ..; rot = Rotation(axis, roll);`) gives that call's result a slot of its own.
   With the expression written in the argument the result shares an earlier slot (0x15F5E0: frame 0x1F4 -> 0x234, the game's).
3. A matrix that is only partly filled and then receives a function's result is one variable: `look.row[3] = eye; .. look = CamLookAt(&look, ..)`
   (0x15F5E0; the matching 0x15DCB0 does the same). The sign: the eye's slot is row 3 of the result's slot.
4. Two locals initialised from one member before a call (`unsigned short nA = m_18, nB = m_18;`) show as one load stored twice (0x15F97D).
5. An inlined helper's __asm that reads its float parameters directly gives each parameter a slot, so one constant passed twice is stored twice (0x1C59A0).
6. An inlined length loop whose pointer copy comes after the first test: `if (*buf) { c = buf; do {..} while (*c); }` (0x581F1; `while (*c)` puts it before).
7. TU-local forceinline helpers have a parameter order too (HudNCpy): sweep them like out-of-line callees.
8. A climber's fast score is not the tuscore score: 0x55150 fell in the climber and rose 67 -> 95 in truth, 0x57FA0's 71 has the wrong `ret`.
   Before applying a best form check the true score, the frame size and the `ret`.
9. Scores of neighbours can move with an unrelated edit in the TU: `Get(s) * a.x` in 0x5B670 cost 0x5C380 3 points; `wh * amp` costs nothing.

MERGE ITEMS
1. CFeTexDict::Alloc 0x1C6850 (include/frontend/feheap.h). With AllocNode(int layer, int parent) out of line plus
   `__forceinline CFeSpriteDef *Alloc(int parent, int layer) { return AllocNode(layer, parent); }` and
   `e->m_00 = (int)dict->AllocNode(e->layer, (int)e->sprite);` in ShowBarEntry (src/hud/hud_012.cpp), 0x57FA0 scores 0 and 0x585B0 keeps its 0.
   Checked in the hud_012 harness only (scratch copies of the header and of harness/hud/hud_012.standins.cpp: build/agent_i5p/n7.py, variant w).
   esc621 measured the same recipe on the tree of 2026-11-07: 0x1C6850 gained; 0xEE710 (11) and 0xE3F20 (4) lost after 13 call sites went direct.
   So: +2 (0x1C6850, 0x57FA0), 0x59D20 18 -> 13 (i3p), against those two, unless today's rules (i4w's folded null test) recover them.
   It touches about 37 definitions, so it needs one owner. Not tried tree-wide here.
2. 0x15F5E0's last large block: the game reads m_1C / m_18 / m_08 again after mode 0's last BlendKeys (0x15FB4B), ours keeps them. Exposing the
   result vector, an array of two, or a struct changes nothing; a volatile read of m_1C gives 142 (not applied).

SPLIT CORRECTIONS: none. SYMBOLS ROWS: none.
BEHAVIOUR BUGS: none found. constset, argroles and switchcheck give no row for the seven functions, except a weak ARMS? on 0x57FA0 (same case groups).

CHECKS
- progress --force + tuscore --cmp on the 6 changed TUs: 0 lost. camera/cameratuning 40/43, cg1/render2d/render2d_006 32/35, game/game_010 2/8,
  hud/hud_012 6/8, hud/hud_013 3/4, physics/physics_003 3/4.
- The 18 other TUs whose harness includes one of these sources: 14 compared with build/coord/base_i, 0 lost. For ai/C_vt_003A9398, camera/C_vt_003A93BC,
  C_vt_003ABE54 and C_vt_003AC0C0 there is no baseline; all their functions score 0.
- Relinks on build/ltcgfull_i3 (3,838): the null relink loses 0x3D690 and 0x103F50 (3,836). With the 6 TUs: 3,834, gained 0, also lost 0xB4B10 and 0x186030.
  Neither function is in a TU I changed. Both are recorded as moving with link order (h18d, i4o, i3s, i5w); 0x186030 is one swapped pair of constant
  loads (score 6, diff read). I did not read 0xB4B10's diff.
  cameratuning alone and render2d_006 alone lose only the null relink's two, so the pair comes from game_010, hud_012, hud_013 or physics_003
  (or their combination; not separated further). h18d saw 0xB4B10 lost with game_010 + hud_012 + screens_017 too.
  The combined relink is kept in build/relink/i5p_all.
- storec --sites on the seven functions: 0 rows. gate.py was not run.
- annbind: clean. No file outside my folders changed; no shared header changed.

FILES CHANGED: src/camera/cameratuning.cpp, src/cg1/render2d/render2d_006.cpp, src/game/game_010.cpp, src/hud/hud_012.cpp, src/hud/hud_013.cpp,
src/physics/physics_003.cpp

UNSAFE FORMS: 0x57FA0 passes `&CVec2(..)` temporaries to SetPromptText (alive until the call returns; 0x58F80 already does it). MinXY (0x1C59A0) is inline asm with
a C #else. 0x15F5E0 hands CamLookAt a matrix with rows 0-2 unset, as before: only row 3 is read.

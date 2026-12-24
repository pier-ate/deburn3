m4b (Opus): free function against member (return slot search), rendering, scoring.
Worktree D:/Projects/b3-alloc (branch wave-i-alloc). STATUS: complete.
2 new MATCH (harness, and gained in a relink), 3 near misses lower, 0 MATCH lost in the harness.

va | name, file | status | forms | note
Forms = entries in the spec files build/agent_m4b/<letter><n>.py (count.py), base not counted.
0x367C0 | DrawLightTrails, render_006.cpp | MATCH (12 -> 0) | 32 | one interval counter k for both pools; plain C++
0x192EA0 | CB3Score::Prepare, score.cpp | MATCH (7 -> 0) | 20 | `found` read through a MATCH_VOLATILE lvalue at its last use (commented)
0xF9CE0 | DrawFeTextSprite, render_010.cpp | NONMATCHING 262 -> 198 | 34 | two operands through const references
0x48C00 | BoostFlameEdge, C_vt_003AB368.cpp | NONMATCHING 456 -> 326 | 49 | reference + two statement splits (tuscore's saved base said 462)
0x195DD0 | DetectNormalNearMiss, score.cpp | NONMATCHING 329 -> 306 | 43 | centre through a const reference
0x1935F0 | ScoreUpdate | NONMATCHING 3 | 19 | 3-78; m4v had 34 more
0xF2010 | InitFeGlyphUvs | NONMATCHING 6 | 39 | 6 or 12-130
0x194A80 | DetectNonSlamTakedowns | NONMATCHING 8 | 50 | [ecx+edi] and one moved load; m4v's guard in front of the loop costs here (65-69)
0x198E60 | score.cpp | NONMATCHING 9 | 12 | 31-78
0x4D310 | MessagesUpdate | NONMATCHING 16 | 39 | 16-146
0x33130 | FlushFlareA | NONMATCHING 19 | 58 | at the limit
0x2EF90 | InitBlurEffects | NONMATCHING 22 | 19 | 22-43
0x34130 | CStreak::DrawList | NONMATCHING 42 | 25 | 42-628
0x461C0 | DrawScreenBlur | NONMATCHING 59 | 34 | `left` right after `right`: the game's registers and slots, another schedule, 128
0x488A0 | BoostFlameFrame | NONMATCHING 62 | 26 | 62-184
0x2F650 | RenderLoadingFrame | NONMATCHING 74 | 18 | 74-902
0x32020 | BuildEffectDome | NONMATCHING 95 | 12 | 95-130
0x4A470 | BoostFlameSide3 | NONMATCHING 106 | 15 | 106-228
0x4B4D0 | DrawBoostGlow | NONMATCHING 161 | 12 | 161-515
0x4A740 | BoostFlameDrawA | NONMATCHING 329 | 9 | 329-432; only a first look
Every one of these has a short m4b note in its annotation.

PART 1: rule 54 as a search (build/agent_m4b/ret.py, retw.py; retw.txt has every site)
706 paired sites of 69 struct-returning callees on wave-i's harness builds (74 rows came from stale builds).
callee | game order | ours | agree / disagree | unmatched caller
0x458C0 | eax, ecx | ecx, eax | 0 / 1 | 0x459C0 106: already fixed by m3b as a member (gained in my relink 2)
0x163440 BlendKeys | eax at another place | - | 4 / 1 | 0x15F5E0: one site only, so scheduling; m2p tried 5 orders
No other struct-returning callee disagrees, so there is no further candidate for the free-to-member change.
0x173CB0 (caller 0x176290) is no member case: four stack arguments, void, order agrees; its rows are a CVec4 copy's register rotation.
0x10B210 (0x10AC20) and 0x13E50 (0x15C130) agree now.
Without a returned struct I know no sign: `this` and a free function's first argument are both set up last (reasoned, not tested).
The non-struct callees that disagree are those m2p lists. perm.txt has callers whose set-up instructions are the same in another order:
0x1AF980 / 0x1AFC90 (SlabClip), 0x176AF0, 0x149DB0, 0x97520, 0xBCBA0, 0xCBE40, 0x122830.

DrawModelAtLod 0x303D0 (coordinator's question): NO FIX FOUND; behaves like a tie that flips between links.
- Harness 0, i14 0, i15 2, my two relinks 2. The two rows are independent reloads of the function's own spilled locals after the call
  to CMatrix::operator* 0x116E0, which scores 0 in both links.
- The only change I found inside its own object between i14 and i15: game/input.h gained g_k384148 and g_k384150. Tested in relink 2 with
  a copy of the header without them (the object no longer names them): still 2. So that is not the cause by itself. About 60 other objects
  changed too and were not reverted; which of them moves it is not known. No source change recommended.

RULES (for ltcg-matching.md; wording limited to what was seen)
1. A named const reference to a struct local (or member), used as an operand of an inlined struct operator / helper
   (`const CVec2 &br = b; nb = br * CVec2(1, -1);`), can move the whole function a long way: 0xF9CE0 262 -> 204, with a second one 198;
   0x195DD0 329 -> 306 (centre is then read from memory, as in the game). Which operand matters in 0xF9CE0 and 0x195DD0 (others change
   nothing or cost). In 0x48C00 it is closer to a flip: references on seven different operands give the same few scores (327, 337, 405,
   415), so there try two or three and stop. No gain in 0x4B4D0, 0x488A0, 0x34130, 0x4A740, 0x32020. Score neighbours: alone it cost 0x4AE40.
2. (one function) One loop counter declared once and shared by two sibling loops swaps the slots of OTHER equally used scalars (0x367C0; see 12, 47).
3. (one function) A scratch register swap at the last read of a local that is in memory anyway: a volatile lvalue read at that use only (0x192EA0).
   The equal-arm ternaries there gave 28-46, volatile on the pointers 9-16.

RELINKS (2 of 2, on ltcgfull_i15)
m4b_rb: gained 0x367C0. m4b_rb2 (render_006, score.cpp, render_022, scratch radialblur): gained 0x367C0, 0x192EA0, 0x459C0 (m3b's), 0x5F4A0
(flips); lost 0x5FD30 (flips, on your list). 0x458C0 `lost` in the first was only the old render_022 object; with the new one it is there.
The totals (4056, 4059) count the scratch radialblur twice. No null relink was run.
NOT link-checked: the three near-miss changes (0x195DD0, 0x48C00, 0xF9CE0) were made after or outside relink 2.

BEHAVIOUR: no difference found. branchmap --slack 0: only 0x195DD0 has rows, three jumps to `return false`, whose block ours emits twice.
constset: none. switchcheck: 3 dispatches the same. argroles: none in the 5 changed functions. fieldcheck: 0xF9CE0 g_feBoxPts +0x10 / +0x14
is store order (each slot gets the same value); 0x48C00 names g_bf4A0 for our file-static kRandScale (tool misnaming).

CHECKS: progress.py --force + tuscore --cmp on all 9 changed files: 2 gained, 3 better, 0 lost, nothing worse. gate.py m4b 0 errors, 0 warnings.
annbind: exit 0, no rows.

UNSAFE FORMS: one, MATCH_VOLATILE in 0x192EA0 (defined C++, reaches 0).
SPLIT CORRECTIONS / SYMBOLS: none. MERGE ITEMS: none in shared headers; rules 1-3 for the docs. sparks.cpp not touched.
FILES (all under src/): code: render/render_006.cpp, render/C_vt_003AB368.cpp, frontend/render/render_010.cpp, score/score.cpp;
notes only: frontend/render/render_001.cpp, render/render_004.cpp, render/render_007.cpp, render/render_023.cpp, render/radialblur.cpp

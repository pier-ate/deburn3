j1p (Opus): vehicles, HUD, physics, camera by reading
STATUS: done. 2 new harness MATCHes, both also in the link; 2 improved; 15 functions worked with builds; 0 lost.

va | size (insns) | result | attempts | note
0x4EF50 | 57 | MATCH (was 16) | 29 builds | CB3HUDCrashCombo::UpdateTransition: position as one vector sum. Link: MATCH
0x1C3020 | 166 | MATCH (was 43) | ~42 builds | Draw2DTextBoxOutlineA: offset per component, lineH before align. Link: MATCH
0x50A70 | 278 | NONMATCHING 23 -> 6 | ~450 forms | CLetterboxWidget::Rebuild; link 22 -> 6. Left: `clear` in slot +0x40, game +0x50
0x110420 | 449 | NONMATCHING 45 -> 39 | ~75 builds | ResetEntityTable; link 121 -> 115. Left: g_cueCounts[sec] kept across the inner loop
0x50F60 | 150 | NONMATCHING 17 (link 17) | 70 specs, part did not compile | whole-vector forms of the bars 64-118; the rule of 0x4EF50 does not carry over
0x5F0A0 | 257 | NONMATCHING 58 | ~150 | car test first without CONV_EXPOSE gives the game's frame and structure (119 / 113) but EBP / EDI swapped
0x1634A0 | 122 | NONMATCHING 60 | 14 | m_dist local / length helpers worse (78-179)
0x1B24A0 | 159 | NONMATCHING 46 | 27 | verts first 80-82
0x5DD40 | 149 | NONMATCHING 40 (link 40) | 76 | determinant / inverse / axis forms: 40 at best
0x1C2D90 | 164 | NONMATCHING 9 | ~85 | the rule of 0x1C3020 does not help: only the operand order of off.x is left
0x55150 | 157 | NONMATCHING 67 | 107 | half size, cosine, corner, origin forms: 67 at best
0x10FCE0 | 371 | NONMATCHING 89 | 42 | d2 = *s - *r with every dot form 118 or more
0x11ECF0 | 573 | NONMATCHING 46 | 22 of 36 built | the gap read before the record choice 86+; the +0x152A flag as plain a && b 121
0x5AC20 | 610 | NONMATCHING 79 | 45 | nine spellings of RotateBy per call: 79 or worse
0x1C2790 | 90 | NONMATCHING 19 | 32 | component forms of inverse size / origin: 19 at best

Not attempted (disassembly or diff read, nothing built): 0x4E450, 0x5DFD0, 0x15F10, 0x18D790, 0x130C80, 0x1C8510, 0x105BD0, 0x5FD30,
  0x11A810, 0x159240, 0x161DE0, 0x117520, 0x1C1060, 0x1AF980, 0x1AFC90, 0x5A010, 0x59D20, 0x4FCA0, 0x54700, 0x18C510, 0x56DB0, 0x4E960,
  0x1C1CB0, 0x1C6850, 0x12CEF0, 0x12C860, 0x1084E0, 0x110AF0 (their notes record long earlier searches; I had no new form for them)
Not attempted, diff skimmed only: 0x12A210, 0x12FEE0, 0x56300, 0x104E20, 0x19A10, 0x18CBC0, 0x159E80, 0x4F020, 0x54D90, 0x1AF280
Not opened: 0x57FA0, 0x11AEF0, 0x5CA10, 0x115130, 0x18F060
0x15BD10: 20 in the harness, 0 in the link (fullscore FULL-MATCH): a harness gap, do not tune the source.

New rules (each from the cases named, not proven beyond them)
1. A vector sum with a zero component is worth writing whole: `CVec2(t * 0, h * t) + base`, base.x = 0. VC folds the `+ 0`, but the form gives
   the zero XMM1 and t XMM2 as in the game (0x4EF50 16 -> 0). `p.x = t * 0 + base.x` by hand gives nothing (16). Reading of the cause: the
   folded add counts as a use of the zero; not checked further. No gain at 0x50F60.
2. `v = a * b` per component (`CVec2(a.x * b.x, a.y * b.y)`) can load a.x first where the operator loads b.x first (0x1C3020 43 -> 41); then the
   order of two independent locals (lineH before align) decides (-> 0). lineH first with the vector operator: 27.
   Both changes are needed. No effect at its near twin 0x1C2D90.
3. A stand-in with CONV_STACK on a pointer parameter (hud_prompt_standins.h) makes the caller's locals escape and hides the form of its colour
   variables: link the real SetPromptText body (0x50A70 23 -> 6 together with one `white` for both bars and `clear` in both arms).
4. A -1 store scheduled in front of the zero of following memsets is itself a memset(0xFF) of small ids (0x110420 45 -> 39).

Split corrections: none. Proposed config/symbols.csv rows: none.

Merge items
1. hud_prompt_standins.h is also used by hud/hud_005.standins.cpp and frontend/widgets/widgets_010.textpos.cpp: try the real game_010.cpp body there.
2. 0x15F10: h7d's item still stands: the store at 0x161D5 needs g_profile (0x44CFBC) and the record at 0x44CB20 as one object (g_profile is
   named in 51 files). The only other difference in the harness is the padding before one loop.
3. harness/hud/C_vt_003AB374.standins.cpp now includes src/game/game_010.cpp: re-run hud/C_vt_003AB374 after edits to that file.

Link effects (relink j1p_a on build/ltcgfull_i8, the four TUs replaced): 3906 -> 3910, 0 lost. Gained: 0x4EF50, 0x1C3020 (mine) and 0x214B0
  (app/discerror), 0xED6C0 (frontend/widgets/widgets_009), whose files I did not change: side effects of this link, cause not looked into, may
  not hold on another link. The current versions of the four files also carry other agents' landings since the snapshot.

Behaviour bugs: none found. Unsafe forms: none added.

Checks: progress --force --no-map + tuscore --cmp on the four TUs: 2 gained, 2 better, 0 lost. switchcheck 6 SAME, constset 0 rows, annbind and
  argroles run, no crossed arguments. storec --matches on the four changed functions: 0 rows in 4 checked.

Files changed
  src/vehicle/surfaces.cpp, src/hud/C_vt_003AB374.cpp, src/hud/C_vt_003AB32C.cpp, src/cg1/render2d/render2d_005.cpp,
  harness/hud/C_vt_003AB374.standins.cpp

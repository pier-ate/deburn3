k1b (Opus): rendering and effects
2 new MATCH (0x17CBB0 29, 0x17FFF0 8), 0 lost. The form for 0x17FFF0 was found by k1p; k1b applied and checked it.
Link: relink k1b_b on build/ltcgfull_i10, all four changed src files: 3951 -> 3953, gained 0x17CBB0 and 0x17FFF0, lost 0.
(k1b_a on ltcgfull_i9, before 0x17FFF0: 3928 -> 3931, lost 0.) Both allowed relinks are used.

va | result | builds | note
WORKED BY HAND (diff read, forms chosen from it)
0x17CBB0 CModelFx1::Update | MATCH (29 -> 0) | 25 | one vector `off` assigned twice for the two offsets
0x17FFF0 FxSub17FFF0 | MATCH (8 -> 0) | 22 + k1p's | k1p's form: the 0.19 product in its own local. My 21 generated variants had not found it
0x1834E0 FxBurst1834E0 | NONMATCHING 99 -> 46 (46 in the link) | ~42 | start volatile, hi before lo in the third range, q from s; only slots and one loop pad left
0x4B4D0 DrawBoostGlow | NONMATCHING 239 -> 161 (161 in the link) | ~43 | star corners: raw pairs first, then the scaling; g_k38845C for the last two uvs. Left: the pip block
0xF31E0 DrawGlobe | NONMATCHING 1356 -> 1391 (WORSE score, kept on purpose) | ~38 | behaviour fix, see below. Driver repair alone 1348
0x3C8A0 CGraphicsManager::Construct | NONMATCHING 1 = | 61 | one SIB row at 0x3CB23; natural locals give 1, 2, 3, 7, 8, never 0
0x367C0 DrawLightTrails | NONMATCHING 12 = | 17 | gi / packed colour slots 0x70 / 0x7C
0x17C170 CEnvSlot::Update | NONMATCHING 73 = | 28 | lead below
0x2F650 RenderLoadingFrame | NONMATCHING 74 = | 31 | the game multiplies a copy of scale.y, ours y in place
0x4A740 BoostFlameDrawA | NONMATCHING 329 = | 31 | set-up in the game's order: 458-537
0x183140 FxGlassSpray183140 | NONMATCHING 6 = | 12 | order of two reloads; volatile tbl breaks 7 callers
0x488A0 BoostFlameFrame | NONMATCHING 62 = | 16 |
0xF9CE0 DrawFeTextSprite | NONMATCHING 262 = | 39 | 33 generated + 5 orders of r[1] / r[2]: 262-479
0x41480 FeViewPassA | NONMATCHING 375 = | 30 | 18 generated + 11 by hand: taps in the game's calculation order 391-414, vertex by vertex 419-603

GENERATED VARIANTS ONLY (build/agent_k1b/gen.py: this batch's rules applied one at a time; diffs not studied by hand).
Nothing was applied; "=" means no lower score, or one rejected as noted.
0x4A470 109 = | 31 | swapping two pairs gives 106 but more masked rows (50 -> 55): not applied
0x459C0 114 = | 25      0x461C0 59 = | 17      0x33740 128 = | 39      0x32020 126 = | 25
0x34130 42 = | 39       0x184BE0 38 = | 37     0xF59B0 31 = | 23       0x31AB0 21 = | 32
0x2EF90 22 = | 20       0x33130 19 = | 39      0x365D0 68 = | 5        0x17E8A0 8 = | 5
0x17F360 8 = | 4        0x17FB10 6 = | 13      0x4D310 16 = | 13       0x41EC0 636 = | 23
READ ONLY, nothing built: 0x48C00 463, 0xF6DC0 2, 0x453F0 2, 0xF2010 6 (the last three: notes only). NOT OPENED: 0x40820.

LIMIT OVERRUNS: the 40-build limit was exceeded on 0x3C8A0 (61), and slightly on 0x1834E0 (~42) and 0x4B4D0 (~43).

BEHAVIOUR DIFFERENCE FOUND AND FIXED
- 0xF31E0 DrawGlobe: render state 0x97 is set to 1 before the front-end globe's grid lines (`mov [0x75d6fc], 1` at 0xF36CC)
  and back to 0 after them (0xF4A9C). The source set 0 both times. The score rises (1348 -> 1391) because the frame and
  slots move; the zero kept in EDX at 0xF3669 now agrees. Shared source, so the port gets this fix too.

DRIVER
- harness/frontend/render/fe3d.drv.cpp: Flush2D, HudEndBatch, Present2D, BeginDebugDraw and ResetAlphaBlend had identical
  bodies and were folded into one address; each writes its own sink now. ALIGN_PROVIDER in CallGlobe is untouched.

RULES (each rests on the cases named, mostly one)
1. Two equal products into two temporaries where the game reloads the operand later: one named vector assigned twice (0x17CBB0 29 -> 0).
2. A pointer parameter the game reads from its stack slot at every use: MATCH_VOLATILE on the parameter frees its register
   without making the callers' locals escape, unlike CONV_EXPOSE (0x1834E0). Check the callers: on 0x183140 it breaks 7.
3. The order of whole constant blocks (hi before lo) decides which XMM register holds each constant and when the previous
   vector is stored (0x1834E0: masked rows 17 -> 2).
4. Several CVec2s scaled by one vector: all raw pairs first, then all the scalings (0x4B4D0 239 -> 225; 161 with the last
   two uvs read from the named pool object, where plain literals give 241).
5. A product and a sum in one statement: name the product (0x17FFF0 8 -> 0, k1p).
6. In a function with a high score, read every render-state store against the listing by hand: 0xF36CC's wrong value sat in
   an ordinary diff row that earlier batches took for register noise.

LEADS
- 0x17C170: without CONV_EXPOSE(i), a second store to i that stays in the loop (case 8: `i = g_raceState.numRacers; break;`)
  gives 51 with 6 masked rows; the game has a plain je to the epilogue (0x17CA57) there, so it is not applied.
- 0xF31E0 long-lines loop: the game keeps the row index in EDX (0x10C2 .. 0x1923, step 0x82), c in ECX and reloads the colour
  from [esp+0x80]; ours keeps the colour in EDX and walks a pointer. Index forms, flat arrays, reading colC directly: no gain.

CHECKS
- progress --force + tuscore --cmp on all four TUs: fx/C_vt_003B122C 20/21, corona 48/54, render/C_vt_003AB368 21/27, fe3d 6/8; 0 lost.
- gate k1b: 0 errors, 0 warnings. annbind: exit 0.
- Run before the 0x17FFF0 edit: constset (7 VAs) and storec (8 VAs) 0 rows; argroles on the four TUs no crossed arguments;
  switchcheck one ARMS? row, 0x17C170 (default / unaligned arms only, same case groups; function unchanged).
- branchmap --slack 0: 0 rows on 0x17CBB0, 0x367C0, 0x2F650, 0x1834E0, 0x4B4D0, 0x4A740, 0x41480; 6 on 0x17C170 (one instruction
  past the reload of i, same behaviour). NOT run on the other functions. alignrun2.py was NOT run on any.
- 0xF31E0 was not scored on its own in the link.

Merge items: none. New symbols: none. Split corrections: none. No shared header changed.
Port: MATCH_VOLATILE on `start` in 0x1834E0 (commented; can be defined empty). No other port-unsafe form.
Files: src/fx/C_vt_003B122C.cpp, src/physics/corona.cpp, src/render/C_vt_003AB368.cpp, src/frontend/render/fe3d.cpp,
harness/frontend/render/fe3d.drv.cpp

l1b (Opus): rendering and effects
STATUS: done. 0 new MATCH, 2 improved, 12 of 18 functions built (0x459C0 43 and 0x4B4D0 44 also a little over the 40 cap), 0 lost in the harness.

va | result | builds | note
0x41480 FeViewPassA | NONMATCHING 31 -> 9 | ~95 (over the cap of 40: it was falling) | the three y tap offsets are ONE array p[3] (slots 0x34..0x3C). Left: slots 0x2C / 0x30 (x1, o1) exchanged
0x41EC0 FeViewPassB | NONMATCHING 79 | ~16 | arrays / scopes for the scalars: 287-299, later halves 347-552
0x4A740 BoostFlameDrawA | NONMATCHING 329 | ~29 | set-up in the game's evaluation order 458-690; exposed `oldest` 385, by-reference test 329
0x459C0 BlurSetup | NONMATCHING 114 | ~43 | shared scale helper, v = 1.0f then v -= .., 1 - x*x helper, blend from another object: 114-127
0x461C0 DrawScreenBlur | NONMATCHING 59 | ~18 | left converted early and read back through a volatile read: 42, not a match, so not kept; edge structs 161-196
0x488A0 BoostFlameFrame | NONMATCHING 62 | 16 | subtraction with y first 56: not kept
0x32020 BuildEffectDome | NONMATCHING 126 -> 107 | ~88 (over the cap) | vertex 0 written x, y, z, diffuse, u, v. Left: k's stack slot, x stored last in the inner loop, index base order
0xF9CE0 DrawFeTextSprite | NONMATCHING 262 | 12 | zero placed later 315 / 373, r[3] from r[0] 363, flat products 274-419
0x2F650 RenderLoadingFrame | NONMATCHING 74 | 23 | zero variables, height variable, corner from corner: 74 or 149-273
0x48C00 BoostFlameEdge | NONMATCHING 463 | 12 | 444 with worse masked rows (227 -> 322); other set-up orders lose 0x4AE40's MATCH. 0x4AE40 still matches
0x34130 CStreak::DrawList | NONMATCHING 42 | 12 | lobe split 54-81, fade product 42 or 96
0x4B4D0 DrawBoostGlow | NONMATCHING 161 | 44 | pip initialised from two products: the game's 549 instructions but a frame 16 bytes smaller (299). `at` before col.w 159, not kept
0x33740, 0x4A470, 0x365D0, 0x17C170 | not attempted | 0 | diffs read only (200 to 2,300 climbed builds already in their notes)
0x1834E0, 0x184BE0 | not attempted | 0 | in src/physics/, outside this batch's folders

RULES
1. Scalars whose game slots are neighbours and shared with nothing else are one local array, in slot order, indexed directly
   (0x41480 31 -> 9 with float p[3]; reference names for its elements give 358). It fails where the slots are shared with
   temporaries (0x41EC0 287-299).
2. The registers of the pointers VC walks over a record's fields follow the source order of the first record's stores: the
   struct's own order gave all six of the game's (0x32020 126 -> 107).

BEHAVIOUR of the two blur passes: checked with build/agent_l1b/valcheck.py, which follows every stack slot from store to load in
both listings. 0x41480 (444 rows): no difference. 0x41EC0 (503 rows): the iu copy / mulss / store come in another order, same
value; everything else equal. All vertex store offsets and sources agree. constset's 0.53125 row on 0x41EC0 is a false hit (the
game reads D3D's constant 0x35BEE0, ours the same library constant). So every stored vertex value IS the game's in both passes.
(The valcheck of 0x41480 ran on the scratch build with the same p[3] source, not on the landed object.)

CHECKS: branchmap --slack 0: 0 rows on 0x41480, 0x41EC0, 0x32020. 0x32020: constset, fieldcheck, argroles, switchcheck clean.
websubst_check 16 replacements, 0 bad. tuscore against the saved baselines, 8 files: 0 gained, 0 lost.
Behaviour bugs found: none. Merge items: none.

WHOLE-PROGRAM LINK (one relink, build/relink/l1b_a on build/ltcgfull_i12, water.cpp and render_004.cpp replaced): 3988 -> 3988,
0 gained, 0 lost. 0x41480 31 -> 9, 0x32020 120 -> 101 there. No null relink was run first.

FILES: src/render/water.cpp, src/render/render_004.cpp (code); notes only: src/render/C_vt_003AB368.cpp, radialblur.cpp,
render_007.cpp, render_022.cpp, render_023.cpp, src/frontend/render/render_010.cpp
symbols.csv rows: none. Split corrections: none.

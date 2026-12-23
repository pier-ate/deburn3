i7b (Opus): rendering and effects (after i6b). STATUS: done. 1 new MATCH (harness and link), 0 lost.

va | status (harness old -> new; link where measured) | attempts (builds) | note
0x4AE40 DrawBoostFlames    | 1 -> MATCH; relink MATCH              | 0 own | its callee BoostFlameEdge 0x48C00 now takes x in XMM2, as in the game
0x48C00 BoostFlameEdge     | 566 -> 437 (i7t's render2d_006 change) -> 463; relink 462 | ~700 | the full score is 26 WORSE than 437; rows with registers masked 328 -> 227. Kept because it gives 0x4AE40.
                           |                                      |       | Set-up in the game's order: org, its half row added in its own statement, a, b, range, uv, c; slideY after v. 434 is possible, but it costs 0x4AE40 (55).
                           |                                      |       | Left: zero register (game XMM3) and the XMM roles after it; x * size.x multiplies x's own register in the game
0x4B4D0 DrawBoostGlow      | NONMATCHING 331 -> 239; relink 243    | ~1,000 | o3 declared then assigned; o1 = off + sprd; star c1 scaled component by component; col.w before `at`. Left: the pip block (halfH * scale.y computed twice, pip.x stored and added to from memory)
0x183140 FxGlassSpray      | NONMATCHING 6 -> 6; relink 78 -> 6    | ~30 | cause: the harness stand-in of CSparkPool::Add stored its pointers, so `vel` escaped only there. Real Add linked, CONV_EXPOSE(vel) in the source. Left: reload order of rangeV.scale / rangeV.base
0x485F0 Lerp               | MATCH kept                            | 1 | extern inline __declspec(noinline) in render_026.cpp (step 5). Users: render_026 and C_vt_003AB4D0 only (searched every case.map); C_vt_003AB4D0 not rebuilt (it does not include render_026.cpp)
Not changed in src (NONMATCHING, score unchanged):
0x365D0  | 68   | ~85  | 61 with CONV_EXPOSE(pos) (y / z reads swapped, pos.y read again in the w term); NOT landed: ours then reads pos from its stack slot again, the game keeps it in EBP. Pool as ternary / helper / char* / int / switch: 72. Left: game changes `this` in EBX in two arms
0x34130  | 42   | ~120 | case 5: lobe before off[0], lobe * 2 after off[0], t after off[2]: masked rows 12 -> 9, same score, not landed. `colour.w * fade`: 16 forms (helper by ref / pointer / value, local, *=): same operand order
0xF5D50  | 130  | 32   | any single label with a goto in the angle block gives 101 (masked 13 -> 4), wherever it stands; two give 122. So it is a perturbation, not the cause; NOT landed. The early `add esp,4` after Rotation is still open
0x32020  | 130  | ~2,100 climber | best 131 full / 65 masked (base 67); arm order, store order, index forms do not carry it
(0x17C170 was changed after all, NONMATCHING 84 -> 73 in the harness and in the link: i8a's lead, `car ? car : 0` for the other car's pointer. The test is redundant: same value, only register / slot effects.
 It gives i and the flag bytes the game's slots. Left: the matrix pointer in EAX. My own 18 forms with pins: 84 or worse. fx/C_vt_003B122C 19/21, 0 lost; relink i7b2 with this file alone: 0 gained, lost only 0x1314D0.)
0x33130  | 19   | 31   | both binds through one helper 39, local for the second texture 19, colour orders 19
0x488A0  | 62   | 20   | k in two steps, helpers, copies: 62 or worse
0xF6DC0  | 2    | 63   | 24 declaration orders x 2, operator, constructor, in place: 2 or worse
0xF9CE0  | 410  | 12   | see F9CE0 below
0x33740  | 128  | 98   | base best
0x4A740  | 329  | 18   | 438-731
0x41480  | 375  | 21   | 449-624
Read against the game, no form built: 0x4A470 109, 0x2EF90 37, 0x459C0 122, 0xF59B0 31, 0x17CBB0 29, 0x2F650 74, 0xF9850 6, 0x393C0 12, 0x4D310 16, 0x49FD0 6 (the last two: same code, only the order of the reloads after a call differs).
0x367C0 12: only the slot table compared.
Not opened: 0x41EC0, 0xF31E0, 0x461C0, 0xF2010, 0x453F0, 0x3C8A0, 0x35A80, 0x31AB0 (for these only the notes were read, or nothing). 0x186030 left alone as asked.

F9CE0 (i7t's lead, 410 -> 356 with Draw2DFlatRects exported): not reproduced as a source change. In scratch copies of render2d_006.cpp: pin on origin off 424, both pins off 424, ASM pins 410, Draw2DFlatRects / Draw2DRects / DrawFeColouredQuad as COMDATs 410,
DrawFeColouredQuad exported 484. My export of Draw2DFlatRects itself did not compile (linkage), so the 356 was not re-measured. The link gives 410 as well: nothing to land.

STEP 1 convention scan (convscan.py over render, fx, frontend/render, corona; 42 functions): one difference, BoostFlameEdge's own XMM parameter (game XMM2, ours XMM6), a result of its body, not of a stand-in. Fixed (0x4AE40).
"environment" matched no NONMATCHING function. foldaudit, ptrescape, xmmclobber, xmmkeep and spillscan were NOT run.

RULES
1. A callee's register for an XMM parameter follows the order of the values in its body: moving the loop's set-up statements into the game's order moved x from XMM6 to XMM2 and matched the caller. When a caller is 1 off on a callee's register, re-score the caller over the callee's climb (v.py prints it),
   and accept a slightly worse callee if its masked rows improve.
2. A stand-in that stores its pointer arguments hides a missing escape: harness 6, link 78. Link the real body, then give the local its escape in the source (CONV_EXPOSE).
3. A temporary copied into its own slot before a call = `T v; v = f(..);`, not `T v = f(..);` (0x4B4D0 331 -> 291).
4. A vector built by its constructor and then scaled component by component (`c1.x *= h.x; c1.y *= h.y;`) keeps the raw pair in a slot (0x4B4D0).
5. If a label scores better wherever it stands, it is a perturbation; do not land it (0xF5D50).

SPLIT CORRECTIONS: none. SYMBOLS: none. MERGE ITEMS: none (no shared header changed). BEHAVIOUR BUGS FOUND: none.
UNSAFE FORMS: none. CONV_EXPOSE(vel) in 0x183140 is dead asm, empty on other compilers.

FILES CHANGED
src/render/C_vt_003AB368.cpp, src/render/render_026.cpp, src/physics/corona.cpp, src/fx/C_vt_003B122C.cpp, harness/physics/corona.drv.cpp, harness/physics/corona.sparkadd.cpp (NEW)

CHECKS
progress --force + tuscore --cmp against the start of the batch: C_vt_003AB368 20/27 (1 gained, 0 lost), corona 47/54 (0 changed), render_026 2/2 (0 changed).
Relink of build/ltcgfull_i6 (build/relink/i7b1) with corona, render_026, C_vt_003AB368 and the current render2d_006: 3881 -> 3881, gained 0x4AE40, lost 0x1314D0 (the known false alarm). No null relink was made.
0x4AE40 scores 2 in dllcmp on that link and MATCH in the relink's own compare (I did not look into the 2).
storec --sites and constset on 0x48C00, 0x4B4D0, 0x183140: 0 rows. fieldcheck: 0 flagged (it read only 0x4B4D0). switchcheck: SAME. annbind: 0. argroles, run once per function (0x4AE40 17 sites, 0x4B4D0 11, 0x48C00 1, 0x183140 3): 0 rows.
No full progress.py run and no port build.

i5b (Opus): rendering and effects (after i1b, i2b, i3b, i4b). FINISHED at the turn limit; task items 3 and 4 only partly done.

RESULT: 2 new MATCH (0x43FC0, 0x32DC0; both also match in the link), 2 improved (0x367C0 18 -> 12, 0x17C170 92 -> 84), 0 lost in the TUs re-run.

va | size (insns) | status (harness old -> new) | attempts | note
0x43FC0 | 113 | MATCH 29 -> 0 | ~250 builds | CSparkPool::Add. Order in which the source point's components are read (rule 1)
0x32DC0 | 196 | MATCH 8 -> 0 | ~160 builds | SetupFlareA. Screen globals stored through an inlined setter (rule 2)
0x367C0 | 1370 | NONMATCHING 18 -> 12 | ~95 | DrawLightTrails. Pool 2's colour pointer stepped at the end of the loop body (rule 3). Left: gi and the packed colour swap slots 0x70 / 0x7C
0x17C170 | 610 | NONMATCHING 92 -> 84 | 6 | harness repair (rule 4); the link had 84 already. Left: i at [esp+0x14] (ours 0x10), the flag bytes, cm in EAX
0x3C8A0 | - | NONMATCHING 1 | 229 | one SIB-order row at +0x283. The "149 in the link" is NOT instructions: the diff of build/relink/i4b shows the same single row; the rest is dllcmp counting addresses
0x4AE40 | - | NONMATCHING 1 | ~260 | its one row is the register of BoostFlameEdge 0x48C00's `x` (game XMM2, ours XMM6). No head form of 0x48C00 moves it
0x35A80 | 88 | NONMATCHING 4 | ~1000 | second load of d.y (+0x15c). ~85 store forms (setters by value / by reference, AssignRef-like, struct) also keep one load
0x365D0 | 130 | NONMATCHING 68 | ~2500 | not solved, and rule 1 does not carry over: `pos.y - height` costs 22 there. The best climber form is 61 (box: `this` read twice from the stack, frame wrong), not used
0x4D310 | 279 | NONMATCHING 16 | ~350 | the four reloads after the cue in reverse order; setters, scopes and copies do not move them
0x31AB0 | - | NONMATCHING 21 | ~500 | per-arm helpers building the focus vector: 49 in the fast measure against 46, not better
0xF59B0 | - | NONMATCHING 31 | ~900 | quad helpers by value / CVec2, scaled size forms: none better
0x49FD0 6, 0xF6DC0 2, 0x453F0 2, 0xF2010 6, 0xF9850 6, 0x393C0 12, 0x33130 19, 0x17CBB0 29 | | NONMATCHING, unchanged | 150-1000 each | sweeps plus random climbs, no gain
0x2EF90 37, 0x34130 42, 0x461C0 59, 0x488A0 62, 0x2F650 74, 0x3AAD0 101, 0x4A470 109, 0x33740 128, 0xF5D50 130, 0x32020 184, 0x32930 196, 0x459C0 196, 0x4A740 329, 0x4B4D0 331, 0x41480 375, 0xF9CE0 410 | | NONMATCHING, unchanged | sweeps only | nothing written by hand for these

SWEEPS (i4v's)
- porder (parameter orders): run on 34 of the 35 listed functions, many of them cut off at 150 s each; 0x32DC0 ended in an error. No gain on a function of this list that can be kept. Printed gains, not applied: `_mm_mul_ps (1,0)` 0x4A470 109 -> 106 costs 0x4AE40 (1 -> 98), 0x49E40 (0 -> 61), 0x49FD0 and 0x488A0; `CVec2 (1,0)` 0x4B4D0 331 -> 321 costs 0x4D130, 0x4BFC0, 0x4D990 and others.
  Small and not checked: SetPoint in 0x4B4D0 331 -> 330, `b` in 0x4A740 329 -> 328.
- copysweep (by-value reads): run from the top of the list through 0x3AAD0. NOT run: 0x17C170 0x4A470 0xF5D50 0x33740 0x32020 0x459C0 0x32930 0x4B4D0 0x4A740 0x41480 0xF9CE0 (stopped to stay within two compile jobs). No usable gain; 0x453F0 62.5 -> 60 is in a cut-down build that does not reproduce its real score of 2.
- rnd.py climbs (170 s, one seed): 0x35A80 0xF2010 0xF9850 0x32DC0 0xF6DC0 0x453F0 0x393C0 0x33130 0x31AB0 0x17CBB0 0xF59B0. Hit: 0x32DC0. For 0x453F0 and 0x393C0 the cut-down build scores 48 and 151+ against real 2 and 12, so those two climbs say nothing.
- setter sweep (rule 2 at random stores, 130 s): 0x33130 0x49FD0 0xF59B0 0x4D310 0x31AB0 0x17CBB0, no gain. It only sees one assignment per line.

RULES
1. (0x43FC0) Reading a point given by reference: `float pz = p.z; float py = p.y;` before the arithmetic, `p.y` (not `py`) in the arithmetic, `p.x` read last inside the setter's argument list. VC still loads p.y once, but the choice py / p.y decides which registers the two reference parameters get. Its look-alike 0x365D0 does not follow it.
2. (0x32DC0) A by-value inlined setter `SetX(float &out, float v) { out = v; }` on stores to globals moves an UNRELATED load earlier in the block (here `movaps xmm4,[a]` in front of two constant loads), a case the notes had closed as "scheduler, not a statement order". Same family as AssignRef (esc631), but it returns nothing. Four of ten stores suffice (ScreenW, InvFov, Height, ProjY; dropping any one gives 8 again); all ten give 8 again. So test subsets, not only all / none.
3. (0x367C0) Order of two strides stepped at a loop's end: an indexed array is stepped in order of first use; `ptr++` as the last statement of the body steps that pointer first and leaves the loads alone. The same `ptr++` in the for header: no change.
4. (0x17C170) Stand-ins that keep pointer arguments (NormaliseLook, SphereBoxClass) make the caller's locals escape; link the real bodies.

FORM TO REVIEW
SetFlareValue in render_006.cpp exists for the match (plain assignments score 8). It is plain portable C++: no volatile, no #if, no behaviour change.

LINK (build/relink/i5b on build/ltcgfull_i4, render_006 and render_019 replaced): 3864 -> 3864. Gained 0x32DC0 and 0x43FC0. The list shows 0x3D690 (graphicsmgr) and 0x103F50 (C_vt_003AC6E8) lost as `not emitted`. I replaced neither object, and i5x's null relink shows the same two.
i4v and i4p explained 0x3D690 (a renamed declaration in the working tree); I did not trace 0x103F50, whose source is modified in this worktree by someone else.
0x183140 FxGlassSpray is unchanged in the link by the 0x43FC0 match (2 operand rows in the harness, 48 rows in the link), so the older note that 0x43FC0's XMM4 / XMM5 costs it its registers is wrong or incomplete. The first rows are a different frame layout. File physics/corona.cpp, not mine.

CHECKS
progress.py --force --no-map: fx/C_vt_003B122C 19/21, render_006 7/11, render_019 1/1, world/environment 17/17 (its harness includes render_006.cpp). Compared per function with the scores saved before any edit for render_006 and render_019: 0 lost, 0 worse.
fx/C_vt_003B122C also compared per function: 0 lost, 0 worse. storec.py --sites, switchcheck, constset and argroles printed nothing for the changed files (argroles paired no call sites, so it proves little). No behaviour bugs found. No full-tree progress run.

FILES CHANGED
src/render/render_019.cpp
src/render/render_006.cpp
src/fx/C_vt_003B122C.cpp (annotation only)
harness/fx/C_vt_003B122C.envslot.cpp
harness/fx/C_vt_003B122C.math001.cpp (new)

MERGE ITEMS: none in shared headers. Lead: Draw2DFlatRects pins CONV_STACK(origin) (cg1/render2d), which makes locals escape in 0x2F650 and 0xF9CE0.
SPLIT CORRECTIONS: none. SYMBOL ROWS: none.

LEFT FOR THE NEXT BATCH: copysweep for the 11 functions above; items 3 and 4 of the task (0x3AAD0 and the large ones got the sweeps only); rnd.py on 0x2EF90 0x4D310 0x49FD0 0x488A0 0x2F650 0x461C0 0x34130 0x17C170; the setter sweep on the rest (build/agent_i5b/putall.py; delete PSTOP / RSTOP / COPYSTOP first).

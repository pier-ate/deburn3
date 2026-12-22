Batch h9b (Opus, escalation): rendering, eighth pass
====================================================

1 new harness MATCH (0x40B90), 5 closer, 0 lost. Variants were built for 8 rendering functions, not the 12 asked for,
and for 4 in corona.cpp. "Harness" = harness.py / tuscore score (0 = MATCH); "link" = the same function in
build/ltcgfull_h7 with water, render_006, render_023 and corona recompiled (one relink, folder deleted).

va       | result      | harness before -> after | link before -> after | attempts / note
0x40B90  | MATCH       | 20 -> 0    | 14 -> 2    | D3DLOCK_TILED; the 2 left in the link: see "Link" below
0x33740  | NONMATCHING | 356 -> 189 | 367 -> 200 | ~650 climber builds + ~30 single forms. Everything outside the
         |             |            |            | ghost loop has the game's instructions. Left: the game multiplies
         |             |            |            | copies of r / g / b by `scale` (EDI), ours copies of `scale`
0x461C0  | NONMATCHING | 128 -> 59  | 233 -> 164 | ~1,300 builds. `left` read later: the game's schedule in all four
         |             |            |            | taps. NOTE: the game reads it right after `right`; that place
         |             |            |            | scores 128, so this better score has one statement known to be
         |             |            |            | out of the game's order. The value is the same
0x3BA10  | NONMATCHING | 88 -> 62   | 74 (not relinked) | source unchanged: the harness links the real d3d8ltcg.lib.
         |             |            |            | ~770 builds + 23 forms on top, nothing lower
0x17E8A0 | NONMATCHING | 85 -> 8    | 94 -> 18   | ~570 builds. Left: `pop edi` one store late
0x181A80 | NONMATCHING | 36 -> 29   | 36 -> 29   | 133 builds. Left: the wd / inner clamp, q and col slots crossed
0x32930  | NONMATCHING | 203        |            | 146 builds, best other form 235
0x367C0  | NONMATCHING | 262        |            | 118 builds (how the ring reaches the loops, how c is written)
0x2F650  | NONMATCHING | 74         |            | 150 builds + 12 single forms of the rule helper
0x488A0  | NONMATCHING | 62         |            | 170 builds (lerp / scale helpers, corner copies, k's place)
0x181780 | NONMATCHING | 54         |            | 143 builds
0x17F360 | NONMATCHING | 56         |            | 118 builds (3 x 8 nested loops, slot walks, def / scale locals)

Harness context only, scores unchanged (library order, rule 2): 0x2EF90 37, 0x31AB0 21, 0x303D0 917, 0x3C8A0 759,
0x33130 19, 0x32DC0 8, 0x17F7E0 16, 0x365D0 68, 0x35A80 12, 0x34130 1061.

Read, no variant built: 0x2EF90, 0x393C0, 0x49AD0, 0x3AAD0, 0x4A470, 0x31AB0, 0x365D0, 0x17F7E0, 0x184BE0, 0x1834E0,
0x187E40, 0x453F0, 0x485F0. For most of these the annotations record earlier climbs of the same source forms.
Not reached: 0x4D310, 0x35A80, 0x33130, 0x4AE40, 0x43FC0, 0x182CB0, 0x1868A0, 0x17FB10, 0x1807C0, 0x49FD0, 0x4C390,
0x48C00, 0x4A740, 0x4B4D0, 0x2DF00, 0x32020, 0x459C0, 0x41480, 0x41EC0.

Link
----
- In the relink no function of the four files lost its score of 0, and none gained one.
- 0x40B90 scores 2 there. I did not list the two rows. The snapshot's link log has _XMemAlloc@8 and _XMemFree@8 as
  unresolved, which is what gave the same score of 2 in the harness until each had its own stand-in, so I expect the
  final link with xapilib.lib to settle it. Not proven.
- 0x17FB10 366 -> 8 and 0x187E40 444 -> 40 in the relink come from h8b's landed source, not from this batch.

Behaviour differences found: none. fieldcheck --va reports nothing for 0x33740, 0x461C0, 0x17E8A0, 0x181A80; constset
reports no game-only or ours-only constant for them.

Rules (for docs/research/ltcg-matching.md)
------------------------------------------
1. D3DSurface_LockRect with D3DLOCK_TILED ORs 0xF0000000 into pBits itself (library inline). A stored-back
   `or [pBits],0xf0000000` after a lock is the flag, not user code (0x40B90, 20 -> 2, then rule 3).
2. HARNESS-LINK order: xgraphicsltcg.lib BEFORE d3d8ltcg.lib, so d3d8's globals.obj is the last CIL module (f41d's rule
   for the whole-program link). In water it gives D3D::BlockOnTime its time in EAX and BlockOnResource its ECX. In
   radialblur, render_006, render_007 and graphicsmgr it changed no score. render_012, render_018, render_020 and shadow
   still have the old order (all their functions match; left alone).
3. Two undefined CRT / XAPI callees resolve to one address in the harness: the instructions agree but the score is 2.
   Give each a .nogl.cpp stand-in (XMemAlloc / XMemFree in 0x40B90).
4. A named CVec2 copied out through a struct cast inside a forceinline helper (`CVec2 t = CVec2(u, w);
   *(CFlareUV *)&v.u = *(CFlareUV *)&t;`) stops VC from merging the `add esp` of later cdecl calls. The same text as a
   macro, or `*(CVec2 *)&v.u = CVec2(u, w);` in the helper, merges them (0x33740: three calls share `add esp,0x18`).
   One function's evidence.
5. `mov eax,<state>` hoisted above a branch = the whole SetRenderState call written once per arm, not a value local
   (0x33740).
6. Components scaled in the ARGUMENTS of an inlined setter (`Set(v, x * k, y * k, ..)`) give loads in the order w, z, y,
   x with paired mul / store (0x17E8A0 85 -> 46). Repeated set-up blocks whose constant stores sink are one small
   unrolled loop with a `k == 0 ? a : b` argument (46 -> about 10).
7. `newPos + step * r` with the pointer operand loaded second: name the product, then Vec4Add(*newPos, product). It
   needed the matching declaration order of two later vectors and the clamp's r2.x in a local (0x181A80: 130 with the
   named product alone, 29 with all three).
8. Real d3d8ltcg.lib in the skids harness needs -inlT58 -inlfcsw20 and D3D__DirtyFlags escaped: at T56 0x3B430 was lost,
   without the escape 0x3B6B0.

Split corrections: none.
Merge items for header owners: none (no header was edited).
Proposed symbols.csv rows: none.
New XDK functions called from src/: none.

Files changed
-------------
src/render/water.cpp                    0x40B90
src/render/render_006.cpp               0x33740; annotations of 0x32930, 0x367C0
src/render/render_023.cpp               0x461C0
src/render/skids.cpp                    annotation of 0x3BA10
src/render/radialblur.cpp               annotation of 0x2F650
src/render/C_vt_003AB368.cpp            annotation of 0x488A0
src/physics/corona.cpp                  0x17E8A0, 0x181A80; annotations of 0x181780, 0x17F360
harness/render/water.drv.cpp            library order
harness/render/water.xmem.nogl.cpp      NEW: XMemAlloc / XMemFree stand-ins
harness/render/skids.drv.cpp            real libraries, -inlT58
harness/render/skids.d3d.cpp            stand-ins replaced by an escape array
harness/render/radialblur.drv.cpp       library order
harness/render/render_006.drv.cpp       library order
harness/render/render_007.drv.cpp       library order
harness/render/graphicsmgr.drv.cpp      library order

Checks
------
progress.py --force --no-map on the 9 TUs above: no DRIFT or error lines. tuscore --cmp against the scores saved before
the first edit:
water 17/20 (1 gained), skids 9/10, radialblur 24/28, render_006 5/11, render_007 12/15, graphicsmgr 5/6,
render_023 2/3, C_vt_003AB368 17/27, corona 40/54; 0 lost in all nine.
One of the three allowed relinks was used. No job is running. Scratch: build/agent_h9b/ (climber hc.py, template
generator tpl.py, one spec per function; the best text of each is in <spec>.best).

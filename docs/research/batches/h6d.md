h6d: 2D drawing library and menu screens (Opus escalation, 2026-12-23)

5 new MATCH, 0 lost; 4 improved; 1 more MATCH waits for a header change (merge item 1).

va | size | status (old -> new score) | forms built (about) | note
0x1C7430 | - | MATCH (83 -> 0) | 99 | Draw2DRects: one pointer per vertex + inlined Set(x, y); the global count read at every use
0x1C75C0 | - | MATCH (44 -> 0) | 43 | Draw2DFlatRects: same
0x1C81C0 | - | MATCH (10 -> 0) | 60 | Draw2DTriangles: the global tested before the flush, read into the local once after it
0x1C0BD0 | - | MATCH (47 -> 0) | 1,300 | UiItemDrawLeaf: `origin + corner * sc` in one expression, corner 0 indexed, corners 1..3 by a stepped pointer
0x87F40  | - | MATCH (25 -> 0) | 41 | back arm: four stores once, then PlayFeBackSound(); timer local before the flag local
0x1C3DB0 | - | NONMATCHING 88 in the tree, 0 with merge item 1 | 97 | SetupStyledText's parameter order + three source edits
0x1C59A0 | - | NONMATCHING 193 -> 157 | 1,050 | min against a CVec2 of ones, results in floats, ratio / mn declared then assigned
0x1C4FA0 | - | NONMATCHING 149 -> 115 | 1,000 | corner / uv first, Find then FeFindGlyphInt, `tl + ext`, n just before the loop
0x82010  | - | NONMATCHING 28 -> 17 | 700 | g_fe_56BD78 read at every use, no local
0x8C920  | - | NONMATCHING 85 -> 77 | 500 | screen pointer stored after flag / timer / phase, first count through the member
0x1C8510 | - | NONMATCHING 88 | 430 | 84 without CONV_ALIGN_NEED(): contradicts the game's aligned entry, not kept
0x828F0  | - | NONMATCHING 44 | 1,000 | 37 with two `volatile int` locals, not kept; plain ints 76 at best
0x1C3020 | - | NONMATCHING 57 | 200 | prologue orders: nothing better
0x1C23E0 | - | NONMATCHING 68 | 540 | prologue products: nothing better
0x1C8870 | - | NONMATCHING 121 | 1,800 | 123 at best
0x85F70  | - | NONMATCHING 17 | 120 | FeFaderBegin forms: 16 at best, not kept
0x1C0790 | - | already MATCH in progress.py | 0 | the brief's 12 is from a build without the driver's HARNESS-ORDER: drv-first
0x81320  | - | already MATCH in progress.py (5/5) | 0 | same: the brief's 20 is stale
0x759F0  | - | read only, no forms built |  | diff and part of the asm read
0x7F1E0  | - | read only, no forms built |  | layout of results 9-11 (h4l, f33a)
0x78DD0  | - | read only, no forms built |  | f4d's 8-byte frame question
not-attempted: 0x1C28E0, 0x1C1060, 0x1C2790, 0x1C2D90, 0x774B0, 0x73490
Not matching, so what "Left" lists in each annotation still stands. 0x7F1E0, 0x759F0, 0x78DD0 and the not-attempted ones have
no new annotation.

MERGE ITEMS (include/ headers, not applied)
1. SetupStyledText 0x1C1BF0 (include/frontend/feicons.h). 0x1C3DB0 88 -> MATCH in a scratch build of render2d_005:
   a. python tools/reorderargs.py SetupStyledText 10 0123467589 --apply     (`text` moves after `anchor`)
   b. in DrawFeCellTextXformA (src/cg1/render2d/render2d_005.cpp): remove `CONV_EXPOSE(scaled);`, declare `CFeSpriteDef spr;`
      right after `if (*cell->text == 0) return;`, and write `CVec2 off = *offset * *pivot;`
   (a) alone gives 71, (b) alone 102, so the tree keeps the old body. The reorder changes no other score in render2d_005 or
   vehicle_012 (the only TUs that name it). 0123467859 and 0123467895 give the same result.
2. Draw2DFlatRects 0x1C75C0 to (colour, origin, rects, count) (include/cg1/fenode.h):
   python tools/reorderargs.py Draw2DFlatRects 4 1203 --apply
   0x2F650 78 -> 74 (radialblur), 0xF9CE0 478 -> 475 (render_010), 0x18F060 803 -> 798 (vehicle_012); 0 lost in those TUs,
   render2d_005 and render2d_006.

PARAMETER-ORDER SWEEP (callers scored for each order)
The current order is the best for Draw2DTexturedStrip, Draw2DRects, Draw2DColouredVerts, SetupAnchoredRect, DrawFeColouredQuad,
DrawFeIcon, DrawFeIconAnchored and Draw2DStrip. Rejected: Draw2DTexturedStrip 02134 (0x4FCA0 122 -> 117, but its own MATCH
0x1C7710 becomes 11); Draw2DStrip 1203 / 1230 / 2013 (0x18F060 -4, but 0x1C0BD0 +6, 0xC7FF0 +6, 0xCF820 +2, measured before
0x1C0BD0 matched).

RULES (evidence: harness builds of the functions named)
1. A global used several times: read it at every use instead of through a local. 2D batch draws and g_2dBatchCount (0x1C75C0
   44 -> 13, 0x1C7430 83 -> 51, as the matched twin 0x1C7960); g_fe_56BD78 in 0x82010 (28 -> 17: XMM2/XMM3 fall into place).
2. One pointer local per vertex (v1 = v + 1, v2 = v + 2, v3 = v + 3) sets the base displacement of the strength-reduced second
   pointer; the built corners go through an inlined Set(float x, float y) (0x1C7430 51 -> 0, 0x1C75C0 13 -> 0).
3. A do-while's register rotation: test the global directly before the flush and load the local once after it (0x1C81C0 10 -> 0).
4. An array transformed element by element without a loop: element 0 indexed, the rest through a stepped pointer (0x1C0BD0: all
   indexed 47, all through the pointer 29, a loop 133 or more).
5. Stores shared by both arms of a sound helper: write them once before the helper, and vary the order of the LOCALS that feed
   them as well as the stores (0x87F40: esc627's shared-store forms gave 38 / 44; timer local first gives MATCH).
6. An old "parameter in the wrong callee-saved register" note can be a callee's stack parameter order (0x1C3DB0: pivot in EBX,
   taken for a local allocation problem by four batches).
Method: a hill climb over a hand-written source generator, about 1-3 builds/s in one process: build/agent_h6d/hc.py + fast.py, one
spec per function (a1..x3.py), q1.py reduces a result to the changes that matter.

BEHAVIOUR
0x1C81C0: the old `for` loop wrote no vertex for a triangle count of 0; the game's do-while writes one. The source now does too.
No wrong field, constant, sign or argument found in the others.
Not investigated: the harness prints `DATA? WRONG orig 0x752f60; ours g_rsValue+0x0` for 0x1C7710, 0x1C7C90, 0x1C7960, 0x1C7EC0.

CHECKS
progress.py --force --no-map on each changed TU: no DRIFT. progress.py on frontend/render, frontend/widgets, frontend/online,
frontend/screens, hud/, vehicle_012, radialblur (they link the real 2D bodies): no DRIFT, no ERROR. tuscore.py --cmp: 0 lost.
tuscore.py still prints 12 / 47 for 0x1C0790 / 0x1C0BD0: progress.py reports 8/8 for render2d_004; tuscore seems to read an older
build directory of that TU (not looked into).
No whole-program link was run.

SPLIT CORRECTIONS: none. SYMBOLS ROWS: none. New XDK functions called: none.

FILES CHANGED
src/cg1/render2d/render2d_004.cpp
src/cg1/render2d/render2d_005.cpp
src/cg1/render2d/render2d_006.cpp
src/cg1/render2d/movieplayer.cpp                 (annotation only)
src/frontend/screens/screens_021.cpp
src/frontend/screens/screens_026.cpp
src/frontend/screens/C_vt_003ABF1C.cpp
src/frontend/screens/C_vt_003ABFD4.cpp           (annotation only)
src/frontend/screens/C_vt_003ABEEC.cpp           (annotation only)

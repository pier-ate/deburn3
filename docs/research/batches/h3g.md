Batch h3g (Opus), wave h: continuation of h1g and h1k

va | size | status (old -> new score) | attempts | note
0x1659A0 | 316 insns | MATCH (18 -> 0) | about 150 | 0x1654F0 takes the entry LAST (18 -> 8); two guarded blocks written out twice + a local (8 -> 0)
0x164DB0 | 126 insns | MATCH (51 -> 0) | 58 | difference vectors in a CVec4 v[2] (51 -> 6), indexed loop (6 -> 0)
0x1645A0 | 183 insns | MATCH (79 -> 14 -> 0) | about 110 | kind test as an inline bool helper, FlowSegDist parameter order, car re-read per use (14); h3s's pin removal in FlowSegDist (0)
0x162A90 | 190 insns | MATCH (79 -> 0) | 20 | PlaceAt: ext.x built in place, one factor per statement; seg[0] is the FAR end (BEHAVIOUR BUG: ours cast the ray the other way)
0x15F0A0 | 103 insns | NONMATCHING in the tree (16), 0 with MERGE ITEM 1 | 9 | V02: AILaneRight2's parameter order is (view, node, out)
0x15F270 | 156 insns | NONMATCHING (35) | 55 | snap result bound to a reference / named 70, eye reused for at / d 36-37, y sums in a local 34 (not applied)
0x1C35B0 | 122 insns | MATCH (105 -> 0) | about 200 | FeDrawAnchoredRect: size inside the loop, r * cols + c, layout local per cell
0x1C8510 | 98 insns | NONMATCHING (88) | 10 | Min / Max / ternary forms 109-148
render2d_006 CONV_STACK pins | - | all kept | 26 + 23 TUs | see "Pins"
0x1634A0 | 122 insns | NONMATCHING (60) | 8 | RoadWalk parameter orders: 60 or 93-106
0x166C90 | 56 insns | NONMATCHING (28 -> 18) | about 115 + permuter 420 s | FlowAboveKey through a CVec4 v[2] blend (h1g rule 2); left: EAX/ECX/EDX one step off after KeyLookup
0x1C2D90 | 164 insns | NONMATCHING (69 -> 9) | about 105 + permuter 180 s | lastLine test as a bool before the shadow stores, off + origin, FeTextBoxRectsA (font, scale2, ..); left: operand order of off.x
0x1C28E0 | - | NONMATCHING (195 -> 182) | side effect | font is its first parameter
0x1C3020 | 166 insns | NONMATCHING (169 -> 57) | about 75 + permuter (see end) | offsets as CVec2 sums in the loop, lineH before the align-independent reads, tex right after font
0x1C23E0 | 232 insns | NONMATCHING (68) | up to 58 | product operand and statement orders
0x1C3DB0 | 153 insns | NONMATCHING (88) | up to 108 | 0x1C4320's forms: 102 at best
0x1B24A0 | 159 insns | not attempted (82) | 0 | source and diff read only; h1g logged about 155 forms
0x1C7430 / 0x1C75C0 / 0x1C81C0 | - | not attempted (83 / 44 / 10) | 0 | diffs read only
0x1C59A0 / 0x1C6850 | - | not attempted (193 / 2) | 0 | -
Grid counts are the size of the specs; v.py stops starting builds after 215 s, so the largest grids (0x1C35B0, 0x1C3DB0,
0x1C3020) may not have been built to the end. The base and the forms reported were built.

RULES
1. Parameter ORDER of a callee fixes the push order, the spill position and the register rotation at a call: a value
   computed between or after pushes belongs to a parameter further right. 0x1654F0 entry last: 0x1659A0 18 -> 8.
   FlowSegDist (outT, outDist, a, c, b, d): 13 points of 0x1645A0. AILaneRight2 (view, node, out): 0x15F0A0 16 -> 0
   (scratch). FeTextBoxRectsA font first (EAX = &scale2 is set before ECX = font): 0x1C2D90 15 -> 9 and 0x1C28E0 195 -> 182.
2. A field read twice (`cmp [p+x],-1`, then a reload of p and of the field in the else arm): take the test into a bool
   BEFORE stores to an address-taken local; the stores then end the first load's lifetime. 0x1C2D90 69 -> 40.
3. Vector offsets written as whole CVec2 sums (`off + origin`, `base - off`) declared where they are used, not as
   components with the shared y sum hoisted by hand: 0x1C2D90 34 -> 23, 0x1C3020 169 -> 140 (it also swapped XMM6/XMM7).
4. A local declared in the innermost loop that uses it (`CVec2 size;`) instead of at function scope moves the outer
   registers: 0x1C35B0 105 -> 68. `r * cols + c` then builds the game's running base (68 -> 61).
5. A layout pointer read once per iteration into a local, used up to the callback, and re-read through the owner after
   it: 0x1C35B0 61 -> 2. Reads after an opaque call reload anyway; reads before it are the CSE the game shows.
6. SIB order [index+base] against [base+index]: a named copy of the loop index (`int col = c;`) for the reads flipped it
   (0x1C35B0 2 -> 0). 17 other spellings of the indexing did not.
7. Difference vectors in a `CVec4 v[2]` keep the register copies and XMM homes: 0x164DB0 51 -> 6, 0x166C90 28 -> 18.
8. An `== 1 || == 2 || ..` kind test as a `static __forceinline bool` helper puts the true arm on the fall-through
   (0x1645A0, -38).
9. A vector component built in place, one factor per statement, instead of a scalar local: 0x162A90 75 -> 0.
10. Swapped stack-slot rows inside an array passed to a call can be a real behaviour bug, not a slot tie (0x162A90).

PINS (render2d_006 CONV_STACK)
Needed in the own TU: line 34 anchor (0x1C57C0 0 -> 40), 229 this (0x1C68C0 0 -> 14), 650 mem (0x1C6660 0 -> 28), 1209 pts
(0x1C81C0 10 -> 21), 1327 origin / 1328 count (0x1C75C0 44 -> 57). Neutral there: 35, 56-58, 202-207, 340, 683-687, 1208,
1210, 1433-1434. All neutral ones removed together, 24 caller TUs with an r2d6 extra: no gain in any; worse in
C_vt_003AB4D0 (56-58: 0xDAED0 59 -> 140, 0xDB4E0 843 -> 914), C_vt_003AB368 (1208: 0x48C00 893 -> 901), vehicle_012
(1433-1434: 0x18F060 811 -> 835). Kept, except anchor in FeCameraSetupScaled (line 57), which h3s measured alone: 0xDAED0
gets better without it, so the loss above came from the out / colour pins (or the three together).

H3S MERGE ITEMS: ALL FOUR APPLIED
1. SetImage 0x1C19A0: CONV_STACK(colour) deleted. render2d_005 and C_vt_003AB5D0: 0 changed (0xD5180's MATCH stays).
2. FlowSegDist 0x164480: CONV_STACK(c) and (d) deleted: 0x1645A0 14 -> MATCH, 0x164480 still matches.
3. SetupAnchoredRect 0x1C32C0: data / anchor / colour pins deleted: render2d_005 unchanged, 0xD2020 493 -> 403.
4. FeCameraSetupScaled 0x1C58A0: CONV_STACK(anchor) deleted: render2d_006 unchanged, 0xDAED0 59 -> 51.
Only race_001, render2d_005, render2d_006, C_vt_003AB5D0, C_vt_003AB538 and C_vt_003AB4D0 were rebuilt after these; other
TUs whose harness includes render2d_005 / _006 were not re-scored.
Lead 0x15F270: the pin is CONV_STACK(pos) in the driver's WorldSectionAt stand-in. Six CallSnap variants with caller locals
(one, two, escaping, `keep`): without the pin 25 but 0x162A90 24, 0x1630D0 33, 0x1631E0 27 in every one; with it 35.
Not applied: the caller's arguments do not decide it.

MERGE ITEMS
1. AILaneRight2 0x1744F0 -> (CAILaneView *v, unsigned short i, CVec4 *out): include/ai/airoad.h:143, src/ai/ai_016.cpp
   (definition near 701, calls near 594 and 2563), harness/ai/ai_016.drv.cpp:202, src/camera/cameratuning.cpp (the call in
   0x15F0A0), harness/camera/cameratuning.drv.cpp:196. Scratch: 0x15F0A0 MATCH, ai_016 unchanged (0 lost). Not tested:
   harness/ai/C_vt_003B1204.road.cpp:91/153 has its own copy in the old order.
2. include/race/flowrecord.h: the CFlowEntryShot::StartShot member is unused now and can go (the TUs that include the
   header were not rebuilt). In this batch the header gained FlowStartShot, and FlowSegDist's existing prototype was
   changed to the new order; its only users are race_001 and its driver.
3. config/symbols.csv 0x001654F0 is named CFlowEntryShot::StartShot; the source name is now FlowStartShot.
4. Next ltcgfull run: check 0x1659A0, 0x164DB0, 0x162A90, 0x1C35B0.

BEHAVIOUR BUG (fixed)
PlaceAt 0x162A90 cast the corner rays from the lens plane outward; the game casts from the far end back, so the hit
fraction was measured from the wrong end.

SPLIT CORRECTIONS: none. NEW symbols.csv ROWS: none.

FILES CHANGED
src/race/race_001.cpp
src/camera/cameratuning.cpp
src/cg1/render2d/render2d_005.cpp
src/cg1/render2d/render2d_006.cpp (one pin, one annotation)
include/race/flowrecord.h
harness/race/race_001.drv.cpp

FINAL CHECKS
progress.py --force --no-map: race_001 40/41, cameratuning 38/43, render2d_005 41/51, render2d_006 29/35, C_vt_003AB5D0 9/12,
C_vt_003AB538 8/13, C_vt_003AB4D0 29/45; no DRIFT or ERROR line. tuscore --cmp against the start: 0 lost in all seven.
Gained: 0x1659A0, 0x164DB0, 0x1645A0, 0x162A90, 0x1C35B0.
Permuter 0x1C2D90 180 s: 9 -> 9. 0x1C3020 300 s: best 54 from 57, not applied (build/permuter).
NOT run: the other TUs that include flowrecord.h, any whole-program link, datacheck / argroles.

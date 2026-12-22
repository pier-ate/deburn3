Batch h5a (Opus), wave h: AI and camera second pass

3 new MATCH (0x1772A0, 0x170B30, 0x159750), 2 improved (0x15D7C0, 0x15C130), 0 lost.

va | size | status (old -> new score) | attempts | note
0x1772A0 | 422 insns | MATCH (13 -> 0) | ~110 + permuter 145 s | AILaneStep: `*i = 0` in the first arm and once after the nested test; local copy of seg for the two LaneStepNode calls
0x170B30 | 391 insns | MATCH (177 -> 0) | over 1,700 builds (hill climb) + grids | CB3AICar::Func_170B30: rules 3-7 below; real KeyLookupSeg / KeyNodeFlags bodies in harness/ai/C_vt_003B1204.road.cpp
0x159750 | 188 insns | MATCH (36 -> 0) | 57 | C_vt_003A93BC::V02: key loop as a guarded do-while over a float pointer at the first key's y (-> 8); scan start stored through the member, not the `lo` pointer (-> 0)
0x15D7C0 | - | NONMATCHING (74 -> 15) | ~900 builds (hill climb + grids) | CFlowTimer::TrackPose: left is one register copy of the damping term
0x15C130 | - | NONMATCHING (220 -> 210) | 47 | mode 2 as `row[3] -= ..; row[3] += ..`; left: out / car / quat pointer homes. With the switch toggle 377 (block exact, the aligner pairs the two look-alike m_89 arms)
0x15D340 | - | NONMATCHING (37) | ~215 | TrackPose's form does not carry over (Length / Neg are calls here)
0x16A3E0 | 68 insns | NONMATCHING (73) | 11 | reloads after the Abs: every form flips the parameter to ECX (109-111)
0x16EC70 | - | NONMATCHING (34) | hill climb ~700 s, part of it timeouts | statement orders and last-block forms
0x178630 | - | NONMATCHING (30) | 308 | hill climb
0x175190 | 63 insns | NONMATCHING (17) | 21 | next / count homes EDI / ESI swapped
0x1634A0 | 122 insns | NONMATCHING (60) | 280 (hill climb) + ~40 | 59 with a pointer local per backward arm, not kept
0x166C90 | 56 insns | NONMATCHING (18) | 24 | KeyLookup without its unused parameter, and re-reads of idx / table: no change
0x169D70 | 63 insns | NONMATCHING (10) | 13 | re-reads and locals: 10 or 12
0x1792F0 | 304 insns | NONMATCHING (9) | 15 | t2 / t3 spellings
0x169E80 0x178E10 0x15BD10 0x159240 0x167150 0x161DE0 | NONMATCHING | 0 | diff and notes read only, no new form
0x174740 0x171E30 0x16AAC0 | not attempted

RULES
1. A store that every arm of `if (a) .. else if (b) .. else ..` ends with, where the game shows one store but the scratch
   registers are one step on: write it in the first arm and once after the nested test of the else
   (`if (a) { ..; *i = 0; } else { if (b) .. else ..; *i = 0; }`). 0x1772A0 13 -> 1.
2. `lea eax,[x+count]` in the wrong base / index order: read the object through a local copy of the parameter
   (`const CRoadSeg *road = seg;`) in the call to the inlined helper. 0x1772A0 1 -> 0; about 50 spellings of the sum did nothing.
3. Scratch registers one step off from the first load of a function, where a member is copied to a local and also used as an
   index: index with the MEMBER again (`&pts[v->m_node]`), not the local. The repeated read is folded, but the registers
   change. 0x170B30 66 -> 25. It did nothing in 0x166C90, 0x1634A0 or 0x169D70, so it is one thing to try, not a cure.
4. The game pushes a by-value result's slot in each arm and joins at the call: the source has two whole calls
   (`if (c) rot = F(-a); else rot = F(a);`), not one call with a ternary argument. 0x170B30.
5. A chain of member tests through one `lea` pointer: an inlined predicate taking `const CVec4 &` (AiIsZero). 0x170B30.
6. A stand-in that is a pinned __fastcall with an unused first parameter makes the caller load ECX (`xor ecx,ecx`). Link
   the real body unpinned: LTCG drops the parameter. The register of the kept parameter follows the callee's own callees
   (seg in EDX needs the real KeyNodeFlags; with an opaque one it is EAX). 0x170B30 13 -> 0; as race_001.keylookup.cpp.
7. A load that ours hoists above a float subtraction: write the destination through a reference
   (`CVec4 &pos = m.row[3]; pos.y = (pos.y - a) + car->b;`). 0x170B30 25 -> 17.
8. `lea edi,[base+first+4]` with a [edi-4] / [edi] / [edi+4] body, the guard through the base: a guarded do-while over a
   float pointer to the struct's SECOND member (src[-1], src[0], src[1]; src += stride). 0x159750 36 -> 8; the matched
   EntityMgr_LoadRaceFlow 0x167220 has the same loop.
9. A pointer load that the game does before a store through another pointer to a member of the same object: do the store
   through the member expression (`this->field = x`), not through a local pointer to it. 0x159750 8 -> 0.
10. A member vector the game reloads right after storing it: use the member expression (or an accessor) at every use; one
   pointer or reference local keeps it in a register. 0x15D7C0 74 -> 15 (pointer / reference local 50).

BEHAVIOUR BUGS: none found.

SPLIT CORRECTIONS: none.  SYMBOL ROWS: none.

MERGE ITEMS: none required. Optional: include/camera/C_vt_003A93BC.h names +0x3C / +0x40 only as m_pad3C (they are the scan
range's low and high distance along the path, floats); not touched.

CHANGED FILES
src/ai/ai_016.cpp, src/ai/C_vt_003B1204.cpp, src/camera/C_vt_003AA0C4.cpp, src/camera/C_vt_003A93BC.cpp, src/camera/players.cpp
harness/ai/C_vt_003B1204.road.cpp
annotation text only: src/ai/ai_003.cpp, src/ai/ai_014.cpp, src/camera/cameratuning.cpp, src/race/race_001.cpp

CHECKS (progress.py --force --no-map per TU + tuscore.py --cmp against the scores saved before the first edit): no DRIFT, 0 lost.
ai_003 7/11, ai_014 16/20, ai_016 72/83 (+1), C_vt_003B1204 13/13 (+1), C_vt_003AA0C4 5/7, C_vt_003A93BC 2/2 (+1), players 3/5,
cameratuning 39/43, race_001 40/41. vehiclemodel (its harness includes ai_016.cpp) 30/34, no DRIFT, but no score file from
before the batch to compare with. annbind.py: clean. Not run: ltcgfull, datacheck, argroles / switchcheck.
After those checks only two numbers in annotation comments were edited (0x15D7C0, 0x166C90).

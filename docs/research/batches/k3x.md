k3x (Opus): harness matches that differ in the whole-program link, and near misses in AI / traffic / 2D. STATUS: done (stopped on the coordinator's wrap-up)

PART 1: harness MATCH, different in the link (build/ltcgfull_i23)
va       | link before -> after | status | cause and fix
0x13E980 | 30 -> 0  | fixed | b4x's address comments in audiogame.h made ltcgfull's stand-in export (escape) g_audio3EC970 / g_audio3EC24C. The image has no address-taking reference: 2 rows in config/data_noescape.csv
0x1A6070 | 2 -> 0   | fixed | TestEdgeBit 0x1A4150 is an inline copy in the game (extern inline): opaque, so RunLink re-reads the global. 17 single trials; also 0 with pads 5, 20, 41
0x38200  | 57 -> 0  | fixed | compile order (R1, R2): render_010.cpp uses the public D3DDevice_SetVertexShaderConstant in both draws

PART 2: near misses
va       | harness before -> after | status | attempts | note
0x1A20F0 | 22 -> 0  | MATCH in the harness, 14 IN THE LINK | 58 variant builds + 4 progress.py builds (so slightly over the 60 limit; trace builds not counted) | R3-R5; link remainder = the vtable load, lead L1
0x1C8510 | 11 -> 11 | NONMATCHING | 27 | natural forms 54-118 in every allocator state tried
0x16EC70 | 26 -> 26 | NONMATCHING | 7  | every instruction is the game's; one XMM rotation, lead L3
0x1BB6B0 | 31 | not attempted (only scored with allocstate: 118-177, no help)
0x130C80 | 22 | not attempted (allocstate: 200 without EBX, no help)
0x1A7910 | 39 | not attempted (allocstate: 39 in every state)

RELINKS on build/ltcgfull_i23 (2 of 4 used; no null relink; output folders deleted, logs build/agent_k3x/relink1.log, relink2.log)
k3x_1: 4192 -> 4195, gained the three of Part 1, lost 0.
k3x_2 (final state): 4192 -> 4195, the same three, lost 0. 0x1A20F0 does NOT match there: 34 -> 14 (dllcmp score), left `mov edx,[ecx]` / `push eax` in front of the last vtable call.
Both relinks replace trafficmodels, render_010 and the audio stand-in by hand (build/agent_k3x/standin_ag.cpp); the csv rows were not run through a full ltcgfull.

RULES (also in docs/research/ltcg-matching.md "k3x")
R1 LTCG compiles layer by layer: call depth bottom up, inside a layer descending link order. The allocator's set of usable registers (0x108A7B40, class 0, bitset at +8) is not
   reset between functions. After an aligned function with an EBX frame the next starts its first round without EBX and splits what needs it.
   Evidence: read in the running C2.Dll 13.10.3077 (bitset at 0x10770A9A: 0x1DE = all, 0x1CE = no EBX; rebuilt between the XMM and GPR rounds). In i23, 0x38200 comes right
   after LightVolumeDrawInstancesLit 0x3AAD0 and starts with 0x1CE. 7 of about 7000 traced functions leave EBX out: that one, CVehicle::Func_1239C0, CDebugDisplay::DrawHulls,
   CollideHulls, BuildContactManifold, BoxContactTriangles, AddContactTriangle.
R2 The public D3DDevice_SetVertexShaderConstant is an inline wrapper: one layer of call depth more than the raw ..Constant4 / ..Constant1.
R3 (0x1A20F0) After a call with a 16-bit result a store of the full EAX waits 6 cycles. The game's does not: the virtual at +0x18 returns 32 bits (22 -> 17 with the store order).
R4 (0x1A20F0) A stand-in that stores or pins a pointer argument lets the caller's array escape, and loads through unknown pointers then wait for the stores into it. CONV_STACK and
   CONV_STACK_ASM both do it. 0x1A6B40's stand-in only reads now, with the game's convention from its shape (17 -> 3).
R5 (0x1A20F0) Three equal arms, or two nested pairs, count one stack reference more and leave no code; two arms fold too early. slotorder.py's model named the missing reference first (3 -> 0).

LEADS
L1 0x1A20F0 in the link: `view` probably escapes through the real callees. DoTrafficBehaviour 0x1A9170 (src/traffic/traffic_005.cpp) has CONV_STACK(racers), and 0x1A6B40 passes racers to it.
   NOT TESTED. Find a form of 0x1A9170 that keeps racers on the stack without the pin, then relink.
L2 0x1C8510: the game's spills look like a first round without EBX and EBP. 27 builds did not confirm it.
L3 0x16EC70: the game colours v0 after cover, dt and the two rows. From the keys: v0 with one def and one use (saving 4, key 128) would come last by position; ours has the copy and the
   multiply (256). `v0 *= cover`, _mm_set1_ps, splat first, and row-wise copies: 26 or worse.
L4 0x1BB6B0, 0x130C80, 0x1A7910: t8x's leads L5, L1, L2 are untouched. Three equal arms (R5) are new and may help where t8x's two arms folded.
L5 Raw ..Constant4 / ..Constant1 calls remain in app_002, boottask, entitymgr, fe3d, C_vt_003B122C, radialblur, render_004/006/007/009/014, shadow, water, track_002, vehicle_006,
   environment, world_004. Changing them to the public call moves layers: test in a relink.

CHECKS
tuscore --cmp: trafficmodels.cpp 65/66, 1 gained, 0 lost; render_010.cpp 2/2, 0 changed. progress.py --no-map run on both. Whole tree 4197 / 4254 (includes other agents' work).
difftest 0x1A20F0: SAME, but only 5 usable trials, cover 81%: weak evidence.
datacheck 0x1A20F0: one WRONG and two LOW rows (0x73A1D0, 0x73F190, 0x73B2B4). Read by hand: g_world 0x60EA00 + 0x12B7D0 (+ 0x4FC0, + 0x10E4), so the source has the game's addresses; the
harness's g_world is smaller than that offset. argroles: 11 call sites, no rows. switchcheck SAME 5. annbind clean. gate.py k3x: 0 errors, 0 warnings.
xcuvals --operands and fieldcheck printed 0 functions checked for 0x1A20F0 (my filter, or they skip MATCHes): no evidence from them.
Behaviour: no change intended. The int result is cut to 16 bits when stored, as before; the x / z stores of the inactive arm changed places.

MERGE ITEMS
- docs/RULES.md, one line each: R1, R3, R4, R5.
- CLAUDE.md command list: `python tools/allocstate.py 0x<va> [--src copy.cpp] [--drop ebx,ebp ..]` scores a function with registers missing from the state the previous function left;
  `--link DIR NAME ..` prints which functions are compiled before a function in a link (this mode was NOT tested in the final file). No test file yet.
- L1 needs src/traffic/traffic_005.cpp.
Split corrections: none. symbols.csv rows: none.

FILES
src/world/trafficmodels.cpp, src/render/render_010.cpp, harness/world/trafficmodels.update.cpp, config/data_noescape.csv (2 rows), tools/allocstate.py (new),
docs/research/ltcg-matching.md ("k3x" section + index). Everything else modified in the tree is other agents' work.
Scratch: build/agent_k3x (s1a*.py 0x1A20F0, s1c*.py 0x1C8510, s16p.py 0x16EC70, toyc.py equal-arm counting, toy*.py stand-in shapes, slotsearch.py / slotpair.py slot model search,
sub.py sublinks, order3.py compile order in a link, xref.py image references).

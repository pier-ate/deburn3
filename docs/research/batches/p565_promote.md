p565_promote report: 7 drafts assigned (8 counting the two in playercarrumble); 6 now harness-visible NONMATCHING ("differs"), 2 kept under B3_MVP (0x123000, 0x187E40). None MATCH. No TU count dropped; whole tree 2596/4245 unchanged.

va       | draft                          | outcome | runs
0x0C7FF0 | FeTitleBackDraw                | PROMOTED, "differs" (?FeTitleBackDraw@@). Guard removed (it held only this draft + extern decls); annotation now names the symbol. Driver: opaque stub removed; real-shaped stand-ins added for Draw2DStrip 0x1C7C90 (EAX,ECX + origin,count stack) and DrawFeColouredQuad 0x1C7EC0 (EAX + 3 stack), `// HARNESS-LINK: /FORCE:UNRESOLVED` (the colour/size globals are unresolved). | 1
0x117870 | Mvp_PlayerCarUpdate_117870     | PROMOTED, "differs" (?Mvp_PlayerCarUpdate_117870@@YIXPAVCPlayerCar@@HH@Z). Guard removed; it is virtual-only in the game so the driver got HarnessEntry4c calling it (without a caller the symbol was "not found"). Name kept (not renamed). | 2
0x123000 | Mvp_CrashParts_123000          | KEPT under B3_MVP. Harness-visible it "differs" but 0x1202A0 Func_1202A0 (matched) loses its match: its four switch cases call an out-of-line CVec4::operator+= (`push eax; call ext` of the COMDAT 0x...1170) instead of inlining it. Tried: visible; drag block as `f += d*k` vs per-lane scalar; __declspec(noinline) on the draft (4 runs). Guard + annotation note restored. | 4
0x176290 | UpdateCurrentSegment           | PROMOTED, "differs" (?UpdateCurrentSegment@@YA_NPAUCAIPlanner@@@Z). The cost on 0x178190 UpdateRoadDistance came from UpdateTarget 0x175B10, not from this function: the B3_MVP guard was moved to start just before UpdateTarget (MvpLinkSeg helper and UpdateCurrentSegment are unguarded); driver got HarnessEntry5b. UpdateRoadDistance still MATCH, TU 45/82. | 1
0x112E70 | Func_112E70                    | PROMOTED, "differs" (?Func_112E70@@YGXPAXPAUCSlotContact@@@Z). Guard around the tuning-float externs, CTrafficHitRules and the draft removed (the next B3_MVP block, with 0x1121F0/0x113960, stays); stand-in removed from surfaces.p406.cpp; `// HARNESS-LINK: /FORCE:UNRESOLVED` added to surfaces.drv.cpp (g_carTraffic* floats, Func_10DCA0 and CCarEntity::ApplyImpulseCapped unresolved). | 2
0x187E40 | SFxHitCar::Func_187E40         | KEPT under B3_MVP. Visible it "differs", and the matched caller 0x186BB0 HitSound loses its match: the real body is compiled with this on the stack (`push edi` after the table push, no `mov eax,edi`; game this=EAX). Tried: CONV_STACK(fxArg,tblArg); no pin (fx/tbl go to registers, 3 more callers shift); CONV_STACK_ASM on both (this stays on the stack) (4 runs, the 4th reverted). Source and driver stand-in fully restored. | 4
0x038200 | Mvp_TrailHistory_38200         | PROMOTED, "differs" (?Mvp_TrailHistory_38200@@YIXHH_N@Z). Declared `__fastcall (int view, int, bool sparksOn)` (view=ECX, sparksOn stack, ret 4; the guarded caller in CoronaFxDraw updated). The B3_MVP block now closes after SpawnFlare; includes, STrailCamHist and 0x38200 are unguarded; the guard re-opens before TrailPointAt (trail draw, 0x367C0 and CoronaFxDraw stay MVP). Driver got HarnessEntry2. | 1

Renames: none (the Mvp_ names and their callers in src/traffic/traffic_001.cpp are unchanged, so no trap names changed).

TU counts (before = after; each re-run with --force after the last edit):
 frontend/widgets/C_vt_003AB490  5/13  = 5/13
 vehicle/playercarrumble        24/58  = 24/58
 ai/ai_016                      45/82  = 45/82
 vehicle/surfaces               15/36  = 15/36
 physics/corona                 13/54  = 13/54
 render/render_006               3/11  = 3/11
 other TUs mentioning the names: traffic/traffic_001 8/13, vehicle/vehicle_001 8/19 (re-run with --force, no error). No harness #includes any of the five src files.

Files changed (full list):
 src/frontend/widgets/C_vt_003AB490.cpp
 harness/frontend/widgets/C_vt_003AB490.drv.cpp
 src/vehicle/playercarrumble.cpp
 harness/vehicle/playercarrumble.drv.cpp
 src/ai/ai_016.cpp
 harness/ai/ai_016.drv.cpp
 src/vehicle/surfaces.cpp
 harness/vehicle/surfaces.drv.cpp
 harness/vehicle/surfaces.p406.cpp
 src/render/render_006.cpp
 harness/render/render_006.drv.cpp
 src/physics/corona.cpp (net: annotation comment of 0x187E40 only)
 harness/physics/corona.drv.cpp (net unchanged)
 (scratch: build/agent_p565_*.txt)

New rules:
 - A draft reached only through a vtable (0x117870, 0x38200's single guarded caller, 0x176290 via a guarded caller) needs a driver entry that calls it, else the linker drops it and progress.py says "symbol not found".
 - When visibility "costs" a neighbour, check which draft in the guarded block is the callee of the matched function: UpdateRoadDistance was costed by UpdateTarget, not UpdateCurrentSegment; splitting the guard saved 0x176290.
 - A member promoted from MVP with this=EAX in the game: with fx/tbl stack params the real body gets this on the stack at the callers (CONV_STACK, CONV_STACK_ASM or none all fail); the opaque stand-in gets EAX. Still unsolved for 0x187E40.
Proposed symbols.csv rows: none. Merge items: none. Split corrections: none.
Context-pack gaps: no pack existed; `progress.py` takes one filter only (no list), and the harness `h.sh` of p564 was reused for single-TU --show runs.

Batch p461_mix report

va | size | status | attempts | note
0x00189D50 | 0x414 | NONMATCHING | 5 | FxFireSys::Spawn, new src/world/world_001.cpp + harness/world/world_001.drv.cpp + world_001.rand.cpp. Full body (3 flame kinds table at 0x41A6D8, accumulators 0x7547E4, streak lists[1] ring writes). 219 diff lines: the game strength-reduces the kind loop onto a +0x14-biased table pointer (EBX, end 0x41A7AC) with the accumulator pointer in a stack slot, ours uses EDI=&kind with a count; frame 0x184 vs 0x144. Tried: pointer vs index loop, per-range hi/lo locals, factor placement (rand * 0.4 * (intensity*dt)). Corona harness still has its own Spawn stand-in (harness/physics/corona.drv.cpp), untouched.
0x0003FA20 | 0x3E2 | NONMATCHING | 1 | RenderEnvCube (src/render/water.cpp), promoted out of B3_MVP. Same face loop as RenderLobbyCube (shares its frame difference: game 0x64 vs ours 0x44 here); the game also keeps its own early-out epilogue and pushes ebx/esi/edi before the flag test. B3_MVP keeps only a forwarder Mvp_SetupViewCamera_3FA20 -> RenderEnvCube (entitymgr.cpp's call keeps its name). Old draft left in an `#if 0` block (can be deleted). Behaviour changes vs the draft: screen-space offset saved/zeroed/restored, projection copied from the device (GetTransform) instead of the probe.
0x000863F0 | 0x3D8 | NONMATCHING | 2 | Func_863F0 (src/frontend/screens/C_vt_003ABEEC.cpp). Registers agree after declaring (screen, player); 285 diff lines left (EBX=1 constant, and-esp frame with fabs slot, tail shapes). TU stays 6/9 (Slot0 0x86C60 still MATCH).

Counts: 0 matched / 3 attempted / 3 assigned. Progress filters run: C_vt_003ABEEC 6/9 (was 6/8), render/water 7/16 (was 7/15), world_001 0/1.

New matching rules
- A two-register free function whose params arrive "swapped" (player=ECX, screen=EAX) against the game (player=EAX, screen=ECX): declare the object the game puts in ECX FIRST ((screen, player)); this also kept the caller Slot0 0x86C60 MATCH (R3/R9 order again).
- g_netSession has virtual members: harness uses raw storage + /alternatename (?g_netSession@@3UCNetSession@@A=_g_netSessionStorage), extern "C" storage name.
- include/fx/fxtypes.h and include/physics/corona.h both define SFxCar: never include both in one TU; declare g_breakerRandScale locally.

Split corrections: none.

Files changed
- src/world/world_001.cpp (new), harness/world/world_001.drv.cpp (new), harness/world/world_001.rand.cpp (new; copies of CRandom::PointInRange/Vec4InRange from corona.cpp)
- src/render/water.cpp, harness/render/water.drv.cpp, harness/render/water.lobby.cpp (SetScreenSpaceOffsetCall + Mvp_RenderStreamCube_1ADA40 stand-ins, both PIN_FUNC)
- src/frontend/screens/C_vt_003ABEEC.cpp, harness/frontend/screens/C_vt_003ABEEC.drv.cpp (removed the 0x863F0 sink stand-in; added SetPromptTexts/Func_141440/Is370/CycleVoiceMode stand-ins, g_promptButtons, g_buttonTextIds, g_fe_5A3740, g_audioTime, g_netSession storage)
- include/render/water.h (added RenderEnvCube), include/frontend/screenmgr.h (CHANGED Func_863F0 parameter order to (screen, player); only caller was Slot0, updated; no other prototype or stand-in existed)

Merge items for header owners
- include/frontend/screenmgr.h:563 Func_863F0 now (C_vt_003ABEEC *screen, COnlinePlayerInput *player).
- include/render/water.h: added `void __stdcall RenderEnvCube(CGraphicsManager*, const CVec4*, int view)` (0x3FA20).
- Any other driver that links src/render/water.cpp needs stand-ins for SetScreenSpaceOffsetCall (0x34E4E0, stdcall ret 8) and Mvp_RenderStreamCube_1ADA40 (0x1ADA40, ret 4), plus g_raceState and g_worldStreams; none found besides water.drv.cpp.
- In the MVP link the real RenderEnvCube calls an out-of-line D3DDevice_SetScreenSpaceOffset (SetScreenSpaceOffsetCall, 0x34E4E0): it needs an MVP alias/definition under that name (not checked; no MVP link run).

Proposed config/symbols.csv rows
0x00086C60,C_vt_003ABEEC::Slot0,func,thiscall,medium,p461_mix,already matched; calls Func_863F0 with (screen, player)
0x0041A6D8,g_fxFireSpawnKinds,data,SFxFireSpawnKind[3],medium,p461_mix,three flame kinds of FxFireSys::Spawn 0x189D50 (stride 0x40)
0x007547E4,g_fxFireAcc,data,float[3],medium,p461_mix,fractional segment counts of FxFireSys::Spawn
0x0003FA20,RenderEnvCube,func,stdcall,medium,p461_mix,race cube map per view (gm; pos racer+0x12B810; view) ret 0xC
0x00034E4E0,SetScreenSpaceOffsetCall,func,stdcall,low,p461_mix,D3DDevice_SetScreenSpaceOffset called out of line by 0x3FA20 (float x2) ret 8

(Rows 0x00086C60 and 0x0003FA20 may already exist: skip those present. 0x34E4E0 row: use 0x0034E4E0.)

Context pack gaps
- Pack gave Func_863F0 player=EAX/screen=ECX but the existing prototype order produced the opposite registers; the fix (declaration order) was found by trial.
- Pack listed 0x1ADA40 as "?" with no stand-in; its MVP draft name Mvp_RenderStreamCube_1ADA40 is the only name in the repo.
- Pack's disassembly decodes `addss xmm0,[0x3a5600]` at 0x189DCD as `fadd`; 0x189DA2-0x189DB8 includes a `* 0.4` (0x3B16E8) that is easy to miss.
- No stand-ins for the 0x189D50 callees existed for a src-based driver (render_013/corona drivers only stand in); real bodies were copied into world_001.rand.cpp.

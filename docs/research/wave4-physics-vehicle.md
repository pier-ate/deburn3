
# Wave 4: W4H physics / vehicle / race (partial)

Only part of the assigned list was reached (budget went to hard SSE and LTCG-convention work). Scratch: `build/agent_w4s_physics-vehicle/` (`fn.py <tu> <va...>` compact diff viewer, `hv.sh`).

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x00116080 ResetDebugDisplay | 137 | MATCH | 1 | vehicle/debugdisplay; uses existing CDebugDisplay |
| 0x00116110 UpdateDebugMaxima | 338 | MATCH | 2 | bit-count loops hand-unrolled x4 (COUNT_BIT macro) |
| 0x00116270 CDebugDisplay::DrawSkeletons | 146 | MATCH | 2 | index loop `&g_entitySlots[i]` |
| 0x00115fc0 CEntityTable::ResetRacerSlot | 180 | NONMATCHING | 6 | type byte reloaded for `==7` test in game |
| 0x00116310 DrawEntityBoxes | 513 | NONMATCHING | 3 | game stores 0.0 to colour.a first (dead store) |
| 0x00116520, 0x00116A10, 0x00116CB0 | 1256/668/372 | not attempted | 0 | need many D3D/render stand-ins |
| 0x00131F60 physics/partdebugdraw | 2536 | deferred (>=0x600) | | |
| 0x0010B310 HullPointsCentre | 231 | MATCH | 5 | |
| 0x0010AAD0 SetupPairFromBody | 234 | MATCH | 2 | |
| 0x0010ABC0 GenerateContacts | 90 | MATCH | 1 | |
| 0x0010B400 HullPointsBounds | 246 | NONMATCHING | 8 | lo/hi init via xmm1 copy, slot order |
| 0x0010A9D0 SetupPair | 252 | NONMATCHING | 2 | game has aligned frame (and esp,-16; sub esp,0xc) |
| 0x0010B210 HullEdgesOnPositiveSide | 256 | NONMATCHING | 4 | axis in EAX, do-while with spilled counter |
| 0x0010C000 FindClosestPlane | 193 | NONMATCHING | 4 | frame 8 vs 12 (dot/fabs temp share slot) |
| 0x0010C220 ClipSegmentsByPlane | 398 | NONMATCHING | 3 | plane ECX/count EDX (EAX taken by result) |
| 0x0010BCC0 ClipRayToHull | 418 | NONMATCHING | 4 | SSE reg scheduling |
| 0x0010BE70, 0x0010C0D0, 0x0010AC20 | 396/321/1514 | not attempted | | 0x0010B500 (1983) deferred |
| 0x00167BE0 CPlayerFlow::Shutdown (thunk) | 5 | MATCH | 1 | |
| 0x00167C90 LeaveSubState | 71 | MATCH | 1 | |
| 0x00167CE0 Func_167CE0 | 221 | MATCH | 3 | `m_flags |= bit; m_c40 = what;` order |
| 0x00167DC0 FlowsPaused | 46 | MATCH | 2 | ternary form |
| 0x00167DF0 NoFlowActive | 27 | MATCH | 2 | returns int |
| 0x00167E10 ProgressPercent | 170 | MATCH | 6 | inline RaceDistance(), `splits` loaded first, `*0.01f` at call site |
| 0x00167EC0 NotifyLeader | 131 | MATCH | 4 | per-call `((CStateMachine*)&g_playerFlows[i])->Notify` |
| 0x00167BF0 CanContinue | 160 | NONMATCHING | 4 | shared `return ok` block laid out last in game |
| 0x00166F80 CFlowCamera::Start | 178 | NONMATCHING | 2 | one register (key count EAX vs EDX) |
| 0x00167040 CFlowCamera::Update | 271 | NONMATCHING | 1 | |
| 0x00167150 CFlowCameraTrack::Advance | 198 | NONMATCHING | 1 | |
| rest of race/playerflow (0x1673E0, 0x167220, 0x1674B0 deferred? no: 0x1674B0=1156 attempted none, 0x167940, 0x167AA0, 0x167F50, 0x168170, 0x168260, 0x167DC0..) | | not attempted | | state OnMessage classes need race/crashcamera callee stand-ins |
| race/crashcamera, C_vt_003B1108, vehicle/cartags, corona, physics/partdamage, crashprops, surfaces, vehicle/aicarphysics, playercarrumble, vehicle/networkcarphysics, vehiclemodel | | not started | | |

Counts: 13 MATCH of ~32 attempted (of ~400 assigned).

## Rules learned
- Early `xor eax,eax` of a result (or `xor al,al`) keeps EAX from holding a parameter: params go to ECX/EDX (hull functions).
- Virtual calls through a global array element are devirtualised by LTCG if no class overrides the slot: add a dummy owner overriding it in the driver, use raw-storage + `/alternatename` for the global, and write `((CStateMachine*)&g_playerFlows[i])->Notify(..)` per call.
- A stand-in with `this` in ECX and XMM0 return, without clobbering XMM1: copy the real body (no opaque call) and pin `this` to ECX with `g_x = 1 << (int)this`.
- A harness driver must keep a polymorphic class's vtable alive (define one `CPlayerFlow` dummy) or `/OPT:REF` drops overrides such as Shutdown.
- Inline wrapper returning multiple values, multiplied at the call site (`RaceDistance(p) * 0.01f`), stops VC folding `0 * K`.
- SSE min/max helpers are inline asm with spilled operand addresses (see include/vehicle/collisionhull.h Vec4Min/Max); init locals with `.v =` and declare the later-needed local first to control stack slots.

## Merge items
- include/race/playerflow.h (owned): CPlayerFlow gained m_states, m_context, m_timer (CFlowTimer), m_ab8/m_ac4, m_c18/m_c19/m_c28/m_c40/m_c44/m_c46, CCamKey, CFlowCameraTrack (runtime part of m_camera, accessed by cast), virtual Shutdown. CFlowCamera keeps its old 16-byte layout for replaycamerastate.cpp.
- 0x00156F20 DrawMeshNormals is declared `__stdcall` in vehicle/debugdisplay (callee pops 0x14); meshdebug.cpp declares it cdecl.
- CRaceProgress +0x350 (laps done) is accessed by cast; add a field in include/game/racers.h.
- New headers: include/vehicle/entitytable.h, include/vehicle/collisionhull.h. g_entitySlots == g_racerSlots/g_slotCars (0x64B380).

## Proposed symbols.csv rows
0x00116080,ResetDebugDisplay,func,eax=d,likely,wave4,
0x00167E10,CPlayerFlow::ProgressPercent,func,this=eax ret xmm0,likely,wave4,
0x00167EC0,NotifyLeader,func,,likely,wave4,
0x00167DC0,FlowsPaused,func,,likely,wave4,
0x00167DF0,NoFlowActive,func,,likely,wave4,
0x0010ABC0,GenerateContacts,func,eax=pair,likely,wave4,
0x0010AAD0,SetupPairFromBody,func,eax=pair ecx=body,likely,wave4,
0x0010A9D0,SetupPair,func,pair+flag stack edx=a ecx=b,likely,wave4,
0x0010B310,HullPointsCentre,func,eax=pts ecx=n,likely,wave4,
0x0010C220,ClipSegmentsByPlane,func,ecx=plane edx=n,likely,wave4,

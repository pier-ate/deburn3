p429_mix report (budget used up on the first two functions; the rest not attempted)

va | size | status | attempts | note
0x00119D60 | 0x1e0 | NONMATCHING | 10 | CVehicle::Func_119D60(int) in src/vehicle/playercarrumble.cpp. Everything agrees except the flow vcall: game `imul ebx,0xc50; mov eax,[ebx+g_playerFlows]; lea ecx,[ebx+g_playerFlows]`, ours `add ebx,g_playerFlows; mov eax,[ebx]; mov ecx,ebx`. Tried: pointer local, reference, int-arithmetic pointer; qualified call (direct call, wrong). TU stays 24/55.
0x0019F1C0 | 0x1e5 | NONMATCHING (kept B3_MVP) | 2 | CTrafficCar::Advance(int) written typed (ClampF, CDistanceTable fields) and nearly identical, but (a) this arrives in ESI here, EAX in the game (push ebx; push esi; mov esi,eax; frame 0x14 vs 0x18) and (b) any body for it moves UpdateLaneLink 0x1A0B00 off its match (28 -> 27, even uncalled; match_m14), so it is back under #ifdef B3_MVP (the MVP call site now calls the member). Draft function Mvp_TrafficCarAdvance_19F1C0 is removed.
0x0003A840 | 0x28f | not-attempted | 0 | draft Mvp_DrawInstances_3A840 left as is (render_010.cpp is wholly B3_MVP; needs a new driver + RW/D3D stand-ins)
0x001C5500 | 0x2b2 | not-attempted | 0 |
0x00162A90 | 0x2db | not-attempted | 0 | existing DISABLED-FUNCTION note in cameratuning.cpp:969
0x001A1E10 | 0x2dd | not-attempted | 0 | draft TrafficReset_1A1E10 stays
0x001AFC90 | 0x2de | not-attempted | 0 |
0x0012B390 | 0xb18 | not-attempted | 0 | skipped as instructed (extent 0xB18)

Matched / attempted / assigned: 0 / 2 / 8. progress.py: playercarrumble 24/55 (unchanged), trafficmodels 28/62 (unchanged).

New rules
- Calling Max (0x11510) out of line: just call Max() in src. Max contains asm so the compiler never inlines it; harness side needs `#pragma inline_depth(0)` + `#include "../../src/core/vec4.cpp"` (harness/vehicle/playercarrumble.p429.cpp). Do NOT put inline_depth(0) around the src function: it also outlines CarAt<>/CRandom::Int.
- tryfn.py prints each function's diff BEFORE its status line "  0xVA name: differs"; build/agent_p429_mix/t.sh extracts only that block.
- `(r & 1) ? 1 : 2` with `mov al,cl; and al,1; neg al; sbb` = `((unsigned char)k & 1) ? 1 : 2` with `unsigned k = r & 3`; the second bit as if/else `flags |= 4 / flags |= 8` (0x119D60).
- A vector selected by a branch and stored with movaps after the call's pushes: `__m128 dv = A.v; if (c) dv = B.v; f(.., &CVec4(dv))` (0x119D60).

Split corrections: none.

Merge items (additions only)
- include/vehicle/vehiclesim.h: CVehicle::Func_119D60(int arg)  // 0x119D60
- include/world/trafficlight.h: CTrafficCar::Advance(int flags)  // 0x19F1C0 (definition only under B3_MVP)
- New harness file harness/vehicle/playercarrumble.p429.cpp (stand-ins: CCarView::Func_120800 pinned, g_random478A40 0x478A40, g_40ADE0, g_40ADF0, out-of-line Max); driver harness/vehicle/playercarrumble.drv.cpp pins Func_119D60; harness/world/trafficmodels.drv.cpp defines g_frameTime (unused now).

Proposed symbols.csv rows
0x00119D60,CVehicle::Func_119D60,function,thiscall,medium,p429_mix,virtual slot 8 of C_vt_003B1160; crash jolt (125100 x2, flow Notify(6 0), ResetPeerStates, Func_120800)
0x00478A40,g_random478A40,data,,medium,p429_mix,CRandom {a b} seeded from g_worldTime*300 by 0x119D60
0x0040ADE0,g_40ADE0,data,,low,p429_mix,CVec4 (1 0 0 0) alternative impulse axis
0x0019F1C0,CTrafficCar::Advance,function,custom (this=EAX; flags stack; ret 4),medium,p429_mix,advances lane car along path

Context pack gaps
- 0x119D60: the pack did not say Notify is the vtable +0xC of CStateMachine (g_playerFlows) nor that 0x478A40 is a separate CRandom from g_random478A38; had to read playerflow.h/statemachine.h.
- 0x19F1C0: pack did not warn that an existing B3_MVP draft exists (found by grep); the match_m14 note about UpdateLaneLink is in RULES but only as "unresolved".

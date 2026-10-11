p528_near report

va | size | status | attempts | note
0x0009EE60 | 0x? | NONMATCHING (3 -> 2 diff lines of 644) | 6 | COnlineScreen3ABF34::Slot0 (src/frontend/online/C_vt_003ABF34.cpp). Writing the timer update `At<float>(0xC) += dt` in both arms (state 0x10, and before the lobby switch) makes the compiler hoist it before the branch and brings the cmp next to the load; the remaining 2 lines are the cmp vs the movss load order (ours cmp first, game load first). Bool/byte local for the state: worse (sete/test). TU 24/47 unchanged.
0x00132D10 | 0xFFD | NONMATCHING (unchanged) | 0 new | RegisterTuning: only analysed, no attempt run. The game has no callee taking the record in a register (sprintf/RegisterFloat take it on the stack), so R3f does not apply; ours picks ECX because the racer load into EAX is scheduled before the pending copy. Not changed.
0x0007F1E0 | - | NONMATCHING (unchanged) | 0 | Slot0 of C_vt_003ABF54: already uses goto labels; RULES esc33 says do not retry goto/else-if variants for the earlier-copy tails. Not touched.
0x0017D1F0 | - | NONMATCHING (unchanged) | 2 | CModelFx2::Update: interleaving the v0/v2 x,y,z stores field-wise made it worse (reverted). Source unchanged.
0x000AE320 | 0x4C8 | MATCH | 1 | COnlineScreen3AC094::Slot0. SetupDefault declaration changed to (list, items, width); 0xF0E70 still MATCH.
0x0019BF30 | - | NONMATCHING (unchanged, ~210 diff lines) | 3 | StepLane: min/max loaded only in their arms gives this=EBX at entry like the game but path lands in EDI (game ESI); minP at top only loses EBX again. Original source kept.

Rule (reusable): a shared register-convention callee declared (a, b, ...) whose call site sets up b-register before a-register in the game: swap the declaration order (list, items, width) and keep the register pinning in the stand-in by first use (OnlFast(items, list) fastcall pins ECX=items, EDX=list); both the caller and the callee's own TU (0xF0E70) keep MATCH. (M35/R9 confirmed.)
Rule: a pair of arms that both start with the same inline float update, written in each arm, is hoisted before the branch by the compiler and the compare ends up adjacent to the load; one update before the test does not.

TU counts (before -> after):
frontend/online/C_vt_003AC094: 0/5 -> 1/5
frontend/widgets/C_vt_003AB558: 4/8 -> 4/8
frontend/online/C_vt_003ABF34: 24/47 -> 24/47
frontend/screens/screens_019: 14/19 -> 14/19 (not touched)
fx/C_vt_003B122C: 13/21 -> 13/21 (checked via tryfn; progress not re-run)
world/world_008: 0/7 -> 0/7
physics/vehiclephysics: 3/4 -> 3/4 (not touched)

Files changed:
include/frontend/widgetmgr.h (SetupDefault parameter order: list, items, width -- changes an existing declaration, listed as merge item)
src/frontend/widgets/C_vt_003AB558.cpp
src/frontend/online/C_vt_003AC094.cpp
harness/frontend/widgets/C_vt_003AB558.drv.cpp
harness/frontend/online/C_vt_003AC094.slot0.cpp
src/frontend/online/C_vt_003ABF34.cpp
src/world/world_008.cpp (note only)

Merge items: widgetmgr.h SetupDefault(CFeListPos *list, CMenuItem *items, float width) -- header owner must keep this order (the only callers are AC094 Slot0 and the 003AB558 harness).
Proposed symbols.csv rows: none.
Context-pack notes: tryfn prints every function of the TU; the target's diff precedes its status line, which is easy to misread.

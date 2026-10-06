p354_fron report
va | size | status | attempts | note
0x0008DA30 | 0x227 | NONMATCHING | 4 | C_vt_003ABF14::Slot0. Only diff: state-0 arm, game emits `or al,0xff` before `mov ebx,1`, we emit ebx first. tried: case order swap, (bool)/(char) cast on XNetLinkTakePending, bool return of it (makes 0x8D760 emit mov al,1: reverted, stays int).
0x00087F40 | 0x228 | NONMATCHING | 7 | CMaskScreenView::Func_87F40. Pad `push ecx` now matches via CONV_ALIGN_NEED in PromptCountdown. Remaining: load scheduling (game loads [4c]/b38 before sound flag test, xmm0 after; index reg ECX vs our EDX). tried: BeginScreenExit vs open stores, pad local, CFeListPos index, store orders.
0x0008CDF0 | 0x228 | MATCH | 1 | C_vt_003ABF1C::Func_8CDF0 (harness stand-in for it removed from driver; driver no longer uses screen_standins.h).
0x00088490 | 0x281 | MATCH | 3 | CMaskScreenView::Func_88490(player). Mask tests must be `unsigned __int64 mask = m_mask; bool a=false; if ((mask & K) == K) a = true;` (variants: != 0 forms 150 diff lines, this 42 -> MATCH after storing 557A6C last in the else arm).
Bonus: 0x00088380 PromptCountdown went NONMATCHING -> MATCH by adding CONV_ALIGN_NEED() (its caller 0x87F40 pads for it).
Counts: matched 2 of 4 attempted (plus 1 bonus match), 4 assigned.

New matching rules
- 64-bit status mask bit tests that compile to `je; cmp hi(0),ebx; jne; mov dl,1` into preset-zero byte locals: copy the mask to a local u64 and write `bool a = false; if ((mask & K) == K) a = true;` (0x88490).
- A caller's dead `push ecx` pad (R7b) can come from a callee that is a W in the game even if we thought the callee was plain: CONV_ALIGN_NEED() in the real src callee (0x88380) fixes both the caller's pad and the callee's own tail ordering.
- In a shared else-arm tail, put `g_fe_557A6C = g_race.input.m_b38` after the phase store (game order); earlier placement made the compiler merge the 0x43 and 1 arms' tails (0x88490).

Split corrections: none.

Merge items (include/ additions only)
- include/frontend/screens_026.h: added member decl `void Func_88490(struct COnlinePlayerInput *player);` in CMaskScreenView (0x88490, this=ESI, ret 4).
- src/frontend/screens/screens_026.cpp PromptCountdown now has CONV_ALIGN_NEED(); any other harness compiling it as a callee is only the three drivers in harness/frontend/screens.
- XNetLinkTakePending (0x8D760, src/frontend/screens/C_vt_003ABF14.cpp) returns int in the game but its only caller tests AL; kept int with a (char) cast at the call.

Proposed symbols.csv rows
0x00088490,CMaskScreenView::Func_88490,function,thiscall-esi-ret4,medium,p354_fron,results prompt of the mask screen; mask bits 0x20000/0x800000/0x200000
0x0008DA30,C_vt_003ABF14::Slot0,function,thiscall,medium,p354_fron,idle splash screen phase-5 update (virtual slot 0)

Context pack gaps
- Pack did not list that Func_87F40/Func_8CDF0 had driver stand-ins that must be removed when the real body lands (found by reading the drivers).
- Pack gave no hint which callee makes a function pad (alignscan --hint says "ALIGN_NEED in callees" but not which one: 0x88380).
- Pack did not state that CgsID is a plain unsigned __int64 typedef (a stand-in using .lo/.hi failed).
- Pack's 0x8D760 return type: game returns int but caller tests AL.

# Matching notes: src/frontend/screens/C_vt_003ABE4C.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const unsigned short kFeBlankText[] = L"  ";`
0x0038E8A8 (q37x: the last of the file's constants; C_vt_003AC10C.cpp reads it too)

## 0x0006FCF0 C_vt_003ABE4C::Activate

This screen's own exit (w27d: 325 -> 24): the same stores as BeginScreenExit, but the pad index is
written last (the game's order in every inlined copy here; the shared helper stores it before the timer).

## 0x0006FDA0

b3x: slot 0 of the game's vtable 0x3ABE4C (it was named Slot1); slot 1 is the shared 0x7F9C0 (ResetSaveFlows).
FUNCTION: 0x0006fda0 ?Slot0@C_vt_003ABE4C@@ (f14 24 -> MATCH: the timer is read and written as the member `view->m_timer` (`view->m_timer += g_timeStep; if (view->m_timer > 3.0f)`), with no `float *timer = &view->m_timer` local: the four sums then load g_timeStep first as the game does (`movss xmm0,[g_timeStep]; addss xmm0,[this+8]`). The sum AND its compare must both go through the member: member everywhere except the four sum/compare pairs, or the pointer local everywhere, stay 24; a block-scope pointer per sum 18; raw `*(float *)((char *)this + 8)` 24; inline helpers (pointer, reference, member Advance, FrameTime()) 24; a `dt` local at the top 88. w27d 325 -> 24 levers: this screen's own LeaveScreen (pad index stored LAST, unlike the shared BeginScreenExit), the blank text in the 0x10 arm, and the result-1 steps 1 and 3 as two arms with the same body (the second copy's uses make the blank-text constant win edi over 2))
Per-frame update while the screen is shown (phase 5): step 0x10 (device not ready) waits for the save
device, then starts the save flows; otherwise the message box's result (0..3) drives the steps, and the
timed steps (0/8: leave after 3 s in an online game, 6: count, 7: 1 s then step 8) run.

## 0x00070400 C_vt_003ABE4C::Func_70400

FUNCTION: 0x00070400 ?Func_70400@C_vt_003ABE4C@@QAEXH@Z
(esc242, from decompdecomp: the body is unchanged; it matches with ddc's driver: a larger SetState
stand-in (a loop before the arg store), plus the Slot1 callees Func_D1660 / BeginScreenExit (SS_PLAY).)
Key handler of the save-confirm screen (this+4 = its step: 2 asks, 3 saves, 6 reports): moves the screen
to the next step and rebuilds the help/message widgets for it.

## 0x000707E0 Screen_EnterState707E0

FUNCTION: 0x000707e0
(esc146: matches once SetHelpOne/SetHelp take `b` as bool, the game's `xor cl,cl`; the textBank
register order came from the driver stand-in taking b on the stack, fixed by a shift-count use of b.)
Enters sub-state `subState` of the load-confirm screen: tears down the message box, help line and the
widget at +0xD80, then rebuilds them for that state. The state is passed in ESI by both callers.

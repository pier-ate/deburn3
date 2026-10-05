p335_fron report
va | size | status | attempts | note
0x000707E0 | 0x1d1 | NONMATCHING | ~8 | Screen_EnterState707E0(int state) (ESI param, switch 0..8). Only diff: cases 8/6/1 (shared tail) load g_textBank->strings via edx/eax/ecx in a different order than the game's eax/ecx/edx. Tried: cached strings local, case order, shared 6/1 case, goto common.
0x00076FD0 | 0x1de | NONMATCHING | ~7 | ForceCompletion(int screen) (DebugMenuAction). Structure/callees right. Game keeps `menu` in ESI in cases 0/1; cases 2/3 scheduling differs; threshold loops index [esi+eax*4-4] where ours walk a pointer.
0x000804D0 | 0x1ef | NONMATCHING | ~8 | C_vt_003ABF44::Slot0. Game: list.pos in ECX (xor ecx,ecx; mov cx; dec ecx) and the 3 SetValue+Func_806D0 tails are NOT merged; ours merges them / different pos load.
0x00080290 | 0x222 | NONMATCHING | 6 | C_vt_003ABF44::Show (now bool). Game: shared zero in EBX, `this` reloaded from [ebp+8]; ours promotes this to EBX. Frame (and esp,-8) reproduced by removing ALIGN_PROVIDER from the driver call and giving Open/Layout/SetValue stand-ins ALIGN_NEED.
Counts: 0 matched / 4 attempted / 4 assigned. No regressions: progress.py on C_vt_003ABF44 (1/3, Func_806D0), C_vt_003ABE4C (1/3), screens_010 (16/18), C_vt_003AC1D0 (1/1).

New rules:
- Show-like aligned (and esp,-8) function whose callees are NEED: do not call it from ALIGN_PROVIDER in the driver; give every aligned callee ALIGN_NEED (incl. a private Open for 0xB9620, SS_OPEN lacks it).
- virtual slot override only emitted in the map if the driver keeps a vtable instance (C_vt_003ABF44 g_screenInst + qualified call) else tryfn says "symbol not found".
- SetHelpOne's byte arg `b` (xor cl,cl at caller) needs the stand-in to use (char)b.

Split corrections: none (extents: 0x707E0 ends 0x709B1, 0x76FD0 ends 0x771AE, 0x804D0 ends 0x806BF, 0x80290 ends 0x804B2: batch sizes include trailing padding).

Merge items:
- include/frontend/screenmgr.h:669 C_vt_003ABF44::Show changed void -> bool (returns true, mov al,1); stand-in in harness/frontend/flow/flowscreen_standins.h updated.
- C_vt_003ABF44::m_data[0x24] should become list (CFeListPos at +8) + CMenuItem items[4] at +0xC (src uses local view SScreenBF44View).
- screens_010.cpp now defines ForceCompletion(int screen) (old extern); activate stand-in removed and replaced with Retire/g_breakerState/g_block73B8A0 stand-ins (screens_010.activate.cpp), g_raceStateStorage enlarged to 0x1400.
- Screen_EnterState707E0(int) is a non-static free function declared locally in C_vt_003ABE4C.cpp (callers 0x6FEE3, 0x70182 are in the same TU, not yet decompiled). C_vt_003ABE4C.drv.cpp got SetHelpOne stand-in + HarnessEntry3.
- g_breakerState.m_override (0x739C6C) is written with the cash value (menu+0x4C): name suspect.

symbols.csv rows:
0x000707E0,Screen_EnterState707E0,function,custom(esi=state),medium,p335_fron,load-confirm screen sub-state switch 0..8
0x00076FD0,ForceCompletion,function,cdecl,high,p335_fron,debug menu FORCE COMPLETION action (screen on stack)
0x000804D0,C_vt_003ABF44::Slot0,function,thiscall,high,p335_fron,input handler of the 4-entry settings menu
0x00080290,C_vt_003ABF44::Show,function,thiscall(this stack ret 4),high,p335_fron,

Context pack gaps: 0x707E0 convention listed only regs[esi] with no note that it is a free function with the state in ESI (callers at 0x6FEE3/0x70182 had to be read); string-table index of `[ecx+0x22fc]` etc. (offset/4) not given; no ready stand-in for C_vt_003AB5C8 SetValue/Open/FreeSprites/Layout; screen_standins.h SS_OPEN lacks ALIGN_NEED.

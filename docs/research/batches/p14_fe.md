p14_fe report
va | size | status | attempts | note
0x00066C00 | 0x37 | MATCH | 2 | C_vt_003AC110::OnMessage; inner `switch (b) { case 2: }` (not `if (b == 2)`) gives mov/sub/jne; session mode via CModeIface::Slot06 at g_session+0x1B8
0x00085590 | 0x162 | MATCH | 4 | C_vt_003ABFE4::Slot0; early-return form with `unsigned short p = pos; if (p) pos = p-1` matches, if/else-chain with `pos != 0 / pos--` did not (hoisted a zero register)
0x00085700 | 0x13c | NONMATCHING | 8 | C_vt_003AC0E0::Activate (this=EBX). Prologue pushes + everything else match; lea esi/ebp (text/ptrs bases) scheduled before the jne instead of after phase store (10 diff lines)
0x00085840 | 0x39 | NONMATCHING | 5 | C_vt_003AC0E0::Slot0; original has `and esp,-8` EBP frame + ESI/EDI saved up front; alignment source unknown (like 0x73AE0)

New matching rules
- Harness HarnessEntry with an aligned local (SS_ALIGNED_FRAME) that calls a custom-convention (this=EBX) function re-homes this on the stack (`push ebx; mov ebx,[esp+8]; ret 4`): same symptom as 0x14ECB0. Keep HarnessEntry unaligned when the target is called with a register this.
- A leaf stand-in IntToWStr needs the real body without PIN_FUNC (screens_021 copy); with PIN_FUNC dst goes on the stack.
- Declaring pointer locals (text/ptrs) before SetCurrentScreen(this) moves the callee-saved pushes above the first jne (otherwise VC7.1 emits the pushes after the Reset block).
- A global (g_textBank) whose load gets hoisted above short stores through this: `CTextBank *volatile *const e = (CTextBank *volatile *)&g_textBank;` in the driver restores the original load position.

Split corrections: none (0x85590-0x85f70 is screens_024; 0x85700 is C_vt_003AC0E0::Activate, called with ebx=0x559ed0 = g_screenMgr+0xB40; 0x85840 is its Slot0, 0x85590 is C_vt_003ABFE4 Slot0 (g_screenMgr+0x2324)).

Merge items (include/frontend/screenmgr.h, class C_vt_003AC0E0): added declarations
    bool Activate(); // 0x85700 (this EBX)
    void Func_85880(int a); // this EAX, ret 4
    void Func_85AC0();      // this EDI
    void Func_85DB0();      // this ESI
Also: pad record at g_onlinePlayers (0x4AE724, stride 0x188) is really g_race.input.pads (CPad, menu.rep[2/3/4/6] = up/down/accept/back); 0x4AED44 = g_race.input.m_b38, 0x4AED45 = padOfPlayer[0]. ctxpack labelled them g_onlinePlayers[...].

symbols.csv rows
0x00066C00,C_vt_003AC110::OnMessage,func,thiscall,likely,p14_fe,virtual slot 0 flow state g_menuFlow+0x1E0
0x00085590,C_vt_003ABFE4::Slot0,func,thiscall,likely,p14_fe,pick-list input handler
0x00085700,C_vt_003AC0E0::Activate,func,custom(this=ebx),likely,p14_fe,
0x00085840,C_vt_003AC0E0::Slot0,func,thiscall,likely,p14_fe,
0x00085880,C_vt_003AC0E0::Func_85880,func,custom(this=eax;ret 4),guess,p14_fe,not decompiled
0x00085AC0,C_vt_003AC0E0::Func_85AC0,func,custom(this=edi),guess,p14_fe,not decompiled
0x00085DB0,C_vt_003AC0E0::Func_85DB0,func,custom(this=esi),guess,p14_fe,not decompiled; sub esp,0x20 + jump table

Pack gaps: pack gave g_onlinePlayers for what are CPad entries; 0x391CB4 table (3 ints 4,6,8) and 0x559f8c (=g_screenMgr.m_s0BFC) had no names; had to find CFeListPos at ABFE4+8 and the SetCurrentScreen/PlayFe*Sound inline helpers myself (grep).
New files: src/frontend/flow/flow_004.cpp, harness/frontend/flow/flow_004.drv.cpp, src/frontend/screens/screens_024.cpp, harness/frontend/screens/screens_024.drv.cpp. progress: flow_004 1/1, screens_024 1/3, no regressions seen in screens_0*/flow_0* filters.

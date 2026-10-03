Report p10_fe  (MATCH = harness evidence only)

va         | size | status      | attempts | note
0x0006DE20 | 0x30 | MATCH       | 1 | LobbyFlowStartGame (g_menuFlow.SetState(kState_928,0))
0x0006E060 | 0x5d | MATCH       | 4 | CLobbyFlowState::JoinResult; switch(1,3) for the dec/sub chain; local info needs a 4-byte lower pad: struct { int pad; SLobbyGameInfo info; }
0x0006DD70 | 0xad | NONMATCHING | 8 | CLobbyFlowState::ApplyResult: state arrives in ECX (orig EDX, result EAX), the m_done store is hoisted above GetGameParams in the orig (needs the real non-aliasing callee body); tried swapped params, dummy param, member, store order, asm clobber stand-in, branch order
0x0008A700 | 0x30 | MATCH       | 1 | FormatTextNumber(dst, textId, float) __stdcall
0x0008A2B0 | 0x3a | MATCH       | 1 | COnlineScreen3ABF84::ApplyDecrease (existing header decl, arg is a row pointer)
0x0008A6B0 | 0x41 | MATCH       | 1 | AllPlayersReady
0x0008A2F0 | 0x48 | MATCH       | 1 | C_vt_003ABF04::Slot3 (virtual, this unused)
0x0008B300 | 0x6e | NONMATCHING | 4 | C_vt_003ABF04::Slot2; harness MATCHES (variants.py) with a dead named CVec2 local = 8-aligned frame inherited from callees in the game; not reproducible with aligned stand-in callees/caller helpers; source kept natural
0x00089FE0 | 0x7e | MATCH       | 1 | COnlineScreen3ABF84::Open(unsigned) (SetCurrentScreen inline)
0x0008A060 | 0x7f | MATCH       | 3 | COnlineScreen3ABF84::SetMask(unsigned __int64); (mask & 0x000001C00020681C) must be one 64-bit expression; D4700/Release stand-ins need aligned locals
0x0008B180 | 0x82 | NONMATCHING | 7 | ResetDetail: only lea ecx/edx register for this+8 differs (2 instr)
0x0008A610 | 0x93 | NONMATCHING | 5 | FeTextBoxSize (cdecl callback): only head schedule differs (4 zero stores vs cmp order)
Matched 7 of 12 attempted/assigned.

New rules
- Virtual/shared slot whose `this` is unused and arg on stack (ret 4, no regs) = slot method (0x8A2F0 = C_vt_003ABF04::Slot3 as well as the family-shared function ABF84::Slot3 calls).
- 4-byte "unused-high-bytes" stack arg pushed as `mov byte [esp+4],1; mov ecx,[esp+4]; push ecx` = a 4-byte struct {uchar on; char pad[3];} by value.
- A local struct passed by pointer that sits at esp+4 with frame 4 larger than its size: wrap as struct { int pad; T info; } (0x6E060).
- 64-bit mask tests: write one expression (mask & 0x000001C00020681Cui64) to get `and eax,lo; and ecx,hi; or`.
- A matched callee's non-aliasing facts matter: a stand-in that calls an opaque g_fp stops the compiler hoisting a store above the call; the real body would allow it (0x6DD70).
- Dead named CVec2 local reproduces the game's `and esp,-8; push ecx` frame (0x8B300) when stand-in callees with aligned locals do not.

Split corrections: none (flow_019 0x6D100-0x6E0C0 and C_vt_003ABF04 0x89FE0-0x8BD20 held the targets). Note 0x8A2F0 and 0x8B300 are C_vt_003ABF04 slots 3 and 2.

Merge items (additions only)
- include/frontend/online/screens_C_vt_003ABF34.h: COnlineScreen3ABF34::Open(int arg) // 0x9EA20 (this=EAX, ret 4)
- include/frontend/online/screens_C_vt_003ABF84.h: COnlineScreen3ABF84::Open(unsigned), SetMask(unsigned __int64), ResetDetail(const COnlinePlayerInput*)
- include/frontend/widgetmgr.h: C_vt_003AB4A8::Func_ECB60(int a, void *b, void *c, void *d, bool flag, const void *e, const void *f)
- new headers: include/frontend/online/lobbyflow.h, include/frontend/online/screens_C_vt_003ABF04.h
- new src: src/frontend/flow/flow_019.cpp, src/frontend/screens/C_vt_003ABF04.cpp; new drivers harness/frontend/flow/flow_019.drv.cpp, harness/frontend/screens/C_vt_003ABF04.drv.cpp
- harness/frontend/screens/C_vt_003ABF04.drv.cpp and src now define COnlineScreen3ABF84::ApplyDecrease; harness/frontend/online/C_vt_003ABF84.drv.cpp also defines a stand-in for it (separate harness, fine; ltcgfull links the src one only)
- 0x9EA20 (the lobby screen at g_screenMgr+0x3810 = 0x55CBA0, typed C_vt_003ABF34 in screenmgr.h but COnlineScreen3ABF34 in the online header): code casts between them.

symbols.csv rows
0x0006DD70,LobbyFlowApplyResult,func,"state=edx result=eax",likely,p10_fe,"CLobbyFlowState::ApplyResult; NONMATCHING"
0x0006DE20,LobbyFlowStartGame,func,"result=eax",likely,p10_fe,"SetState(kState_928)"
0x0006E060,CLobbyFlowState::JoinResult,func,"result=eax this on stack ret 4",likely,p10_fe,""
0x00089FE0,COnlineScreen3ABF84::Open,func,"this=eax ret 4",likely,p10_fe,"becomes current screen"
0x0008A060,COnlineScreen3ABF84::SetMask,func,"this=esi ret 8",likely,p10_fe,""
0x0008A2B0,COnlineScreen3ABF84::ApplyDecrease,func,"this unused ret 4",likely,p10_fe,"add board row"
0x0008A2F0,C_vt_003ABF04::Slot3,func,"thiscall this unused ret 4",likely,p10_fe,"replace board row by key"
0x0008A610,FeTextBoxSize,func,"cdecl callback",likely,p10_fe,"NONMATCHING head schedule"
0x0008A6B0,AllPlayersReady,func,"none",likely,p10_fe,""
0x0008A700,FormatTextNumber,func,"stdcall ret 0xc",likely,p10_fe,""
0x0008B180,COnlineScreen3ABF84::ResetDetail,func,"this=eax ret 4",likely,p10_fe,"NONMATCHING 2 instr"
0x0008B300,C_vt_003ABF04::Slot2,func,"thiscall ret 4",likely,p10_fe,"NONMATCHING alignment frame"
0x0008BD20,BoardShow,func,"stdcall ret 4",guess,p10_fe,"arg = C_vt_003ABF04 screen"
0x0008BFF0,BoardApply,func,"stdcall ret 4 (4-byte flag struct)",guess,p10_fe,""
0x0008AFF0,BoardShow2,func,"none",guess,p10_fe,"called by 0x8B180"
0x0008B370,CompareBoardRows,func,"cdecl",guess,p10_fe,"qsort callback of the 0x4686C0 board"
0x0009EA20,COnlineScreen3ABF34::Open,func,"this=eax ret 4",guess,p10_fe,"screen at 0x55CBA0"
0x000ECB60,C_vt_003AB4A8::Func_ECB60,func,"this stack, a=eax b=ecx, 5 stack, ret 0x18",guess,p10_fe,"widget setup"

Pack gaps
- Pack did not identify that 0x55CBA0..0x55DF50 is the lobby screen (g_screenMgr+0x3810, 0x13B0) so its fields (+0x8, +0x12E0, +0x131C game params, +0x1330, +0x13A8) showed as unnamed globals.
- Pack listed no stand-in for 0xECB60 / 0x8AFF0 / 0x8BD20 / 0x8BFF0 (written in the driver); 8A610 argument roles needed manual decoding of SetPromptText.
- The caller of 0x6DD70/6DE20/6E060 (0x6D4C0) belongs to a state class not yet in headers (placeholder CLobbyFlowState).

Batch p399_fron report

va | size | status | attempts | note
0x000A0EA0 | 0x35f | not-attempted | 0 | TU src/frontend/online/C_vt_003ABF34.cpp is in build/esc/claimed.txt (esc41)
0x00093500 | 0x16 | not a function | 0 | false start: 0x93500 is the middle of `call 0x1be710` at 0x93503 inside 0x932B0 (0x932b0-0x93845). See split corrections.
0x00064580 | 0x322 | NONMATCHING | 6 | C_vt_003AC10C::OnMessage (flow_003.cpp). All instructions match; only block layout differs (see rules).
0x0009FE30 | 0x3b8 | not-attempted | 0 | same claimed TU (C_vt_003ABF34.cpp, esc41)

New matching rules
- 0x64580: eight-ish identical-tail case: a constant used in several arms (state value 3) is only hoisted into ESI (`mov esi,3; sub eax,esi`) if the shared tail is written TWICE in the source (here via a static __forceinline helper called from both case 0x31 and 0x32); uses are counted before the tails merge (confirms R esc17).
- Same 'game keeps the FIRST copy of identical tails' phenomenon as 0x649E0 (FlowPickNext() call after the case-2 arm, ENTER jumps back; open-save-flows tail inside case 0x31, case 0x32 jumps into it): noinline FlowPickNext, goto labels did not change it.
- A member whose this=ESI and 2nd param ECX (0x70400): stand-in must use `g_x = g_y << key` first (shift count pins ECX), read [this+4] before the call and use this twice after.

Split corrections
- 0x93500 is not a function start (inside 0x932B0..0x93845). The ctxpack/split list should drop it (probably a spurious entry in function_starts).
- Batch size notes: 0xA0EA0 is 0x35f (not 0x378); 0x64580 is 0x322 (not 0x39f).

Merge items for header owners
- include/frontend/screenmgr.h: added `void Func_70400(int key);` to C_vt_003ABE4C (0x70400, this=ESI, key=ECX).
- src/frontend/flow/flow_003.cpp externs (placeholder): g_fe_463CE6 (0x463CE6 = g_frontEndRequest+0x6E), g_fe_4D423D (0x4D423D = g_race+0x2D09D), g_saveFlowMaster (CStateMachine), g_fe_46889C. These belong in CFrontEndRequest / CRaceObj / savestate.h.
- flow_003.cpp now sets `__declspec(noinline)` on FlowPickNext (0x64500; still MATCH).
- Harness: harness/frontend/flow/flow_003.drv.cpp now includes ../screens/screen_standins.h (SS_GLOBALS, SS_D4700) and defines Activate/Func_70400/widget stand-ins; no new files.

Proposed symbols.csv rows
0x00064580,C_vt_003AC10C::OnMessage,func,thiscall ret 0x10,likely,p399_fron,load-confirm flow state at g_menuFlow+0x4D8; NONMATCHING block layout
0x00070400,C_vt_003ABE4C::Func_70400,func,this=esi key=ecx,likely,p399_fron,screen at g_screenMgr+0x3174 handles save-confirm result keys 0x2E..0x3C
0x0055C504,g_screenMgr.m_s3174,data,,likely,p399_fron,C_vt_003ABE4C screen (state int at +4 = 0x55C508)

Pack gaps
- Pack listed 0x93500 as a function though it is an instruction-interior address (ctxpack could check decoding from enclosing function).
- Pack lacked the CgsID constants for known states (grep src/ found kStateSlaveReset etc.), and did not say 0x55C504 is g_screenMgr.m_s3174.
- 0x70400 had no decl; no widget stand-ins list for flow_003 (reused harness/frontend/screens/screen_standins.h).

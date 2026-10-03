Batch p5_fe report
va | size | status | attempts | note
0x000B2820 | 0x36 | NONMATCHING | 4 | Slot0 of C_vt_003ABE84 (new src/driver/header). Switch logic fine; game keeps push ebp/and esp,-8 frame, ours has none even with aligned callees and a CScreen* virtual call.
0x000B44D0 | 0x4c | MATCH | 4 | Func_B44D0 (this ESI). Needed 1B9480 stand-in with all stack args pinned + this touch, FC5D0 stand-in reading this fields BEFORE the call (this=EAX).
0x000B4590 | 0xb6 | NONMATCHING | 10 | PollExitPrompt. Whole diff matches except the 0x63B00 stand-in call: byte flag arrives on the stack in our stand-in, DL in the game (fade=EAX,result=ECX,flag=DL).
0x00099B20 | 0x6b | NONMATCHING | 5 | Slot0 of C_vt_003ABECC. Structure + and-esp frame match; our callees take this in ECX, game EAX (mov eax,ecx).
0x00098370 | 0x55 | NONMATCHING | 8 | Slot0 of C_vt_003ABE54. No frame, and 0x988D0 this=EBX not reproducible (stand-in this goes EDI/ECX/stack).
(batch said 0x70 bytes for 0x98370; real size 0x55, per pack.)
Counts: 1 matched / 5 attempted / 5 assigned.

New rules
- A virtual Slot0 called directly on a global object (g.Slot0()) is devirtualised; call through CScreen *s (as C_vt_003ABE14 driver) to keep this=ECX. (Did not by itself produce the and-esp frame for ABE54/ABE84/ABECC.)
- A stand-in that must put `this` in EAX (not ECX) should read this's fields before its first call, not store (int)this (ECX was kept in ECX in 0xFC5D0 until fields were read first).
- A byte flag after two int params (EAX,ECX,DL) is not obtainable by simple stand-ins in my attempts: it falls to the stack as soon as ECX param is used twice; unsolved.
- 0xFC5D0 result is compared `cmp al,1`: write `Func_FC5D0(1) == 1`.

Split corrections: none. (0x63B00 is in "loadscreen.cpp" per pack; it is the non-inlined OnlineScreenBack (g_fe_557A68=result, flag to 0x55927F, phase=4, +0x1EC byte from 0x4AED44 when result<3): fade EAX=&g_feFade, result ECX, flag DL.)

Merge items (headers; additive except noted)
- include/frontend/online/screens_C_vt_003ABE34.h: added members Func_B44D0, PollExitPrompt, Func_B3340, fields m_110/m_37c/m_380 (split of m_pad04, size unchanged), decl `void FeStartScreenBack(CFeFade*, int result, bool flag)` (0x63B00).
- include/frontend/online/screens_C_vt_003ABECC.h: added Func_99B90/99E20/9A0D0/9A3A0/9A8D0 and split m_padec to expose signed char m_f4 (+0xF4).
- include/frontend/online/screens_C_vt_003ABE54.h: added Func_983E0/98680/988D0.
- NEW include/frontend/online/screens_C_vt_003ABE84.h (class COnlineScreen3ABE84); screenmgr.h's opaque C_vt_003ABE84 should become a typedef to it.
- New files: src/frontend/online/C_vt_003ABE84.cpp, harness/frontend/online/C_vt_003ABE84.drv.cpp.
- src C_vt_003ABE34.cpp now includes <xtl.h> (XLaunchNewImageA, LAUNCH_DATA).

Proposed symbols.csv rows
0x000B2820,COnlineScreen3ABE84::Slot0,func,thiscall,medium,p5_fe,virtual slot 0 (phase 5 state dispatch)
0x000B44D0,COnlineScreen3ABE34::Func_B44D0,func,custom(this=ESI),high,p5_fe,starts lobby connection (1B9480) then B3340
0x000B4590,COnlineScreen3ABE34::PollExitPrompt,func,custom(this=ESI),high,p5_fe,exit prompt: launch image 7/9 / logoff / back
0x00063B00,FeStartScreenBack,func,custom(fade=EAX result=ECX flag=DL),medium,p5_fe,non-inlined OnlineScreenBack: sets g_fe_557A68 etc phase 4
0x00099B20,COnlineScreen3ABECC::Slot0,func,thiscall,medium,p5_fe,virtual slot 0
0x00098370,COnlineScreen3ABE54::Slot0,func,thiscall,medium,p5_fe,virtual slot 0
0x0031AAD1,XOnlineFn_31AAD1,func,stdcall,low,p5_fe,XONLINE wrapper (mov ecx,[0x41CC7C]; jmp 31B46C) called with 0
0x00210CC0,SessionHelper_210CC0,func,cdecl,low,p5_fe,game helper (and esp,-8; sub esp,0xC00) args (g_netSession+0x9344 value,0)

Pack gaps
- Callee 0x983E0/0x988D0/0x9A8D0 "regs[edi/ebx]" were real callee-saved inputs only for 983E0 (EDI) and 988D0 (EBX); for 9A8D0/9A3A0 ebx/edi are internal (ignore).
- Pack did not say 0x63B00's role; no decl of XLaunchNewImageA usage example for src (use <xtl.h> + PIN_FUNC stand-in).
- Pack listed 0x57BCC4 as g_netSession.m_sessionMsgs[2298] (out of range, array has 20); it is untyped padding at +0x9344.
- Transient compile error seen once in include/audio/musicplayerdata.h(101) (another agent editing it); retry fixed.

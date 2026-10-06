Batch p364_fron report

va | size | status | attempts | note
0x000C4170 | 0x250 | NONMATCHING | 7 | Func_C4170 (now bool). Frame, flow, strlen/FormatTitleText/Alloc/SetPromptText calls, pos/pivot locals match (declare pivot before pos). Differs: inlined AddChild + FeResetRect node stores come out size/colour first, pos last (game pos first, ascending, xmm1 zero); g_feTextureId loaded before the two byte stores (game after).
0x000C1970 | 0x253 | MATCH | 2 | Func_C1970: unrolled-by-loop 10x (short 0x22 / long 0x80 text rows from g_feTextHeap), tail jmp to Func_C1BD0 (declared member, this=EAX, mode stack, ret 4; stand-in in driver, uses `this` once before the call so it stays EAX)
0x0006D100 | 0x21F (not 0x254) | NONMATCHING | 7 | C_vt_003AC1A8::OnMessage. Frame (and esp,-8 needs ALIGN_NEED in 98E80, Activate, 995F0 stand-ins + CONV_ALIGN_NEED), dispatch, jump table, all calls match. Differs: state-1 arm's four tour stores are scheduled differently (loads/stores/pushes interleave).
0x0006DAC0 | 0x254 (not 0x2ad) | NONMATCHING | 3 | CLobbyFlowState::HandleResult(int result) (this=EAX, result=ECX). Game pushes ebx/ebp/esi/edi at entry (sub esp,0x44), ours shrink-wraps ebx/ebp (sub 0x40). Bodies look identical.

Counts: 1 matched / 4 attempted / 4 assigned.

New matching rules
- A tail `jmp` to a member (this=EAX, stack arg, ret 4) needs the callee stand-in to read `this` once only BEFORE its call (a later use gives `this` ESI and a push/call instead of the jmp) (0xC1970 -> 0xC1BD0).
- Local CVec2 pairs passed by pointer: store order follows declaration order (pivot declared before pos gave game order in 0xC4170).
- A byte flag living just below an out-struct in the game's frame (`[esp+0x17]` under info at +0x18) = `struct { char pad[3]; bool found; SLobbyGameInfo info; }`, flag in memory.
- Non-LTCG library calls (LobbyApiDestroySession/Logout) in a driver: put the stand-ins in a .nogl.cpp (flow_019.lobbyapi.nogl.cpp) or LTCG defers the `add esp` pops across later calls.
- and esp,-8 provider frame for a state OnMessage with only one real aligned callee: add ALIGN_NEED() to two more callee stand-ins (Activate, 0x995F0) plus CONV_ALIGN_NEED() in the body (4 W).

Split corrections
- 0x6D100 function ends at 0x6D31F (0x21F bytes), jump tables follow at 0x6D320/0x6D338 (not code). 0x6DAC0 ends at 0x6DD13 (0x254 bytes), tables at 0x6DD14/0x6DD40.
- The batch sizes (0x254 / 0x2ad) were the distance to the next entry including tables.

Merge items (header owners)
- include/frontend/C_vt_003AB4B0.h: Func_C4170 now `bool` (was void); updated stand-in harness/frontend/screens/C_vt_003ABE6C.drv.cpp.
- include/frontend/C_vt_003AB540.h: ADDED `void Func_C1BD0(int mode);` (0xC1BD0, this=EAX, ret 4, not yet decompiled).
- include/frontend/online/lobbyflow.h: ADDED CLobbyFlowState::HandleResult(int) (0x6DAC0), `void __stdcall OpenOnlineScreen98E80(void *screen, void *request)` and `void __stdcall OpenOnlineScreen995F0(void *request, void *screen, bool flag)` (placeholder names; 0x98E80 / 0x995F0 are screen-open functions, each takes the request block g_screenMgr.m_s4BFC+4 = 0x55DF90).
- New harness files: harness/frontend/widgets/C_vt_003AB4B0.prompt.cpp, harness/frontend/flow/flow_019.lobbyapi.nogl.cpp.
- src/frontend/flow/flow_019.cpp uses extern bool g_fe_463C67 (0x463C67), extern unsigned char g_fe_564900[] (= &g_screenMgr.m_sB570, screen C_vt_003ABECC), extern CVec4 g_fe_4A32C0 / float g_fe_570510 (src/.../C_vt_003AB4B0.cpp).

Proposed config/symbols.csv rows
0x000C4170,C_vt_003AB4B0::Func_C4170,func,this=esi,likely,p364_fron,set-up of the two caption sprites (returns bool); NONMATCHING store order of inlined AddChild
0x000C1970,C_vt_003AB540::Func_C1970,func,this=eax mode=stack ret 4 (tail jmp 0xC1BD0),likely,p364_fron,gives the ten text rows buffers from g_feTextHeap; MATCH
0x000C1BD0,C_vt_003AB540::Func_C1BD0,func,this=eax mode=stack ret 4,likely,p364_fron,set-up of the text-box widget (not decompiled)
0x0006D100,C_vt_003AC1A8::OnMessage,func,this=ecx ret 0x10,likely,p364_fron,keyboard-result state of the online lobby (slot 0)
0x0006DAC0,CLobbyFlowState::HandleResult,func,this=eax result=ecx,likely,p364_fron,acts on lobby screen result codes 0..0x2C
0x00098E80,OpenOnlineScreen98E80,func,__stdcall (screen request) ret 8,low,p364_fron,opens an online screen with the request block at g_screenMgr.m_s4BFC+4
0x000995F0,OpenOnlineScreen995F0,func,request=eax screen+flag stack ret 8,low,p364_fron,opens C_vt_003ABECC (0x564900) with a request block
0x00463C67,g_fe_463C67,data,,low,p364_fron,bool set to 1 by 0x6DAC0 after logging out of the lobby
0x00564900,g_screenMgr.m_sB570,data,,high,p364_fron,= g_screenMgr+0xB570 (C_vt_003ABECC); bytes +0x701/+0x702 cleared by 0x6D100
0x0055DF90,g_screenMgr.m_s4BFC+4,data,,medium,p364_fron,request block (0x3C bytes) of the keyboard/password screens; fields +8 mode, +0xC track lo, +0x14 mode id, +0x18 flags, +0x1F byte, +0x20 track hi, +0x24/+0x28 event

Context pack gaps
- Pack gave no declarations/owners for 0x98E80 and 0x995F0 (src/frontend/online/online_002.cpp listed as TU but no such file); had to read the asm and infer the signatures.
- Pack did not say that Func_C1BD0 (0xC1BD0) is the tail-jump target's convention (this=EAX, ret 4) and its alignment frame; no stand-in existed.
- g_screenMgr member for constants 0x55DF8C (m_s4BFC), 0x55CBA0 (m_s3810), 0x564900 (m_sB570), 0x55DE80 (m_s3810+0x1270) not mapped to members; had to compute 0x559390 + offset.
- convprobe listed edi as a live-in of CNetSession::Func_1B81B0 (0x1B81B0) though the call sites never set it (probably a `push edi` read).
- tryfn.py prints the whole TU's diff once per run; with two targets in one TU the status line per function is easy to miss (grep the 0x... line).

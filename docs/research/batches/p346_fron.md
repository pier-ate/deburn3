Batch p346_fron report
va | size | status | attempts | note
0x00080DE0 | 0x210 | MATCH | 4 | C_vt_003ABF5C::Slot0 (car-pick screen update). Needed SetSelection's 3rd param as int (not bool), store order flag-before-timer, EntryFlag stand-in must not use `this` after its call.
0x000A52F0 | 0x210 | NONMATCHING | 6 | OnlineTermsShow(screen,name,tag,flag). Game keeps zero in EBX and re-reads [ebp+8] (screen) at start and end; ours holds screen in EBX so zeros become immediates. Tried CONV_STACK/CONV_STACK_ASM(screen), separate casts, volatile param (changes mangled name).
0x0006E730 | 0x1F2 | NONMATCHING | 2 | C_vt_003AC164::OnMessage. Only difference: game has two identical `push ecx; call 0x6EBA0` blocks (modes 3 and 4); ours merges them (3-target table, 15 bytes shorter). Rest of listing agrees.
0x000A5500 | 0x25F | MATCH | 3 | COnlineScreen3AC0C0::Slot0. `case 0: return;` (not break) in both status switches gives the `sub eax,ebx; je exit` form with the EBX zero constant.

New rules
- A switch arm written `case 0: break;` is dropped; `case 0: return;` keeps `sub eax,K; je exit` and (with several zero uses) the EBX zero constant (0xA5500).
- A stack-passed pointer param used in two separate regions is kept in EBX by our build even when the game re-reads it: unsolved (0xA52F0).
- A stand-in with `this` used after a call puts `this` in ESI (callee-saved); use it only once, first, to keep EAX.

Split corrections
- 0x6E730 size is 0x1F2 (ends 0x6E922, then 0x6E924/0x6E934 jump tables), not 0x214. 0xA5500 size is 0x25F (ends 0xA575F, table at 0xA5760).

Merge items
- include/frontend/C_vt_003AB4E8.h + src/frontend/widgets/carstats.cpp: SetSelection(CgsID id, int c) (was bool c): the game pushes SlotIndex's int unchanged. Stand-ins updated (carstats.drv.cpp passes `a != 0`, still fine).
- include/frontend/online/screens_C_vt_003AC0C0.h: pad04 split into m_04 (text heap slice), m_name, m_tag, m_flag (offsets unchanged, offsetof(m_state)==0x11 checked); added PollTermsText() (0xA5AA0, not decompiled).
- src/frontend/flow/C_vt_003AC170.cpp + harness C_vt_003AC170.drv.cpp: OnlineTermsShow now returns bool (game returns mov al,1); declaration and stand-in updated.
- OnlineTermsShow (0xA52F0) is defined in src/frontend/online/C_vt_003AC0C0.cpp, a __stdcall free function taking C_vt_003AC0C0* (g_screenMgr.m_s6C3C); it should be a COnlineScreen3AC0C0 member with CONV_STACK_THIS at final-link time.

Proposed symbols.csv rows
0x000A52F0,OnlineTermsShow,func,stdcall screen+3 stack ret 0x10,likely,p346_fron,sets up the terms-of-service screen at g_screenMgr+0x6C3C; callers 0x6E0C0 0x6E4C0
0x000A5AA0,COnlineScreen3AC0C0::PollTermsText,func,this=eax,likely,p346_fron,state 10 poll of the terms screen (not decompiled)

Context pack gaps
- Pack lacked Ghidra pseudo-C for these functions (disassembly only); fine.
- Pack did not say 0x55FFCC is g_screenMgr.m_s6C3C / OnlineTermsShow already declared in C_vt_003AC170.cpp (found by grep).
- 0x559F8C is g_screenMgr.m_s0BFC, 0x5560F0 is both g_feLobby and g_widgetMgr.m_w61C0 (pack shows only one name).
- 0xA52F0 pack said "ret 0x10, no register inputs" but did not mention the 4 args are screen/name/tag/flag.

Batch p387_fron report

va | size | status | attempts | note
0x000A76D0 | 0x325 | NONMATCHING | 7 | written; conventions of ListPlayers/Vfn17/Release/D4700 match, pad loops and tails match; only register roles of the shown/pos clamp block differ (game shown=EAX, pos=CX and reloads m_gameList.pos for Style())
0x000A7A00 | 0x334 (batch said 0x348) | NONMATCHING | 3 | written incl. jump table cases 0-4; game keeps zero in EBX and constant 3 in EBP and pushes 4 regs at entry; ours uses immediates
0x000C8F10 | 0x2F5 (batch said 0x327) | NONMATCHING | 3 | FeTitleSetStyle written (bool __stdcall); cases 0-2/4/6-9/10-12/14 follow the disassembly; XMM numbering (zero XMM4/extra XMM5 vs ours XMM3/XMM4) and store schedule differ
0x000B2860 | 0x32E | not-attempted | 0 | TU src/frontend/online/C_vt_003ABE84.cpp is in build/esc/claimed.txt (esc35), skipped as instructed

New matching rules / observations
- A stand-in Release (0xD5AD0) that is a pure leaf (1 << this) lets LTCG keep a value in EDX across it; the real body clobbers EAX/EDX. A clobber that keeps ECX: `x = 1 << (int)this; y = g_a / g_b;` (idiv clobbers EAX+EDX). With it A7A00 flags move to callee-saved regs like the game.
- A thiscall stand-in with stack args gets `this` in EAX unless PIN_METHOD is used (CLobbyClient::ListPlayers); with PIN_METHOD ECX matches the game. Virtual Vfn17 devirtualised direct call worked without PIN_METHOD once `this` was used first.
- A stand-in used in the middle of an XMM-live range must be a leaf with no g_fe_clob call when the game keeps a float in XMM5 across it (0xC8710 FeTitleEventTextId): the clobber stand-in spilled `extra` into the param slot.
- Func_A76D0: `if (p && p->menu.rep[kMenuUp].pressed)` offsets 0x28/0x34 = rep[2]/rep[3] (Up/Down); early `return`s skip the final Style(pos)=g_feColourSelected store, only fall-through paths reach it.

Split corrections
- 0xA7A00 ends at 0xA7D33 (jump table at 0xA7D34, 5 dwords), size 0x334 not 0x348. 0xC8F10 ends at 0xC9204, jump tables at 0xC9208 (8 dwords) and byte-index table 0xC9228 (15 bytes); size 0x2F5 not 0x327.

Merge items (header owners)
- include/frontend/widgetmgr.h etc: none changed. New externs declared locally in src/frontend/widgets/C_vt_003AB490.cpp (g_fe_5707B0/5707EC/570748/570798/5707A8/5707BC/5707FC, g_feTitleIconIdx @0x3EBC52, g_textBank2 @0x4D5330, FeTitleEventTextId 0xC8710, SetupTextSprite prototype): move to include/frontend/fetitle.h.
- FeTitleSetStyle is now `bool __stdcall` (game returns AL=1) in C_vt_003AB490.cpp, but src/frontend/screens/C_vt_003ABE6C.cpp:29 and screens_026.cpp:181 declare the same address as `void __stdcall Func_C8F10`; make them call FeTitleSetStyle/bool and update their stand-ins (harness/frontend/screens/C_vt_003ABE6C.drv.cpp:73).
- Harness: removed `#define ONL_REL_AB5D0` from harness/frontend/online/online_004.drv.cpp (Release stand-in now in online_004.a76d0.cpp, clobbers EAX/EDX); removed the drv stand-ins of Func_A7A00/Func_A76D0 (real now); removed the FeTitleSetStyle stand-in from harness/frontend/widgets/C_vt_003AB490.drv.cpp. New files: harness/frontend/online/online_004.a76d0.cpp, harness/frontend/widgets/C_vt_003AB490.c8f10.cpp. Hand-check: HarnessEntry in C_vt_003AB490.drv.cpp now also calls FeTitleSetStyle.
- Func_A7A00 stand-in/real: menu item field `enabled` (+4) is true when the item is disabled in the game's use (accept is ignored when it is non-zero); rename in CMenuItem.

Progress: online_004 13/25 matched (no regression; +2 new unmatched), C_vt_003AB490 4/10 matched (no regression; +1 new unmatched).

Proposed config/symbols.csv rows
0x000C8F10,FeTitleSetStyle,function,stdcall,medium,p387_fron,title widget activate by type; returns true; nonmatching
0x000C8710,FeTitleEventTextId,function,cdecl,low,p387_fron,returns text id (10 = none); not decompiled
0x003EBC52,g_feTitleIconIdx,data,,low,p387_fron,signed char icon index per title type 6-9
0x004D5330,g_textBank2,data,,medium,p387_fron,text bank after g_textBank (CRaceObj+0x2E190)
0x000A76D0,COnlineScreen3ABDF4::Func_A76D0,function,custom EBX this,medium,p387_fron,game list refresh+pad handling
0x000A7A00,COnlineScreen3ABDF4::Func_A7A00,function,custom EAX this,medium,p387_fron,main menu accept/back/up/down

Context pack gaps
- Pack listed C_vt_003ABE84 (0xB2860) even though esc35 claimed it; the claim check should be applied at pack generation.
- Pack gave no stand-in for CLobbyClient::ListPlayers/Vfn17, LobbyListUpdate/Count (only list.cpp from a different TU), and no hint that 0xC8F10 is already named FeTitleSetStyle in its own TU (the "Func_C8F10" name lives in other TUs' declarations).
- 0x4D5330 is the second text bank (g_textBank+4), shown as g_race+0x2E190 lapCounter in the pack.

Batch p355_fron report

va | size | status | attempts | note
0x000B0E50 | 0x228 | NONMATCHING | 8 | COnlineScreen3ABF9C::Func_B0E50. Everything matches except the last list stores: game loads w[ef8], adds w[ef0], stores ee0 then ee2 (from AX); ours loads ef0 first and stores ee2 before ee0. tried: store order swap, short/ushort/int forms, rows local. Permuter candidate.
0x000B3C40 | 0x1ff (batch said 0x228; table at 0xB3E40 follows) | MATCH | 3 | COnlineScreen3ABE34::Func_B3C40
0x00079360 | 0x22d | MATCH | 2 | C_vt_003AC0F8::Func_79360
0x00079DB0 | 0x233 | NONMATCHING | 8 | PickRandomTrackAInRegion(int region) (__stdcall, returns CgsID EDX:EAX; PickRandomTrackA with a region filter). Only count/n vs i stack slots swapped ([esp+0x10]/[esp+0x14]), the same unsolved issue as PickRandomTrackA 0x79BF0. Separate name buffer per loop (nameA/nameB) is needed for the buffers to match. Permuter candidate.

New matching rules
- Switch arms with shared sound/leave code in two arms (0xB3C40 groups 2/7/8/9 and 1): the game's jump threading into a single copy comes from `case 2..: if (r==0||r==4) goto backSound; return;` plus, in the later arm, early-return form `if (A) {..; return;} if (!B) return; backSound: <shared block>`. The same shared block written inline in each arm or in an else-if arm gave different layouts.
- CgsID copied into a member and then passed by value (0x79360): `CgsID *ev = (CgsID*)(p+0x10); *ev = list[sel]; track = GetEventTrack(*ev);` matches (register order lo=ECX/hi via EDX copy); a local CgsID copy does not.
- A vtable call on a global (g_netSession.m_lobby.GetRequestStatus()) needs `CLobbyClient *lobby = &g_netSession.m_lobby; lobby->...` (esi=this copy ordering), and arms of `switch(status)` written case 2 then case 1 reproduce `dec eax; je` chain with arm 1 last.
- `view->pos = own - *first - 2; view->count = 5;` (plain int expression, pos stored first in source) gives `sub di,[mem]; mov word [count],5; sub edi,2; mov [pos],di`.
- Inline-asm Max (core/maths.h) reproduces the MMX select in 0xB0E50 with Max(old, new).

Split corrections
- 0xB3C40: ends at 0xB3E3F (0x1ff bytes), the jump table 0xB3E40-0xB3E67 follows; batch size 0x228 includes the table plus padding.

Merge items (header owners)
- include/cg1/lobbyclient.h: added `int RankQueryFunc_21AD80(RankQueryT *query, int a, int b);` (0x21AD80, placeholder name, cdecl, called (q, 0, -0x5B)).
- include/frontend/online/screens_C_vt_003ABF9C.h: added `bool __stdcall Func_B1EA0(COnlineScreen3ABF9C *screen, int first);` (0xB1EA0, not decompiled, placeholder name).
- src/frontend/screens/C_vt_003AC0F8.cpp now also includes audio/sfxplayer.h, game/raceobj.h, frontend/fecommon.h, frontend/online/screens_C_vt_003ABF34.h.
- Harness: removed the Func_B0E50 stand-in from harness/frontend/online/C_vt_003ABF9C.slot0.cpp, the Func_B3C40 stand-in from C_vt_003ABE34.drv.cpp, the Func_79360 placeholder from C_vt_003AC0F8.drv.cpp. New stand-in file harness/frontend/online/C_vt_003ABF9C.b0e50.cpp (FindOwnRankEntry real body, RankQueryGetFlags, RankQueryFunc_21AD80, Func_B1EA0). Added CInput Menu* / Play / Func_141400 / GetEventTrack stand-ins to the C_vt_003AC0F8 driver and CXNetLink::Func_1B6640 to the C_vt_003ABE34 driver.
- Progress check: C_vt_003ABE34 4/10 (was 3), C_vt_003ABF9C 4/9 (was 4), C_vt_003AC0F8 5/9 (was 4); no regressions.

Proposed config/symbols.csv rows
0x00079DB0,PickRandomTrackAInRegion,function,stdcall,medium,p355_fron,PickRandomTrackA with a region filter; CgsID in EDX:EAX; callers 0x790E4 0x79732
0x0021AD80,RankQueryFunc_21AD80,function,cdecl,low,p355_fron,rank query helper called (q; 0; -0x5B) from Func_B0E50; stores to m_start fields
0x000B1EA0,Func_B1EA0,function,stdcall,low,p355_fron,ABF9C rank list fill (screen; first row); and esp,-16 frame; returns bool

Context pack gaps
- Func_B0E50's pack did not list the MMX max (inline asm Max) in the callees; found by reading the disassembly.
- 0xB3C40 pack size (0x228) disagreed with the disassembly extent (0x1ff); the jump table dword entries were not decoded in the pack (xbedata --as ptr needed).
- 0x79DB0 pack showed no name (it is the region sibling of PickRandomTrackA / PickRandomTrackInRegion at 0x9ADB0 in C_vt_003ABECC.cpp); a near-twin lookup by structure would have saved time.

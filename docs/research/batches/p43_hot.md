p43_hot report

va | size | status | attempts | note
0x000284E0 | 0x281 (task said 0x2b8) | NONMATCHING (compiles, full body) | 2 | C_vt_003A9EA0::V02 in src/gamemodes/gamemodes_011.cpp. Orig hoists 13 into ESI at entry (cmp eax,esi) and 1 into EBX across blocks (Func_2A060(true,true) = mov ebx,1/push ebx/mov al,bl; flag stores; g_73B8A8 compare); ours uses immediates. Not tuned further.
0x00027DE0 | 0x398 (task said 0x3dc) | NONMATCHING (compiles, full body) | 1 | C_vt_003A9280::V02 in gamemodes_009.cpp, same shape. case 16 placed before case 15 (table block order).
0x0002B690 | 0x458 (task said 0x494) | NONMATCHING (compiles, full body) | 1 | C_vt_003A98A0::V02 (state at +0x68) in gamemodes_013.cpp. Pre-dispatch if / else-if chain returns directly after posting (state 12).
Counts: 3 assigned, 3 attempted, 0 matched. Per-TU: gamemodes_011 5/8 (was 5/7 + V02), gamemodes_009 10/12, gamemodes_013 58/69 (was 58/68), gamemodes_012 and _014 still 1/1.

New rules / findings
- 0x154110 is the out-of-line CMusicPlayer::SetMode (eax=mode, ecx=this); declared as CMusicPlayer::SetModeOol(int) in audio/musicplayer.h. The three V02s call it with 4 and 5.
- 0x2A060 stand-in: a=AL copied to BL needs `g_v02s = a;` early plus `__asm xor ebx, ebx` at the end (convprobe SAME). Without the asm the param arrives directly in EBX.
- Slot 59 of the mode (+0xEC) takes the slot 57 (GetQueryValue) result: CModeIface::Slot59(int); slot 57 args = (m_localPlayerId, &g_block73B8A0, &out).
- g_race.current (0x4D5370) is the same address the pack calls g_session; the V02s use g_race.current->GetLapCount() (slot 6) and V62() (slot 62), V62 first.
- 0x64B304/0x64B308 are g_snapshot.f7c / f80 (0x64B288 + 0x7C / 0x80).
- 0x4AE766 = g_onlinePlayers[active] + 0x42 (short cleared in the "front end ready" state); 0x73C9A9 = racerPool[0] + 0x27D9 (byte set to 1).
- State tables: 0x3A9EA0 states 0..13 (end 13), 0x3A9280 0..17 (end 17), 0x3A98A0 0..15 (end 15, state at +0x68).

Split corrections
- Sizes in the task are the table-inclusive guess; real ends are 0x28761 (V02 9EA0), 0x28178 (9280 V02, jump table 0x28178-0x281BB), 0x2BAE8 (98A0 V02, jump table 0x2BAE8-0x2BB23).

Merge items (include/ additions made; existing declarations untouched)
- include/gamemodes/modec.h: CModeIface gained Slot38..Slot59(int); Func_2A180 (__stdcall, mode on stack), Func_2A720, Func_2AD10 (mode in EBX), struct CNetMsgCarEvent (identical definition to src/net/net_007.cpp; ODR-safe, the two TUs never include both).
- include/gamemodes/gamemode.h: C_vt_003A98A0::V02 override declared.
- include/audio/musicplayer.h: CMusicPlayer::SetModeOol. include/net/netsession_min.h: CNetSession::Func_FCB90 (this=EAX).
- Not yet decompiled and still stand-ins only: 0x2A180, 0x2A720, 0x2AD10 (all TU gamemodes_013), 0xFCB90 (netsession.cpp).
- Harness: new harness/gamemodes/modec.v02.standins.h (callee/global stand-ins, HAVE_V02_* guards), moderules.standins.h gained HAVE_M98_V02 stand-in; drivers 009/011/013 updated (011's old C_vt_003A9EA0::V02 stand-in removed; 009 defines HAVE_MODEC_V02; 013 defines HAVE_M98_V02).
- ltcgfull: needs globals g_hudHidden (0x73BACA), g_eventRequest (0x463AF0) etc. as before; nothing new beyond Func_2A180/2A720/2AD10/FCB90 definitions.

Proposed symbols.csv rows
0x000284E0,C_vt_003A9EA0::V02,function,thiscall,medium,p43_hot,online group C state machine (virtual slot 2)
0x00027DE0,C_vt_003A9280::V02,function,thiscall,medium,p43_hot,online group C state machine (virtual slot 2)
0x0002B690,C_vt_003A98A0::V02,function,thiscall,medium,p43_hot,online group C state machine (virtual slot 2; state at +0x68)
0x00154110,CMusicPlayer::SetModeOol,function,custom(eax=mode ecx=this),medium,p43_hot,out-of-line copy of SetMode
0x0002A180,Func_2A180,function,stdcall,low,p43_hot,lobby step; mode on the stack ret 4; returns bool
0x0002A720,Func_2A720,function,cdecl,low,p43_hot,front end ready check; returns bool
0x0002AD10,Func_2AD10,function,custom(ebx=mode),low,p43_hot,snapshot received check; changes EBX
0x000FCB90,CNetSession::Func_FCB90,function,custom(eax=this),low,p43_hot,per-state session upkeep before leaving the race

Context pack gaps
- Pack sizes were wrong (jump table included); pack named 0x4D5370 g_session but it is g_race.current.
- Pack lists 0x154110 as "?": it is SetMode out of line. 0x2A180/0x2A720/0x2AD10/0xFCB90 had no decl.
- Pack did not say that moderules.standins.h lacks a V02 stand-in for C_vt_003A98A0 (other drivers 012/014 link through it).
- tryfn took >120 s per run (a second concurrent run doubled the time).

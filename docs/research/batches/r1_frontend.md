# r1_frontend (Opus small batch): C_vt_003ABF34 6/12 (TU 20/30). Expensive: ~82k tokens/match; functions 0x6C-0x1BC.
Rules:
- A stand-in that uses its pointer argument after an opaque call puts it in ESI; IntToWStr's stand-in must return a sink value.
- Widget stand-ins routed through one helper need that helper address-taken (PFN global), or this lands in EAX.
- `x > -1` gives cmp/jle; `x >= 0` gives test/jl.
- A volatile bool local gives a stack-homed flag byte.
- Use `if (a==b) return true; return false;` for an AL-only bool return.
- Local declaration order sets the load order from stack structs.
- `inline` in the .cpp plus `#pragma inline_depth(0)` placed in the driver after the stand-in includes keeps both inlined and out-of-line copies.
- CVec4::operator= is inlined or called depending on function size; no per-statement control.
Merge items:
- CNetMsgVoiceState should move from net_008.cpp to net/netmsg.h.
- CNetPlayer fields: +0x4B0, +0x4D8 vehicle CgsID, +0x4E8, +0x5D8 lag, +0xC58, +0xC6C, +0xC7C.
- 0xFD660 is declared twice (IsGameOwner / Func_FD660).
- 0x57BB38/0x57BC20/0x57BC24 = g_netComms(0x57392C).m_voip/m_voiceMode/m_voiceModeWanted.
0x000A4790,OnlineIconSize,func,cdecl,matched,src/frontend/online/C_vt_003ABF34.cpp,row icon size callback
0x000A1450,COnlineScreen3ABF34::Func_A1450,func,"this=eax",matched,src/frontend/online/C_vt_003ABF34.cpp,
0x000A1870,COnlineScreen3ABF34::Func_A1870,func,"this=eax",matched,src/frontend/online/C_vt_003ABF34.cpp,
0x000A2760,COnlineScreen3ABF34::SetRowValue,func,"row=eax value=ecx this=edi flagB=bl ret 4",matched,src/frontend/online/C_vt_003ABF34.cpp,
0x000A3C40,COnlineScreen3ABF34::Func_A3C40,func,"this=eax ret 0xc",matched,src/frontend/online/C_vt_003ABF34.cpp,vehicle class limit check
0x0009ED10,COnlineScreen3ABF34::Func_9ED10,func,"this=ecx code=eax",matched,src/frontend/online/C_vt_003ABF34.cpp,
0x000A2640,COnlineScreen3ABF34::SetRowLabel,func,"row=eax name=edx this=edi flagB=bl ret 4",likely,src/frontend/online/C_vt_003ABF34.cpp,NONMATCHING
0x000A2AE0,COnlineScreen3ABF34::SetRowBars,func,"row=eax this=ecx level=esi",likely,src/frontend/online/C_vt_003ABF34.cpp,NONMATCHING
0x000A1560,COnlineScreen3ABF34::Func_A1560,func,"this=eax",likely,src/frontend/online/C_vt_003ABF34.cpp,NONMATCHING
0x000A16E0,COnlineScreen3ABF34::Func_A16E0,func,"this=stack ret 4",likely,src/frontend/online/C_vt_003ABF34.cpp,NONMATCHING
0x000A2C20,COnlineScreen3ABF34::ClearRow,func,"row=eax this=esi",likely,src/frontend/online/C_vt_003ABF34.cpp,NONMATCHING
0x0009FA60,COnlineScreen3ABF34::Func_9FA60,func,"this=stack ret 4",likely,src/frontend/online/C_vt_003ABF34.cpp,NONMATCHING voice upkeep
0x001BC900,CLobbyClient::Func_1BC900,func,"this=ecx ret 8",likely,,lobby vtable slot 50
0x000FD6B0,CNetSession::Func_FD6B0,func,"this=eax",likely,,
0x001B7E70,CNetSession::FindPlayer,func,"this=edi id=ebx",likely,,
0x00104790,CNetComms::ForEachTalker,func,"this=edi ret 8",likely,,
0x000ED680,SizeFeIconRow,func,cdecl,likely,src/frontend/widgets/widgets_009.cpp,
0x004054B0,g_feRowColours,data,,likely,,CVec4[3]
0x00557890,g_feColourSelected,data,,likely,,g_feFade+0x10
0x004AE724,g_onlinePlayers,data,,likely,,stride 0x188

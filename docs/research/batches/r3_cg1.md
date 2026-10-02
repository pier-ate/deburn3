# r3_cg1 (Opus small batch): 11/12; C_vt_003AC6F8 now 57/69. NONMATCHING 0x1BC250 RequestNews (EDX/EAX register swap, 5 lines)
Rules:
- A virtual slot reached only through the vtable keeps this=ECX; in the harness give it a non-virtual placeholder and PIN_METHOD it.
- Write an if/else that repeats a whole Send call per branch as two full branches; a ternary folds the tails.
- One wrapping `if (cond) { loop; ... return true; } return false;`, not guard clauses (0x1B9B40).
Merge items: ListBuddies/RequestNews/SendChat/Func_1BAF70 go into virtual slots 37/39/48/13 of CLobbyClient; Vfn45 is GetGameInfo.
0x001B8DE0,CNetMsgPairTable::Reply,func,"this=edi enable=bl xmm0 stack[stamp] ret 4",likely,r3_cg1,"answers pending request pairs"
0x001B8FD0,LobbyParseInts3,func,"out=ebx str=eax",likely,r3_cg1,"three comma-separated ints or -1"
0x001B90F0,LobbyPushCallback,func,cdecl,likely,r3_cg1,"'kick' REASON / 'news' BUDDY_URL+BUDDY_PORT"
0x001B9180,LobbyDiscCallback,func,cdecl,likely,r3_cg1,"'disc'"
0x001B9B40,CLobbyClient::CheckKicked,func,"this=esi",likely,r3_cg1,
0x001BA050,CLobbyClient::CheckSelfListed,func,"this=esi",likely,r3_cg1,
0x001BAF70,CLobbyClient::Func_1BAF70,func,"this=ecx",likely,r3_cg1,"vtable slot 13: gdel (owner) or glea"
0x001BC090,CLobbyClient::ListBuddies,func,"this=ecx ret 8",likely,r3_cg1,"vtable slot 37"
0x001BC250,CLobbyClient::RequestNews,func,"this=ecx ret 0xc",likely,r3_cg1,"vtable slot 39; NONMATCHING"
0x001BC820,CLobbyClient::SendChat,func,"this=ecx ret 4",likely,r3_cg1,"vtable slot 48"

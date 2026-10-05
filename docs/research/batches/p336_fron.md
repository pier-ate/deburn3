p336_fron report
va | size | status | attempts | note
0x00080BD0 | 0x202 | NONMATCHING (not built) | 0 | body written under #if 0 in src/frontend/screens/C_vt_003ABFB4.cpp; no harness stand-ins for 14 callees; game returns bool (mov al,1), flowscreens.h declares CExtrasCredits::Show void
0x0006DE50 | 0x205 | NONMATCHING | 3 | CLobbyFlowState::ShowLobbyCar (stdcall-like, this on stack). Logic and block order agree; game keeps zero const in EBX (cmp byte,bl; push ebx x3) and mode in EDI, ours uses immediates
0x00095F10 | 0x206 | NONMATCHING | 5 | Activate: game this=EAX copied to EBX (EBX reused for SetHelp's help); our SetHelp stand-in puts help in EDI/ESI/stack, never EBX; plus the same g_feTextBoxParams store interleave as Activate2
0x000962C0 | 0x230 | NONMATCHING | 3 | StartConnect: ours hoists xor ebx,ebx where game uses xor esi/edi locally and keeps the texture id in EBX; Create's char language is pushed as int by the game
(Slot0 0x964F0 and PollConnected 0x966F0, Slot0 0x809D0 still MATCH; xblserver 2/6, flow_019 3/6 matched in progress.py)

New rules / findings
- tryfn prints each function's diff block BEFORE its "0x... name: differs" label line (easy to misread the block above as the wrong function).
- StartConnect/Activate share one tail: if (m_w0D08.m_active) SetText(this[8],0,0,80.0f) else { g_fe_46889C.text=this[8]; list.pos=0; list.count=1; SetHelp(&g_fe_46889C,80.0f,&list,1) }.
- SetHelp stand-in (0xCA090, this=EAX, help=EBX): with this used before the first call, 0..3 long-lived locals and help used twice after calls, help lands in ESI, EDI or on the stack, never EBX (tried 5 shapes in harness/frontend/online/xblserver.drv.cpp); same unsolved issue as 0xB3020.

Split corrections: none.

Merge items
- include/frontend/online/lobbyflow.h: added CLobbyFlowState::ShowLobbyCar() (0x6DE50).
- Header owners of include/frontend/flowscreens.h: CExtrasCredits::Show (0x80BD0) should return bool; the stand-in harness/frontend/flow/C_vt_003AC138.drv.cpp:23 must change with it.
- New harness file harness/frontend/online/xblserver.unicode.cpp (UnicodeToUtf8 real body); xblserver.drv.cpp now defines stand-ins for OpenSession, CBuddyClient::Create, CFeTexDict::Free, C_vt_003AB4C0::SetHelp and ONL_BUDDY; flow_019.drv.cpp got IsGameOwner/GetHostId/FindPlayer/FindCarIndex/GetNthOfClass/OpenCarShow stand-ins plus the globals g_fe_38DF64, g_fe_463B20, g_fe_463B2C, g_vehicle*.

symbols.csv rows (proposed)
0x0006DE50,CLobbyFlowState::ShowLobbyCar,function,stdcall(this on stack; ret 4),low,p336_fron,picks lobby vehicle class and opens the car-show screen 0x559648 via 0x717B0
0x0038DF64,g_fe_38DF64,data,,medium,p336_fron,int table: vehicle category -> id-list class (indexed by cls 0..7)
0x00463B2C,g_fe_463B2C,data,,medium,p336_fron,int array indexed by g_fe_463B20
0x00559660,g_screenMgr.m_s02B8.m_phase,data,,high,p336_fron,= CarShow().m_phase (0x559648+0x18)

Pack gaps: 0xBFCB0 has no decl (C_vt_003AB4E8 method, ebx=this, al/cl bools); 0x6DE50 pack lacked the vcall slot names (30 GetHostPlayerId, 41 IsGameOwner, 52 IsConnected) and that +0x6BC/+0x4D8 are CgsID car fields of the lobby/CNetPlayer; OpenCarShow's header param names are flag/one swapped relative to 0x6DE50 (const 1 is pushed as the 5th, a bool (g_fe_463B70|g_fe_463B74) as 4th).

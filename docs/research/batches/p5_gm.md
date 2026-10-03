Report p5_gm (src/gamemodes/gamemodes_007.cpp, harness/gamemodes/gamemodes_007.drv.cpp)
progress.py gamemodes_007: 33/36 before -> 37/42 after (no regressions; 6 new functions attempted, 4 MATCH)

va | size | status | attempts | note
0x00024800 | 0xeb | MATCH | 1 | C_vt_003A9048::OnQuit (slot 7): ChangeState(&g_menuFlow, kState_030, 0) inline (g_netEventSink is really g_menuFlow.m_current), Notify 0x10/0x11 on g_playerFlows[0]/[1] (0x4d0770 = g_playerFlows[1]), g_raceClock.m_running (0x60ea28)
0x000268d0 | 0xc9 | MATCH | 1 | C_vt_003A9170::OnQuit (slot 7), same shape, m_40=3, Notify 0x11 on both, g_40FC80=false
0x00027700 | 0xd6 | MATCH | 1 | CModeSlots::Func_27700: two SModeSlot::Func_27AD0 calls, then two inlined CInput::IdleTime (static __forceinline copy) > 300 s and !g_752D33 && !g_feCurrentScreen -> g_race.feLocalPlayer = 0
0x00025850 | 0xdd | MATCH | 5 | C_vt_003A99A8::V19(CCarEntity*) (slot 19). Needs volatile on the numRemote load and on the stores in the final loop (see rules)
0x00024a40 | 0xd8 | NONMATCHING | 8 | C_vt_003A9048::ResetForRace: only the loop-invariant float load order/registers differ (size=xmm1/rate=xmm0, session load first, size stored before rate); best variant differs 4 lines
0x00026a70 | 0xca | NONMATCHING | 8 | C_vt_003A9170::OnV21(racer, other) (slot 21, ret 8): body identical to orig except this/racer registers (EBX/EDI vs EDI/EBX): my stand-in for 0x111750 (g_carMgr=ESI, racer=EBX, two stack args, ret 8) can't get racer into EBX (inline asm xor edi makes racer go to the stack; extra locals shift to EAX/EDI)

New rules
- A loop `for (i = 0; i < g_raceState.numRemote; i++) store int` that the original compiles as store-then-reload-count (`mov [ecx],2; mov edx,[cnt]; inc eax; add ecx,N; cmp eax,edx`) needs BOTH the bound load and the stores volatile in the harness build (`*(volatile int *)&numRemote`, `*(volatile int *)((char*)&arr[i]+off) = 2`). Volatile load alone: right shape but load placed before the store; volatile store alone: still the count-down `dec ecx` form.
- g_netEventSink (0x567174) is CMenuFlow::m_current (g_menuFlow+4); `FindState(0x94413EDB6B01A028) + compare/OnLeave/OnEnter` is the inline ChangeState(&g_menuFlow, kState_030, 0).
- g_race+0x295d0 = g_playerFlows[1] (0x4cfb20 + 0xC50): Notify via both flows.
- Statement order of a read-modify-write: orig `mov dl,[m]; or dl,2; push 0; mov [other],1; mov [m],dl` = `unsigned char st = f | 2; other = 1; f = st;` (a `|=` gives `or byte [m],2`).
- Stand-in for a callee wanting EBX + ESI where EBX comes from a leading param: inline `__asm xor edi,edi` makes that param go to the stack; no recipe found (see 0x26a70).

Split corrections: none.

Merge items (headers, additions only, include/gamemodes/modes007.h):
- SModeSlot::Func_27AD0 (0x27AD0, this=ESI); CModeSlots::Func_27700; C_vt_003A9048::OnQuit/ResetForRace; C_vt_003A9170::OnQuit/OnV21(CRacer*,CRacer*); C_vt_003A99A8::V19(CCarEntity*)
- extern CVec4 g_40ADF0; extern float g_3C84A8[3]; Func_111750 (__stdcall placeholder declaration with mgr/racer as register params); definitions of g_3C84A8 and g_40ADF0 (.data 0x3C84A8: 100,80,70; 0x40ADF0: 0,1,0,0) are NOT in any src file yet: the owner TU must define them (only the harness does).
- g_60EA28 is g_raceClock.m_running (CRaceClock m_running +0x28); a comment "g_60EA24+0x4?" in the pack is wrong.

symbols.csv rows (proposed)
0x00024800,C_vt_003A9048::OnQuit,function,thiscall,medium,p5_gm,slot 7; ChangeState(g_menuFlow kState_030) + Notify 0x10/0x11
0x000268D0,C_vt_003A9170::OnQuit,function,thiscall,medium,p5_gm,slot 7 (shared by 0x3A93E8/0x3A9650/0x3A9C40)
0x00024A40,C_vt_003A9048::ResetForRace,function,thiscall,medium,p5_gm,slot 27; NONMATCHING (float load order)
0x00025850,C_vt_003A99A8::V19,function,thiscall,medium,p5_gm,slot 19 ret 4 (shared by 0x3A9B18)
0x00026A70,C_vt_003A9170::OnV21,function,thiscall,medium,p5_gm,slot 21 ret 8; NONMATCHING (stand-in register)
0x00027700,CModeSlots::Func_27700,function,thiscall,medium,p5_gm,updates 2 slots; idle > 300 s resets feLocalPlayer
0x00027AD0,SModeSlot::Func_27AD0,function,custom(esi=this),low,p5_gm,per-frame slot update; not decompiled
0x003C84A8,g_3C84A8,data,,medium,p5_gm,float[3] 100/80/70; filled from g_735524+0x3A8/3A4/3A0 by 0x24A40
0x0040ADF0,g_40ADF0,data,,medium,p5_gm,CVec4 (0 1 0 0) passed to CSlotCar::Func_125100 by 0x26A70

Pack gaps (for tools/ctxpack.py)
- 0x111750 had no decl and no stand-in; its convention (this=ESI g_carMgr, racer=EBX, ret 8) had to be worked out by hand. 0x27AD0 likewise (no decl).
- 0x24800/0x268D0 callee "g_netEventSink"/"g_menuFlow+0x10" names hide that this is the inline ChangeState; a hint "FindState + OnLeave/OnEnter = ChangeState inline" would help.
- tools/variants.py temp files (src/gamemodes/_variant_*.cpp) were deleted by a concurrent run once (FileNotFoundError); some stale outputs in build/variants/gamemodes__gamemodes_007 predate this session.

p143_tiny report
va | size | status | attempts | note
0x00102600 | 7 | MATCH | 1 | CNetPlayerVt::Vfn02 (slot 2, returns this+0x4B8); virtual added to the class in src and driver
0x0018E000 | 7 | MATCH | 1 | C_vt_003B1204::Slot6 returns int [this+0x18D0]; aidriver.h declares void -> body is __declspec(naked) asm
0x001CA780 | 7 | MATCH | 1 | CSoundMgr::Slot2 returns byte [this+0x2E05]; soundmgr.h declares void -> naked asm; driver needed KeepMgrVtable (placement new + Slot0/1/LoadEffects/DisableEffects stand-ins) to keep the vtable
0x00058F70 | 9 | MATCH | 1 | CHudWidget3AB3C8::Update(float) = tail call Func_58F80(this) (__stdcall, this as stack arg)
0x0018E040 | 15 | MATCH | 1 | C_vt_003B11C8::Slot4 (via C_vt_003B1204 view m_18fa=false, m_18fb=true)

New rules: a virtual whose declared return type is void but whose original returns a value in EAX can be matched with a naked __declspec(naked) asm body; proper fix is to change the declaration (needs stand-in updates in ai_014, C_vt_003B1204, vehiclemodel drivers / 6 CSoundMgr::Slot2 stand-ins). A vtable slot taking one unused stack arg that tail-jmps with `mov [esp+4],ecx` = virtual with arg forwarding this to a __stdcall callee.
Split corrections: none.
Merge items: aidriver.h C_vt_003B1204::Slot6 should return int (0x18E000, both vtables 3B1204 and 3B11C8 share it); soundmgr.h CSoundMgr::Slot2 should return bool/char (0x1CA780). Then drop naked bodies and update stand-ins.
symbols.csv rows:
0x00102600,CNetPlayerVt::Vfn02,func,this=ecx,matched,src/net/C_vt_003AC6E8.cpp,returns this+0x4B8
0x0018E000,C_vt_003B1204::Slot6,func,this=ecx,matched,src/vehicle/vehiclemodel.cpp,returns int at +0x18D0
0x0018E040,C_vt_003B11C8::Slot4,func,this=ecx,matched,src/vehicle/vehiclemodel.cpp,
0x00058F70,CHudWidget3AB3C8::Update,func,this=ecx ret 4,matched,src/hud/hud_013.cpp,tail-calls 0x58F80(this)
0x00058F80,Func_58F80,func,stdcall ret 4,unknown,src/hud/hud_013.cpp,takes the widget on the stack; not decompiled
Pack issues: none significant (pack said 0x58F80 stand-in was in render_004 drv, unrelated).

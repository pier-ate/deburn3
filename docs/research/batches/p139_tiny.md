p139_tiny report
va | size | status | attempts | note
0x00021D50 | 3 | MATCH | 1 | C_vt_003AAE18::V00(int,int,int,int), empty, ret 0x10; new include/game/c_vt_003aae18.h; driver keeps an instance
0x001A9C40 | 3 | MATCH | 1 | SVehicleFlags::Func_1A9C40 returns this (placeholder class; real owner unknown)
0x001213A0 | 5 | MATCH | 1 | C_vt_003B11EC::V01 = V03() (vcall slot 3 tail jmp); new include/traffic/c_vt_003b11ec.h
0x0015B160 | 5 | MATCH | 1 | C_vt_003A93D0::V00 writes byte at +4 via ((char*)this)[4] (view pads vptr to 16)
0x00159C00 | 7 | MATCH | 2 | C_vt_003A93BC::V03(int unused) clears m_fixed, ret 4
0x001A98C0 | 15 | MATCH | 1 | SVehicleFlags::Func_1A98C0 = m_216 == -1
0x001213B0 | 16 | MATCH | 3 | C_vt_003B11EC::V03: if (m_armed) ((C_vt_003B1188*)this)->Reset()

New rules
- A virtual reached only through the vtable: a pointer-to-member of a virtual is a vcall thunk, so PIN_METHOD does not keep it. Keep an instance of the class in the driver and define the other slots as stubs there.
- Tail jmp to a stand-in (jmp ext) needs the stand-in pinned (PIN_METHOD, this=ECX) and a leaf body; a stand-in with g_clob call made the caller pad (push ecx) and unpinned put this in EAX.

Split corrections: none. (0x159C00 is C_vt_003A93BC::V03 but the split puts it in the 0x159C00 TU; defined in src/camera/C_vt_003A93D0.cpp which now includes C_vt_003A93BC.h.)

Merge items (headers)
- include/camera/C_vt_003A93BC.h: V03() changed to V03(int unused) (was a not-decompiled declaration with wrong ret; harness/camera/C_vt_003A93BC.drv.cpp updated).
- include/debug/entitymgr.h: added SVehicleFlags::Func_1A98C0, Func_1A9C40.
- new: include/game/c_vt_003aae18.h, include/traffic/c_vt_003b11ec.h.
- 0x15B160 is shared by vtables 3A9384, 3A93D0, 3A94FC, 3A975C: only C_vt_003A93D0::V00 is defined in src; ltcgfull/final link needs C_vt_003A9384::V00, C_vt_003A975C::V00 forwarders (not added).
- harness/camera/C_vt_003A93D0.drv.cpp now defines stubs for C_vt_003A93BC V00-V02/Update; harness/traffic/traffic_001.standins.cpp defines C_vt_003B1188::Reset (pinned).

symbols.csv rows
0x00021D50,C_vt_003AAE18::V00,function,thiscall,medium,p139_tiny,empty virtual ret 0x10
0x00159C00,C_vt_003A93BC::V03,function,thiscall,medium,p139_tiny,clears m_fixed ret 4
0x001213A0,C_vt_003B11EC::V01,function,thiscall,medium,p139_tiny,tail vcall slot 3
0x001213B0,C_vt_003B11EC::V03,function,thiscall,medium,p139_tiny,if armed jmp C_vt_003B1188::Reset

Pack issues: none significant (pack showed V03 of 93BC as ret 4 but header declared no param).
Progress after: profiles 4/5, traffic_001 6/9, C_vt_003A93D0 5/7, entitymgr 18/21 (no regressions).

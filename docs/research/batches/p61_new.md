Batch p61_new report
va | size | status | attempts | note
0x000B4A90 | 0x74 | MATCH | 1 | ShowLobbyError(int code) __stdcall; FeSetPrompt(2,text,0,false) inline; src/online/statkeys.cpp
0x0019B110 | 0x9f | MATCH | 4 | ResetTrackBloom(CTrackBloom*) __stdcall; needs unsigned m_loadId (jbe), g_localOwnerId escaped in driver, Cancel stand-in with `this` used more than id (this=ESI, id=EDI)
0x000F67B0 | 0x12d | NONMATCHING | 3 | MeasureFeText(const unsigned short*, unsigned char flags); logic/branches identical, XMM allocation differs (original keeps 0.0f in xmm0, ours in xmm3). Permuter candidate.
0x000B4930 | 0x152 | NONMATCHING | 6 | C_vt_003ABE64::Slot0; original shares one error tail between case 0 and case 1 and tests case 0 with a dec chain; ours has two error blocks and cmp/jne. Permuter candidate.

New rules
- A global read after a store through `this` that the original does not hoist (g_localOwnerId at 0x19B110): add it to the driver's escape array.
- unsigned `> 0` test of a record field gives `test; jbe` (use unsigned field).
- `case 0 = switch on status` added an EBX zero register (3 zero stores/pushes); with if/else it did not.

Split corrections
- C_vt_003ABE64::Slot0 (0xB4930) runs to 0xB4A82, but tu_split.csv ends that TU at 0xB4A20 (statkeys starts 0xB4A20). The function boundary 0xB4A20 lies inside it: move the split to 0xB4A90 (ShowLobbyError belongs with it or statkeys starts at 0xB4A90; 0xB4A20..0xB4A82 is the tail of Slot0).

Merge items
- include/frontend/screenmgr.h: added C_vt_003ABE64::Func_B4B10() and State() accessor (+0xCC).
- include/frontend/feicons.h: added MeasureFeText.
- New headers: include/online/statkeys.h, include/world/trackbloom.h (also placeholder externs g_3FA5F4, g_3FA154, g_3F9E34 -- need definitions in the owning TU).
- 0xB4B10 (C_vt_003ABE64::Func_B4B10, this=EAX) is only stood in; it is in statkeys.cpp range, not decompiled.

symbols.csv rows
0x000B4930,C_vt_003ABE64::Slot0,function,thiscall,medium,p61_new,
0x000B4A90,ShowLobbyError,function,stdcall,high,p61_new,code on stack
0x000B4B10,C_vt_003ABE64::Func_B4B10,function,custom(eax=this),low,p61_new,
0x000F67B0,MeasureFeText,function,custom(eax=text; flags stack),medium,p61_new,
0x0019B110,ResetTrackBloom,function,stdcall,high,p61_new,
0x003FA5F4,g_3FA5F4,data,,guess,p61_new,per-owner light changed word (g_3FA5E4+0x10)
0x003FA154,g_3FA154,data,,guess,p61_new,per-owner light changed word
0x003F9E34,g_3F9E34,data,,guess,p61_new,per-owner light changed word

Pack issues
- 0xB4930's pack TU range (ends 0xB4A20) is shorter than the function; callee 0xB4A90 listed as "in this batch" fine.
- g_loadQueue is declared in frontend/screenload.h, not core/loadqueue.h (pack pointed at loadqueue.h only).

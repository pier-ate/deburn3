p470_mix report

va | size | status | attempts | note
0x00116520 | 0x4aa | NONMATCHING | 8 | StreamDebugCallbackLines, src/vehicle/vehicle_006.cpp. Compiles. Frame (0x64), type/flags loads (xor ecx / mov cx), 6-way switch table, colours and calls match; differs only in the order of the three CVec4 copies (game a,b,c at +0x40/+0x50/+0x60, line at +0x20/+0x30; ours reversed with the line overlapping them) and the hoisted 0.0254 constant / store order. Replaced the driver stand-in (void, no args) by the real source; signature is now bool(SDebugTri*, int mode) cdecl.
0x000A9D10 | 0x4d1 | not-compiling-in-TU (source #if 0'd) | 7 | COnlineScreen3ABE74::ShowResults(), written in full from the disassembly (src/frontend/online/C_vt_003ABE74.cpp, between OnlineAddGame and CompareGameEntries), header decl added. Compiled and linked with new stand-ins, but its presence moved SetRowHeader 0xAB130 / SetRowLabel 0xAB240 / SetRowCount 0xAB2A0 (matching) to a stack `this` (ret 4); tried CONV_STACK_THIS, inline_depth(0) around it, aligned and plain driver caller. Disabled with #if 0 to keep the TU at 9/14 matching. Body not yet diffed against the original (the prologue `and esp,-16`, sub 0x24 matched).
0x000AE320 | 0x4c8 | not-attempted | 0 | tool-call budget used on the two above (jump-table switch, 4 cases, virtual slot 0 of C_vt_003AC094)

Files changed
- src/vehicle/vehicle_006.cpp (SDebugTri gets normal/surf fields, SDebugSurf added, new function, prototype)
- harness/vehicle/vehicle_006.drv.cpp (removed the StreamDebugCallbackLines stand-in)
- src/frontend/online/C_vt_003ABE74.cpp (#include core/conv.h; #if 0 ShowResults + externs)
- include/frontend/online/screens_C_vt_003ABE74.h (added `bool ShowResults();`)
- harness/frontend/online/C_vt_003ABE74.drv.cpp (net no change)
- harness/frontend/online/C_vt_003ABE74.results.cpp (new, now comment-only; may be deleted)

Notes for the next try at 0xA9D10 (decoded):
- count==0 branch: state 2, release widgets, font-text box (text 0x74, SetupFontText with g_2dTextDrawB[1], height 32, textScale = 2/size), panel SetupPanelEx(…,0x1b,0), prompt D4700(0x41,0x40,0).
- else (mode != 1): state 1; if g_fe_55496A: Release 4A30, ED090(true,&anchor,&pivot,&size,this+0x1578,false) with CVec2 locals size/pivot/anchor in that order, fill 0x55494A..0x55495C list-view globals, ED6C0, m_w6078.Init(&{0.5,0} @0x405950, &m_sel, &g_fe_56EFD8, g_fe_56EFF0); qsort entries; fill 9 rows (SetRowHeader/Label/Count out of line); clear unused rows; clamp m_sel; colour rows; D4700(0x145 or 0x141, 0, 3) by players<maxPlayers.
- The SetRow* regression is the open problem: probably the alignment class of the caller (game caller is realign16 via Slot0 0xAA4D0); try ALIGN_NEED in callee stand-ins, or giving ShowResults the aligned context the game has.

New matching rules
- A new caller compiled in a TU can flip already-matching callees to stack `this` (SetRow* here); check the whole TU after adding a function, not only the target.

Split corrections: none. Context pack: StreamDebugCallbackLines size is 0x4aa (pack already notes it).

Merge items: include/frontend/online/screens_C_vt_003ABE74.h: added declaration `bool ShowResults();` (0xA9D10).

Proposed symbols.csv rows
0x000A9D10,COnlineScreen3ABE74::ShowResults,function,stack_this_ret4,medium,p470_mix,this on the stack; shows the found games or the empty-list text box
0x00116520,StreamDebugCallbackLines,function,cdecl,medium,p470_mix,WalkMesh callback (tri; mode) draws debug triangles plus normal lines
0x0056EFF8,g_fe_56EFF8,data,,low,p470_mix,float: list anchor x
0x0056EFBC,g_fe_56EFBC,data,,low,p470_mix,float: list anchor y
0x0056F050,g_fe_56F050,data,,low,p470_mix,float: list size x
0x0056F018,g_fe_56F018,data,,low,p470_mix,float: list size y
0x0056EFD8,g_fe_56EFD8,data,,low,p470_mix,CVec2 scroll bar anchor
0x0056EFF0,g_fe_56EFF0,data,,low,p470_mix,float scroll bar height
0x00405950,s_listPivot,data,,low,p470_mix,CVec2 (0.5,0)

Pack gaps: unnamed .data floats 0x56EFxx/0x56F0xx and the 0x12E0 stride-0x40 array of COnlineScreen3ABE74 (colour per row) were not identified; 0x56EFD8 is a CVec2 passed by address.

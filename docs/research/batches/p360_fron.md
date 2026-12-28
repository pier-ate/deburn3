p360_fron report
===============
va         | size  | status        | attempts | note
0x00089A20 | 0x249 | NONMATCHING   | 7 | C_vt_003ABF7C::Slot0 (choice screen update). Everything matches except the down-move row++: game `inc edx` in place, ours `lea ecx,[edx+1]`. Tried m_0c++, m_0c=m_0c+1, ushort local, cast of cur+1. (Needed: driver instance of C_vt_003ABF7C called through CScreen* so Slot0 keeps this=ECX; switch(m_64) with case 1 first.)
0x000A6EE0 | 0x24A | NONMATCHING   | 5 | COnlineScreen3ABDF4::Open. Game keeps zero in EBX (frame 0x1e0, xor ebx,ebx in both arms of first test, WStrFormat arg4=EBX); ours has no EBX, frame 0x1e4 (NEED callee pad). Stand-ins for 0xA86D0 / 0xC1970 still take this in ECX. Over the 8-attempt/70-call budget; left for permuter.
0x000778D0 | 0x23F | NONMATCHING   | 5 | C_vt_003AC014::Activate (batch said 0x250; code ends 0x77B0F, jump table after). Same cause as Func_77BC0: game keeps zero in EBX and hoists g_feTextureId/g_feHeapLayers loads (ESI/EDI); ours puts `true` in EBX; frame and esp,-16 matches with dead CVec4 but sub 0x24 vs 0x18.
0x000A9120 | 0x281 | NONMATCHING   | 3 | COnlineScreen3ABDF4::Func_A9120 (state 5 page navigation). Only block layout differs (same family as State1 0xAFF30): game puts the Left arm + shared Play tail right after the pad loop, then the back arm.
Counts: 0 matched / 4 attempted / 4 assigned. online_004 TU still 12/22 (no regression); screens_027 2/4 (the 2 previously matching still MATCH); C_vt_003AC014 1/3 (Slot0 still MATCH).

New matching rules / observations
- A virtual slot (Slot0) of a class that is not constructed in the harness needs a dummy instance in the driver and a call through a CScreen* (otherwise "symbol not found" or this=EAX).
- Slot0 devirtualised through the global object (g_screenMgr.m_s3294.Slot0()) gives this=EAX instead of ECX.
- switch(m_64) written case 1 first, case 0 second reproduces the game's block order for `sub edx,ebx; je B; dec edx; jne exit` (test order is 0,1; layout is 1,0).
- 'case 0: m_68 = 0; default: m_64 = 0;' (fall-through, cases 2/1 listed first) stops the compiler hoisting the common `m_64 = 0` above the compare chain (0x89A20 back arm).
- CPad menu repeat slot offsets: +0x10 + 12*i (rep[6].pressed = +0x58, rep[14] = +0xB8, rep[15] = +0xC4).

Split corrections
- 0x778D0 Activate ends at 0x77B0F; 0x77B10-0x77B1F is its jump table (4 dwords: 0x77932, 0x77951, 0x77A25, 0x77951; 1 and 3 share a block). Batch size 0x250 includes the table.

Merge items (header owners)
- include/frontend/online/screens_online_004.h: COnlineScreen3ABDF4::Open changed void -> bool (game returns al=1); ADDED `void Func_A86D0();` (0xA86D0, this=EAX, not decompiled). Updated stand-in harness/frontend/flow/C_vt_003AC130.drv.cpp (Open now returns bool).
- include/frontend/C_vt_003AB540.h: ADDED `void Func_C1970(int mode);` (0xC1970, this=EAX, mode on the stack, ret 4 through a tail jump; placeholder name).
- include/frontend/widgetmgr.h: ADDED `void Func_CB5F0(int arg);` to C_vt_003AB5C0 (0xCB5F0, this=EBX, arg on the stack, ret 4).
- New file-local views (not in headers): CChoiceSlotView in screens_027.cpp (+0x0C/+0x0E ushort row/count, +0x6C int); extern CVec4 g_feListColour / float g_fe_56FDE8 (0x56FDE8, screen-height static) in C_vt_003AC014.cpp. COnlinePlayerInput fields +0x28/+0x34/+0x40/+0x58 (short up/down/accept/back) are read via P23Raw<short>; fold into the struct.
- Harness files touched: screens_027.drv.cpp (C_vt_003ABF7C::Slot1, g_screenBF7C, g_onlinePlayers, g_onlineActivePlayer), C_vt_003AC014.drv.cpp (Func_CB5F0, g_raceMusicId, g_fe_56FDE8, g_feListColour, SS_FADE, SS_SETUPRECT, Activate call), online_004.drv.cpp (Open/A9120 callee stand-ins, FE_STANDIN_FADE, ONL_WSTRFORMAT; removed the old Func_A9120 stand-in).

Proposed config/symbols.csv rows (addresses not yet in the file, check before applying)
0x000A86D0,Func_A86D0,func,custom(eax),low,p360_fron,COnlineScreen3ABDF4 helper called by Open (this=EAX; and esp -16 frame); not decompiled
0x000C1970,Func_C1970,func,custom(eax)+stack,low,p360_fron,C_vt_003AB540 set-up (this=EAX; mode on the stack; tail-jumps into 0xC1BD0); not decompiled
0x000CB5F0,Func_CB5F0,func,custom(ebx)+stack,low,p360_fron,C_vt_003AB5C0 (g_widgetMgr+0xF08) set-up; this=EBX; ret 4; not decompiled
0x00557980,g_feListColour,data,-,medium,p360_fron,CVec4 colour used by SetupRect/SetupAnchoredRect
0x0056FDE8,g_fe_56FDE8,data,-,low,p360_fron,float screen-height static (480 at run time) used with g_feBackgroundWidth

Pack gaps
- The pack gave no Ghidra pseudo-C; the 0xA6EE0 name-buffer layout (60-byte buffer followed by a pointer slot) was only readable from build/decomp/frontend/online/online_004.c.
- "0x778D0 size 0x250" in the task vs 0x23F real (table counted); pack noted it.
- 0x89A20 pack listed "virtual slot 0 of C_vt_003ABF7C" but no driver instance exists for that class in screens_027.drv.cpp.
- 0xC1970 shown as "tail-jmp stack[-]" although the caller pushes one stack arg (callee pops via the tail target); worth printing the pushed arg count.
- 0xCB5F0 and 0xA86D0 have no decl/stand-in; ctxpack could offer the add-a-member recipe.

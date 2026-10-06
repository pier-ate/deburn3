Batch p359_fron report

va | size | status | attempts | note
0x000B3840 | 0x23a | NONMATCHING | 5 | OnlineEnterWait: only callee-saved homes / param-store schedule differ (game text=EDI, texture=EBX copy of ECX, box=ESI, all zeros immediate; ours hoists a zero constant into EBX after the SetupTextBox call). Same defect as 0x98BC0. First block (flag store before Free) fixed.
0x000921A0 | 0x242 | NONMATCHING | 4 | COnlineScreen3ABF94::Activate: whole body matches except the Func_D4700 argument set-up (game: state in EAX, ECX=6, cmp, mov eax,0x105 after, push ecx/eax; ours state=ECX, style=EAX, push 0x105). Same shape as EnterBrowse 0x95430.
0x00098680 | 0x243 | NONMATCHING | 4 | COnlineScreen3ABE54::Func_98680: block layout only (hit arm CDDD0 after Left arm + Play tail, Right arm jumps back to the Play tail); same unsolved layout as 0x938C0 PollPageInput.
0x000B4100 | 0x24e | MATCH | 1 | OnlineReadPadChar: GetPads(-1) inlined 8 times (static __forceinline AnyPadPressed(slot)), slots 23..30 -> 1,2,3,4,9,10,5,6.

Counts: 1 matched / 4 attempted / 4 assigned. TU progress after: ABE34 5/12 (was 4), ABF94 18/23 (new fn nonmatching), ABE54 2/8 (unchanged). No regressions.

New matching rules / findings
- CInput::GetPads(list, -1) is inlined as `for (char i..) list[i] = &g_race.input.pads[i];` followed by the `if (p) pressed = p->menu.rep[N].pressed != 0` loop; wrap both in a static __forceinline helper called once per slot (0xB4100 MATCH, constants are g_input+0x518).
- harness stand-in for CFeSpriteDef::SetupTextBox (copied in C_vt_003ABE54.help.cpp, 0x98BC0) had this in EAX (copied to ESI), not ESI direct: any stack param loaded into ESI after the call makes the function write ESI. Fixed in harness/frontend/online/C_vt_003ABE34.enter.cpp by only storing each stack param to a separate volatile global (uses EAX/ECX/EDX) and using `this` only after the call; dump shows `push esi / mov esi,eax` gone. C_vt_003ABE54.help.cpp still has the old shape (0x98BC0 might change with this fix; not retried).
- unsigned short* heap bump: `g_feTextHeap += 0x300 / 2` (elements, not bytes) - heap sizes are in bytes in the asm.

Split corrections: none.

Merge items
- include/frontend/online/screens_C_vt_003ABF94.h: added `bool Activate();   // 0x921A0 (this EAX)` to COnlineScreen3ABF94 (declaration only).
- src/frontend/online/C_vt_003ABF94.cpp: local `extern const char g_lobbyRequestData[];` because screens_C_vt_003ABE74.h redefines SOnlineRow with screens_C_vt_003ABF34.h (header clash; both headers should share one SOnlineRow).
- OnlineEnterWait uses extern float g_fe_56F598 (0x0056F598) and extern CVec2 g_fe_4A30F8 (0x004A30F8) declared locally in src/frontend/online/C_vt_003ABE34.cpp (no header).
- Files added: harness/frontend/online/C_vt_003ABE34.enter.cpp, harness/frontend/online/C_vt_003ABE54.pages.cpp, harness/frontend/online/C_vt_003ABF94.act.cpp. Edited drivers: C_vt_003ABE34.drv.cpp (removed the OnlineReadPadChar/OnlineEnterWait stand-ins), C_vt_003ABE54.drv.cpp (removed Func_98680 stand-in and the MenuLeft/MenuRight stand-ins, now the real bodies via game_001/game_002 in C_vt_003ABE54.pages.cpp; 0x988D0 NONMATCHING status unchanged), C_vt_003ABF94.drv.cpp (added ActivateCaller).

Proposed config/symbols.csv rows
0x000B3840,OnlineEnterWait,func,cdecl,medium,p359_fron,leaves the passcode/prompt widgets and shows the wait text (0x12) with the title bar
0x000B4100,OnlineReadPadChar,func,cdecl,high,p359_fron,returns 1-6/9/10 from menu repeat slots 23-30 of any pad (0 none)
0x000921A0,COnlineScreen3ABF94::Activate,func,thiscall(EAX),medium,p359_fron,makes the buddy/lobby screen current; connects to buddy server when not connected
0x0056F598,g_fe_56F598,data,float,low,p359_fron,height of the wait text box (xmm6 arg of SetupTextBox)
0x004A30F8,g_fe_4A30F8,data,CVec2,low,p359_fron,(0,0) pivot used by the wait panel
0x00405EB0,s_waitPos,data,CVec2,medium,p359_fron,static (0,168) in C_vt_003ABE34 TU
0x00405EB8,s_waitPivot,data,CVec2,medium,p359_fron,static (0.5,0.5)
0x00405EC0,s_waitSize,data,CVec2,medium,p359_fron,static (64,112)
0x00405EC8,s_waitAnchor,data,CVec2,medium,p359_fron,static (513,113)

Context pack gaps
- Pack listed 0x98680 as `ret 4` stack this but did not note a driver stand-in for it existed in the drv file (had to remove it).
- tryfn prints each function's diff block BEFORE its heading line (heading follows the block); easy to misread.
- Pack did not list that a function must be called from the driver (HarnessEntry) to be visible: 0x921A0 needed ActivateCaller added.
- No stand-in list for callees without any existing stand-in in the TU's harness (had to copy for SetupTextBox/Alloc/Free/GetBuddyServer/Connect etc).

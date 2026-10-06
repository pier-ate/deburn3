p371_fron report
va | size | status | attempts | note
0x000B0460 | 0x266 | MATCH | 6 | OnlineSettingsOpen; now returns bool (mov al,1); CONV_STACK on all three params; char counters in the 7x5 text-slot loop (index form slots[row*5+col], char row/col) stop unrolling and give the game's register layout
0x000B5AE0 | 0x292 | NONMATCHING | 3 | C_vt_003AB488::Release; only ECX/EDX swap in node unlink heap chain and [layers+layer*16+4] SIB order; structure matches
0x000983E0 | 0x295 | not-attempted | 0 | COnlineScreen3ABE54::Func_983E0 (tool-call budget used on the other three)
0x000B5770 | 0x2c5 | NONMATCHING | 7 | C_vt_003AB488::Open (new name, bool); AddChild inline parent-store order, xmm const order, texture loop IV, pad before loop

New rules
- Inlined AddChild with a `xor eax,eax; jmp join` null arm (game) = the block take is a helper with an early `return 0` (FeTakeBlock: freeList null -> return 0), not `if (block) {...}` on one variable; then `n = (CFeNode *)(block + 1)`.
- Small nested constant loops (7x5) writing a pointer table: `for (char row..) for (char col..) slots[row*5+col] = text` reproduces the game's non-unrolled layout; pointer-walk / int index give other register homes (0xB0460).
- A zeroing loop over two parallel int arrays then a pointer row: `cc[row-2]=0; cc[row]=0` with `cc++` per row and an inner `m_rows[row][i]=0` loop matched the body of 0xB5770's clear (pointer IV + count-down).
- (int)mem - 8 on the block header gives `sub eax,8`; (char*)mem - 8 / (CFeBlock*)mem - 1 give `add eax,-8`.

Split corrections: none.

Merge items (headers)
- include/frontend/flow_p15.h: OnlineSettingsOpen now `bool __stdcall` (was void); stand-in harness/frontend/flow/C_vt_003AC108.drv.cpp updated (returns true). C_vt_003AC108 still 10/10.
- include/frontend/online/screens_C_vt_003ABF9C.h: added COnlineScreen3ABF9C::Func_B1660() (0xB1660, this=EAX, not decompiled).
- include/frontend/C_vt_003AB488.h: added bool C_vt_003AB488::Open() (0xB5770, this=EDI).
- New harness file harness/frontend/online/C_vt_003ABF9C.open.cpp (SetText/Open/Refresh/D4700/Func_B1660 stand-ins, g_feTextHeap, g_fe_3EB098); driver edits: FE_STANDIN_FADE, flow_p15.h include, OpenHelper with ALIGN_PROVIDER. harness/frontend/widgets/C_vt_003AB488.drv.cpp rewritten in place (own 2D-library globals; widget_standins.h conflicts with hudwidget.h CFont).
- src/frontend/online/C_vt_003ABF9C.cpp: added include of screens_C_vt_003ABF04.h (g_feTextHeap) and extern int g_fe_3EB098 (0x3EB098, .data, help text id).
- src/frontend/widgets/C_vt_003AB488.cpp declares extern const char *g_tallyTextureNames[8] (0x3EB120; strings HUD_crash_score01/02/03, HUD_crash_breaker, HUD_crash_x2, HUD_crash_x4, HUD_crash_skull, HUD_crash_stealer); definition needed in a data TU for the final link.

Proposed symbols.csv rows
0x000B0460,OnlineSettingsOpen,func,stdcall ret 0x10 (screen mode vehicle; returns bool),likely,p371_fron,harness MATCH
0x000B5770,C_vt_003AB488::Open,func,this=edi,likely,p371_fron,NONMATCHING builds tally widget
0x000B5AE0,C_vt_003AB488::Release,func,this=ecx virtual slot 1,likely,p371_fron,NONMATCHING
0x000B1660,COnlineScreen3ABF9C::Func_B1660,func,this=eax,likely,p371_fron,not decompiled
0x003EB098,g_fe_3EB098,data,int,likely,p371_fron,help text id of the open settings page
0x003EB120,g_tallyTextureNames,data,const char*[8],likely,p371_fron,HUD_crash_* texture names

Pack corrections
- 0xB0460: pack said 0x28c bytes (true 0x266); the ctxpack had no stand-in lists for Func_B1660 and said "no decl".
- tryfn prints each function's diff BEFORE its header line (easy to misread as the next function's diff).
- widget_standins.h cannot be combined with fetally.h/hudwidget.h (CFont redefinition).

p415_fron report

va | size | status | attempts | note
0x0009E160 | 0x426 | NONMATCHING | 1 | Func_9E160 decompiled (grid tables, 10x5 cell/label/bar loops); compiled, differs in register homes (game this=EAX, zero=EBX) and store schedule; only 1 build, loops untried
0x0009C360 | 0x427 | NONMATCHING | 3 | Func_9C360 decompiled in full (this on stack, bool, args now (const char*, int, const char*, int)); differs: game keeps this in ESI and zero in EBX, rolled text-heap loop (fixed with do/while pointer walk), strlen loop regs
0x00088890 | 0x428 | NONMATCHING | 5 | Func_88890: prologue (and esp,-16 via dead CVec4 local), Open call, 8-row board reset all match; only the fader tail schedule differs (layer in ECX, layer+1/+2 computed before the 55927D flag load)
0x000B1A70 | 0x408 (batch said 0x42c) | not-attempted | 0 | budget spent on the three above; pack note: disassembly ends at 0xB1E78

New matching rules
- A realign16 function with no aligned local of its own (0x88890: `and esp,-16`, push ecx pad, calls Start/Update/Open/SetText/Refresh/0x89330): a dead `CVec4 conv16; (void)conv16;` at the top reproduces the frame (stand-ins for the realign16 callees Start/89330 hold a CVec4 local, ebp8 ones ALIGN_NEED).
- 0x88890's board reset is an unrolled 8-iteration loop over a view struct with real fields (SBoardRowReset, local to the .cpp; same size as SOnlineBoardRow): store order char,char,char,char,int,float,float,int,int(+1C),int(+18),... came out identical to the game with source order = the order listed in the function.
- 0x9C360: a plain `for (i<9)` heap-slot loop unrolls x9; `int left = 9; do { ... slots++; } while (--left);` gives the game's rolled loop.
- Lists of the friends screen: both tables are SOnlineListEntry1 (0x48 bytes): A at +0x15E8, B at +0x1870 (name at +0x10 in both), 9 entries each; header's m_listB (SOnlineListEntry2 at +0x1880) is the same table offset by 0x10.
- The 0x1270 layout block is 0xDC bytes: text, title, CVec2 origin(-1,-1), ncols=10, nrows=5, col/row table pointers, cell table pointer (+0x134C), 10 {x,w,flag} col descriptors at +0x1298, 5 row descriptors at +0x1310 (SOnlineGrid in C_vt_003ABE7C.cpp). Note CVec2 members make the struct 8-aligned (0xDC rounds up): use float[2] + a cast.

Split corrections
- 0xB1A70 size is 0x408 (ends 0xB1E78), not 0x42c.

Merge items for header owners (include/ and shared stand-ins changed)
- include/frontend/C_vt_003AC150.h: Func_88890 now returns bool (was void; the original ends with mov al,1). Stand-in in harness/frontend/flow/C_vt_003AC150.drv.cpp updated (returns true). Callers' progress was re-run, no regression visible (C_vt_003AC150 8/14, flow_019 3/8; I had no baseline for these two).
- include/frontend/online/screens_C_vt_003ABE7C.h: Func_9C360 changed from void(int,int,int,int) to bool(const char *hostName, int roomId, const char *roomName, int value); added void Func_9E160(). Stand-in in harness/frontend/flow/flow_019.drv.cpp updated; src/frontend/flow/flow_019.cpp's call Func_9C360(0,0,0,-1) is unchanged and still compiles.
- harness/frontend/screens/screens_026.drv.cpp: added defines SS_SETTEXT, SS_REFRESH, SS_R7B and stand-ins Open(0x89FE0), Start/Update (0xB9C30/0xBA100), 0x89330, g_onlineBoard definition. New harness files: harness/frontend/online/C_vt_003ABE7C.enter.cpp, harness/frontend/online/C_vt_003ABE7C.sprintf.nogl.cpp (copy of app_002 sprintf stub). harness/frontend/online/C_vt_003ABE7C.drv.cpp: FE_STANDIN_FADE, new globals, HarnessEntry calls 9C360/9E160.
- src/frontend/screens/screens_026.cpp declares `void __stdcall Func_89330(C_vt_003ABEA4 *screen);` locally (0x89330 not decompiled; same TU).

Proposed config/symbols.csv rows
0x00088890,Func_88890,function,custom(mask=EAX; screen on stack; ret 4),medium,p415_fron,opens the leaderboard screen (mask 0x220000): board reset + title text + fader start; returns true
0x00089330,Func_89330,function,stdcall(screen on stack; ret 4; and esp -16),low,p415_fron,leaderboard screen layout; not decompiled
0x0009C360,COnlineScreen3ABE7C::Func_9C360,function,thiscall(this and four args on stack; ret 0x14),medium,p415_fron,opens the friends list: (hostName roomId roomName value); joins a room or lists lobby games
0x0009E160,COnlineScreen3ABE7C::Func_9E160,function,custom(this=EAX; and esp -16),medium,p415_fron,lays out the 10x5 friends table (columns rows cells labels bars)
0x00557740,g_fe_557740,data,int[4],low,p415_fron,four words copied into every friends-table bar (+0x20..+0x2C)
0x004D6188,g_fontSmall,data,CFont*,medium,p415_fron,small font used by the friends table labels
0x00559F8C,g_fe_559F8C,data,char[],medium,p415_fron,screen object compared against g_feCurrentScreen

Context pack gaps
- 0xB1A70 size in the batch line was 0x42c; pack noted the real end.
- 0x9C360's pack signature was the placeholder (int,int,int,int); real args are two strings, a room id and a value (read off the call site pushes).
- Pack lists 0x89330 as a callee "not yet decompiled" with no declaration; I had to add the declaration and stand-in myself.

p411_fron report
================
va | size | status | attempts | note
0x000BD180 | 0x3f9 | NONMATCHING | 6 | C_vt_003AB4E0::Func_BD180 now bool(int a,int sel,int mode,bool c). Convention/frame/branches/call set-up match; diffs: SetVariant(char) arg masked (xor ecx,ecx; mov cl,al) vs raw push eax, entry store/load schedule (g_feTextureId load), caption anchor.y store order, CarArrow SetImage this via EDX not ECX.
0x000B1190 | 0x404 | NONMATCHING | 5 | Func_B1190 (rank-list phase). Structure, branches, callee conventions match; list-row store tails differ (game re-reads view->pos from memory after the inlined Prev decrement and loads w[f00] as dword between the adds; ours forwards pos / loads word); Down branch keeps &view in EBX not ESI.
0x000B1660 | 0x406 | NONMATCHING | 4 | Func_B1660 (settings table build). Layout reverse-engineered (cells +0x20 stride 0x50, text ptrs +0xB10, rows +0xBA0 stride 0x20, columns +0xCA8/+0xCFC stride 0xC, draw records +0xD38 stride 0xC); this stays in EAX, loops rolled (do-while); head differs (game keeps zero in EDX/EDI, hoists -1/140/64/0/26 into XMM0-4; store order of column tables is a permutation) - permuter candidate.
0x000863F0 | 0x3d8 (batch said 0x40c) | not-attempted | 0 | out of tool-call budget; two jump tables at 0x867C8 (7 entries: 0x86435,0x86486,0x864A1,0x8651E,0x8644F,0x864B5,0x864C6) and 0x867E4 (6 entries: 0x86435,0x864E8,0x86503,0x864A1,0x8651E,0x865B4); player fields +0x4C(w),+0x28(w),+0x34(w),+0x184(float),+0x4->ptr(+8,+0x31,+0x15,+0x74); screen fields +4(w),+6(w),+0x40,+0x44[],+0x60..+0x68.

TU results (progress.py): C_vt_003AB4E0 23/27 (the same 23 as before), C_vt_003ABF9C 5/12 (same 5), C_vt_003AC03C 3/4.

New matching rules / observations
- A param that must live in ESI (sel) needs >=2 uses after a call; a second test that the game does as a memory read of the stored member (`cmp [ebx+0x230],0`) must be written as Raw<int>(0x230) not the param (BD180).
- Branch arms that compute two related floats (y = h; vs t = g; h = 344) change which XMM holds what and the order of constant loads; declare the later-used value inside the arm in the game's order (BD180: loaded g_fe_570064 first, 344 after the B store).
- A 7x5 init loop pair that VC fully unrolls with `int` counters stays rolled as do-while (B1660); pointer locals for member tables spill `this` out of EAX, use macros/offset expressions instead.
- CVec2 locals: declaration order decides which stack slot / store order the SetupText arg set-up gets (size first matched the caption block).
- The game inlines CFeTexDict::Alloc's body in BD180 for one site (list at [g_feTextureId+0x40], parent stored at payload+0x48) and calls the out-of-line copy at the others (partially inlined helper).

Split corrections
- 0x863F0 is 0x3d8 bytes (ends 0x867C8 where the jump tables start), not 0x40c.

Merge items for header owners
- include/frontend/C_vt_003AB4E0.h: C_vt_003AB4E0::Func_BD180 changed to `bool Func_BD180(int a, int sel, int mode, bool c)` (was void ... int c). Updated: harness/frontend/screens/C_vt_003AC03C.drv.cpp stand-in. Original returns `mov al,1`.
- src/frontend/widgets/C_vt_003AB4E0.cpp: Func_BD180 is wrapped in `#ifndef HARNESS_STANDIN_BD180` (the C_vt_003AC03C harness includes this src file and stands the function in; the real body there regressed 0x81090). Remove the guard when that harness can take the real body.
- New local externs in C_vt_003AB4E0.cpp: g_fe_570064, g_fe_406900..406930 (CVec2), g_fe_4A3210 (CVec2). Defined in harness drivers C_vt_003AB4E0.drv.cpp and C_vt_003AC03C.drv.cpp.
- New externs in C_vt_003ABF9C.cpp: g_settingsCaptionIds[5] (0x3EB094; overlaps g_fe_3EB098 which is element 1), g_fontSmall; DrawFeCellFitB()/FeDrawCellText() declared with no args (as screens_008.cpp / screens_C_vt_003ABE74.h do; the real definitions in render2d_005.cpp have args: mangled-name clash for ltcgfull).
- New file harness/frontend/online/C_vt_003ABF9C.cells.cpp (B1660 globals + callbacks). Stand-ins removed from harness/frontend/online/C_vt_003ABF9C.slot0.cpp (Func_B1190) and .open.cpp (Func_B1660). Added to .input.cpp: CInput::MenuPressed16/17, CSfxPlayer::Func_141400; driver defines ONL_LIST_NEXT. Removed the Func_BD180 stand-in from C_vt_003AB4E0.pages.cpp; driver C_vt_003AB4E0.drv.cpp now includes src/net/net_005.cpp (real SetupBar) and defines FE_SETUPTEXT.

Proposed symbols.csv rows
0x003EB094,g_settingsCaptionIds,data,,likely,p411_fron,text ids of the five settings column captions (0x3EB098 is element 1)
0x00570064,g_fe_570064,data,,likely,p411_fron,float caption y used by C_vt_003AB4E0::Func_BD180 (g_fe_57004C+0x18)
0x00406900,g_fe_406900,data,,likely,p411_fron,CVec2 arrow pivot used by Func_BD180
0x00406908,g_fe_406908,data,,likely,p411_fron,CVec2 arrow pos (96,..)
0x00406910,g_fe_406910,data,,likely,p411_fron,CVec2 arrow pos 2
0x00406918,g_fe_406918,data,,likely,p411_fron,CVec2 arrow size
0x00406920,g_fe_406920,data,,likely,p411_fron,CVec2 uv1 of arrow 2
0x00406928,g_fe_406928,data,,likely,p411_fron,CVec2 uv0 of arrow 2
0x00406930,g_fe_406930,data,,likely,p411_fron,CVec2 uv1 of arrow 1
0x004A3210,g_fe_4A3210,data,,likely,p411_fron,CVec2 uv0 of arrow 1

Context pack gaps
- Pack had no Ghidra pseudo-C for the functions, no struct layout for COnlinePlayerInput / the settings screen; the ctxpack did not say that harness/frontend/screens/C_vt_003AC03C.drv.cpp compiles the src of C_vt_003AB4E0 (a callee stand-in there collides with a new src definition; grep for the src path under harness/ finds such includers).
- Stand-ins for CInput::MenuPressed16/17 and CFeListPos::Next were not listed for the ABF9C TU (ONL_LIST_NEXT macro exists in online_standins.h).

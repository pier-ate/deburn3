p393_fron report
va | size | status | attempts | note
0x000CA3A0 | 0x357 | NONMATCHING | 2 | C_vt_003AB4C0::Func_CA3A0 (this=EBX, ret 8). Convention/call shapes agree; frame 0x58 vs 0x48, g_feTextHeap bump form, inlined AddChild null arm (same as Func_CA200/SetHelp) differ.
0x000ABE10 | 0x35c | NONMATCHING | 4 | COnlineScreen3AC0F0::BuildMenu. Prologue, widget closes, roster flags, items 0/1 layout match; left: item 2 `enabled = !connected` (game: CL reused cmp; ours folds/re-reads) and textBank load order.
0x000BFCB0 | 0x361 | NONMATCHING | 6 | C_vt_003AB4E8::Func_BFCB0 (Open; this=EBX, AL=flash, CL=m90, returns true). Body ok; SetImage stand-in takes uv1 in EAX/size on stack here (game ECX/EDX/EDI), head scheduling differs.
0x000C9B00 | 0x40d | not-attempted | 0 | FeHelpLayoutLine: batch tool-call budget exhausted by the other three.
Counts: matched 0 / attempted 3 / assigned 4. No regressions: C_vt_003AB4C0 6/10, C_vt_003AC0F0 12/15, carstats 10/16 (same as before).

New matching rules / findings
- 0xBFCB0: EBX `this` direct needs the target called from a noinline helper with no vector locals AND HarnessEntry itself must hold no CVec4/CMatrix temporaries (move them to a noinline VecWork helper); an aligned caller helper (FE_ALIGNED_FRAME) re-homes EBX to the stack.
- 0xABE10: `AddItem` called out of line for the first entry and inlined for the rest: hand-write the inlined sites in a __forceinline helper; the roster flag tests are one template<int(*)(BuddyRosterT*)> __forceinline `Find + (Test(e)==1)` helper. Branch layout with a single shared copy of the blocked item: `if (!invited && !blocked) {..} else if (blocked && conn) item1;`.
- Not-compiled/unsolved: SetImage stand-in (fe_setimage.h body) gets only 2 scratch regs when the caller holds a CVec4 colour local (R11) while the game gives size=ECX, uv1=EDX, pivot=EDI; the game's colour local must come from something that is not an aligned-object write in the body.

Split corrections: none.

Merge items (headers, additive only)
- include/frontend/C_vt_003AB4E8.h: added `bool Func_BFCB0(bool flash, char m90);` (0xBFCB0). src/frontend/screens/C_vt_003ABFB4.cpp already calls it (still under #if 0).
- include/frontend/C_vt_003AB4C0.h: added `bool Func_CA3A0(const unsigned short *text, const unsigned short *text2);` (0xCA3A0).
- Harness: harness/frontend/online/C_vt_003AC0F0.drv.cpp lost its BuildMenu stand-in (real body now in src), gained BuddyRosterIsPending/Flag/IsInvited stand-ins, Func_ED140, #define ONL_SETUP_F0EA0; new stand-in file harness/frontend/online/C_vt_003AC0F0.menu.cpp (Alloc, net_004 SetupPanelEx real body, menu globals). harness/frontend/widgets/carstats.drv.cpp and C_vt_003AB4C0.drv.cpp gained stand-ins/globals and noinline call helpers (CallOpen/VecWork, CallCA3A0).
- Callers of the old BuildMenu stand-in in other TUs' harnesses (grep `BuildMenu`) may need nothing: it is only referenced by this TU.

Proposed symbols.csv rows
0x000ABE10,COnlineScreen3AC0F0::BuildMenu,function,this=EAX,medium,p393_fron,builds the persona menu from buddy roster flags
0x000BFCB0,C_vt_003AB4E8::Open,function,this=EBX al=flash cl=m90,medium,p393_fron,opens the car-stats view (fade/flash sprite + Camchange textures)
0x000CA3A0,C_vt_003AB4C0::OpenTwoLine,function,this=EBX stack=text;text2 ret 8,medium,p393_fron,two-line prompt box
0x000C9B00,FeHelpLayoutLine,function,cdecl,medium,p393_fron,help text line layout (not decompiled)
0x00405AB0,g_fe_405AB0,data,CVec2 (48 112),medium,p393_fron,BuildMenu panel anchor
0x00405AB8,g_fe_405AB8,data,CVec2 (544 288),medium,p393_fron,BuildMenu panel size
0x00406B50,g_fe_406B50,data,CVec2 (0 64),medium,p393_fron,car-stats image anchor
0x00406B58,g_fe_406B58,data,CVec2 (640 352),medium,p393_fron,car-stats image size
0x0056F140,g_fe_56F140,data,float,low,p393_fron,BuildMenu menu y
0x0056F154,g_fe_56F154,data,float,low,p393_fron,BuildMenu menu width
0x0056F1AC,g_fe_56F1AC,data,float,low,p393_fron,BuildMenu menu x

(Check against symbols.csv: some of these addresses may already be present; only add missing ones.)

Pack gaps
- ctxpack gave only the first 60 lines of each function's disassembly (needed xbedis for the rest); two passes through the 25k-token read cap.
- Pack did not say that harness stand-ins for BuildMenu-style "Not decompiled yet" bodies live in the driver and must be removed when the real body lands.
- Pack listed no pooled-float values for .data (non-.rdata) globals such as 0x406B50..0x406B90, 0x4A3250..; xbedata needed.
- `tryfn.py` prints diffs of all non-matching functions in the TU before the target's status line (diff body precedes its header); long output.

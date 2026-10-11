Batch p521_mix

TU counts (python tools/progress.py <tu> --force):
  frontend/online/C_vt_003ABECC.cpp   before 3/13   after 4/14   (Slot0 0x99B20 now MATCH: it was held back by the old
                                                                  Func_9A3A0 stand-in's this register; its NONMATCHING
                                                                  annotation removed)
  hud/hud_013.cpp                     before 2/3    after 2/4    (new function NONMATCHING)

va | size | status | attempts | note
0x0009A3A0 | 0x4f3 (batch said 0x524; disassembly ends 0x9a893, jump tables 0x9a894 and 0x9a8b0 follow) | NONMATCHING | 3 | 93 diff lines, ops and branch layout agree. Left: track-list loop pair index EDX (ours EAX); game loads g_profile into a dead local before PickRandomTrackInRegion; description text-box tail (same unsolved region as 0x9A8D0); Func_D5DA0 arg load order
0x00058F80 | 0x8b5 | NONMATCHING | 4 | 544 diff lines (from 578), all ops agree. Register homes: game w=EBX, pos=ESI, slot=EDI, spills racer/index/view to stack; ours racer=ESI, w=EDI, slot/pos on stack; frame 0xe4 vs 0xb4

Overlap check: 0x58F80 is called by Init (0x58AD0, ends 0x58F64) and Update (0x58F70, ends before the int3 padding); no shared tail, no overlap.
0x9A3A0 is called (not jumped to) from 0x99B58, 0x99E13, 0x9A399; 0x9A0D0 ends at 0x9A39E, no overlap. No source change needed.
No MVP drafts existed for either function.

Files changed:
  src/hud/hud_013.cpp (Func_58F80 defined after Update; local decls for MeasureFeText, Draw2DImage, g_fe_4608F4; SHudImageCtx with size check)
  harness/hud/hud_013.drv.cpp (removed the Func_58F80 stand-in; added IntToWStr, MeasureFeText, Draw2DImage, g_language/g_minusSign/g_decimalPoint/g_hudColourLo/g_fe_4608F4)
  harness/hud/hud_013.ftol2.nogl.cpp (new)
  src/frontend/online/C_vt_003ABECC.cpp (Func_9A3A0 defined between the statics and Func_9A8D0; IsTrackOpen/g_optionTextIds decls; Slot0 annotation)
  harness/frontend/online/C_vt_003ABECC.drv.cpp (removed Func_9A3A0 stand-in; added IsTrackOpen stand-in and SetItemOn(int,int) stand-in)
  include/frontend/C_vt_003AB4C8.h (added overload SetItemOn(int item, int on))

New matching rules:
- Replacing a this=EAX "call out" stand-in of a function with its real body fixed the CALLER Slot0 0x99B20 (MATCH): stand-in bodies that store a field and clobber give the callers' this register away. Re-run the whole TU after each real body.
- SetItemOn 0xF0CB0 (and likewise SetItem) wants an int `on` where the game pushes a dword as is: a bool overload adds cmp/setne. The int overload cleared those lines in 0x9A3A0 (and should help 0x9A8D0).
- 0x58F80's leaderboard: MeasureFeText stand-in must be a leaf (game keeps XMM5-7 across it); IntToWStr/SetText stand-ins call out.

Merge items:
- include/frontend/C_vt_003AB4C8.h: added `void SetItemOn(int item, int on);` (no src definition, like SetItem(int,int,float); the real 0xF0CB0 takes a full int). The ltcg link needs the same alias treatment as SetItem(int,int,float).
- 0x9A8D0 (Func_9A8D0) still calls SetItemOn with the int *sel through the new overload (it needs the harness stand-in defined in C_vt_003ABECC.drv.cpp, done).
- Palette globals g_hudColourLo etc. are still free externs (see hudwidget.h merge note); hud_013 driver now defines g_hudColourLo.

Split corrections: none.

Proposed symbols.csv rows (only if not already present):
0x00058F80,Func_58F80,function,stdcall,medium,p521_mix,race standings list of the HUD widget 0x3AB3C8 (name left; distance or retired icon right); ret 4, widget on the stack
0x0009A3A0,COnlineScreen3ABECC::Func_9A3A0,function,thiscall-eax,medium,p521_mix,left/right on a page-1 option column; this=EAX
0x00389948,g_ellipsisText,data,,medium,p521_mix,L"\x2026" used to shorten racer names in 0x58F80
0x004608F4,g_fe_4608F4,data,,medium,p521_mix,icon texture pointer for the retired-racer icon (0x58F80)

Context pack notes (for tools/ctxpack.py):
- Pack listed 0x9A3A0 size 0x524 in the batch but 0x4f3 in the analysis; the extra bytes are the two jump tables (0x9a894/0x9a8b0) - mention data tables after a function end.
- Pack gave no mangled name rule for free functions: a `// FUNCTION: 0x.. NONMATCHING` line without the mangled symbol gives "symbol not found" in tryfn for stdcall free functions (needs ?Func_58F80@@YGXPAVCHudWidget3AB3C8@@@Z).
- Pack did not say the harness stand-in for MeasureFeText must be a leaf; found by reading the diff (XMM5-7 survive the call).
- Pack's "callees" for 0x58F80 omitted the inlined CFeTexDict::FreeInline (the harness already had Alloc inline copy).

p5x: one function, one name (final-link list items 1 and 8) and the const texts (item 9)
2026-12-26, worktree wave-i, against build/ltcgfull_i30 (4,255 of 4,257). Nothing committed.

RESULT
- The six functions the final link dropped with /OPT:REF are emitted now, in a relink with /OPT:REF: 0xA66A0, 0x43EC0, 0x16C370, 0x16C390, 0x1ADA40, 0x1AD5E0.
- Vtables: 342 slots of the screen, widget, camera and child-group vtables have a function with the game's code behind them, none another one
  (build/agent_p5x/vtcheck.py on that relink; in ltcgfull_i30 it finds 188, because it stops at a vtable's first undefined slot).
- 0xA59A0: 0x56ED58 and 0x405660 have separate definitions of the right kind now. Not seen in a final link yet (see OPEN).
- 0 matches lost in the harness from my changes. In the relink only known load-order ties turned (see CHECKS).

va       | before -> after (harness, link) | status | note
0xA66A0  | 0 / not emitted -> 0 / emitted  | MATCH | 0x6EBF0 calls COnlineScreen3ABFA4::Activate itself; the second declaration is gone from screenmgr.h
0x43EC0  | 0 / not emitted -> 0 / emitted  | MATCH | the body is an inline in track_002.cpp (was its DrawRoadStrip twin), annotated there; removed from shadow.cpp
0x16C370 | 0 / not emitted -> 0 / emitted  | MATCH | GetFreeSpace is an annotated inline in ai_014.cpp; FreeSpaceAt is gone
0x16C390 | 0 / not emitted -> 0 / emitted  | MATCH | GetCoverValue, the same; CoverValueAt is gone. 0x16C4B0 still 0 with the direct calls
0x1ADA40 | 0 / not emitted -> 0 / emitted  | MATCH | water.cpp calls RenderStreamCube through a static __forceinline step; the wrapper Mvp_RenderStreamCube_1ADA40 is gone.
         |                                 |       | A plain direct call lost 0x1ADA40, 0x1ADD60 and 0x3A740 in the link (frame 0x18 for 0x14, esc575); with the step all three stay
0x1AD5E0 | 0 / not emitted -> 0 / emitted  | MATCH | comes with 0x1ADA40
0xA59A0  | 0 / 0 -> 0 / 0                  | MATCH | see OPEN
0x63B80, 0x603A0 | 0 / 0 -> 0 / 0          | MATCH | constructors of the screen and widget managers, now with the real classes behind the vtables

SECOND NAMES (item 8)
- Screens: frontend/screenmgr.cpp builds its vtables from the online screens' real classes (new include/frontend/online/screenclasses.h, only that file and
  its driver use it). 11 of those classes were a few bytes short of their place in g_screenMgr; padded, with the reason in a comment.
- 73 empty screen virtuals (0x20CD0) are defined in screenmgr.cpp, 13 empty widget virtuals (0x249B0) and C_vt_003AB4B8::Release in widgetmgr.cpp.
- C_vt_003A9AEC is a typedef of CChildGroup now: one class for 0x1C8720-0x1C8850. Its Notify and IGroupChild::Notify take a float (the car view passes
  the time step). The class of the children moved to include/cg1/groupchild.h.
- CHddFile::Cancel (0x24B90, `return 0`) is defined in fs_001.cpp.
- Linker aliases, whole-program link only: 11 shared screen slots (screenmgr.cpp), CB3ScrollVSelectComponent::Release = 0xE3980, C_vt_003AB5A0::Release = 0xCCC90,
  CStatusTable::V05 = GetOwnerValue 0x23AB0 and V00 / V01 (objdata.cpp), Crt_NullSub20CD0 and LobbyEventTrace = NullFunction (netsession.cpp).
- Comment corrected: COnlineScreen3AC0C0::Slot1 is 0xA57A0 (FreeBuffers), not 0x20CD0.

CONST TEXTS (item 9): 32 texts are `extern const` arrays now, each with its address
  discerror.cpp 14 (0x384B48-0x384D64), radialblur 0x386720, loadscreen 0x38A26C, C_vt_003AB480 0x39668C 0x3966A8, screens_010 0x38F9D8,
  C_vt_003AC094 0x394570, screens_021 0x3913F8, xblserver 0x393090, online_007 0x3A78D4, widgets_002 0x395580, cameratuning 0x3A15DC,
  score 0x3A4990 (char[64]), boostbar 0x3A2E48 (char[64]), widgets_007 0x3985E8 0x3985FC 0x398604 0x398608, C_vt_003AB5A8 0x397414 (was static)
  Left as literals, because they lie in the ordinary string pool: 0x3A8300 0x3A8420 0x3A840C 0x3A83F8, and "HUD_Strikeout" of hud/strikeout.cpp.
  cstr.py is wrong about 0x395E88, 0x3A2D54, 0x3A4B04, 0x3A4B0A: numbers, not text.

CHECKS
- Harness: 34 TUs re-scored at the end (every file I changed that has annotated functions, plus game/eventrecords and C_vt_003AB4F0): all functions 0,
  0 lost (build/agent_p5x/final.log). The other users of my headers (12 TUs) were re-scored before the childgroup.h split: all 0.
- One full progress run (ended 11:13) met another batch's half-done edit of render/graphicsmgr.h: 7 TUs did not build and 0xEDDC0 differed. The ones I
  re-ran after it (9 TUs) are all 0. I have no clean full-tree number from my own tree state; run one before landing.
- gate.py p5x: 0 errors, 0 warnings. annbind.py: nothing.
- Relinks on ltcgfull_i30. The tree was never mine alone, so I give each:
  p5x_c   my files + the landed p3x / p4x files: 4,254. Gained 0xF31E0; lost 0x5C380 and 0x5F4A0.
  p5x_pad the same with --pad 16: 0x5C380 is back; lost 0x5F4A0, and 0x112E70 in surfaces.cpp (being edited by another batch).
  p5x_ref with /OPT:REF: 4,250. Lost 0x5C380, 0x5F4A0; 0x110280 in surfaces.cpp (the same edits); 0xFC3D0, 0x1A9930, 0x1A99F0 not emitted (as for p2x).
  p5x_e   after the childgroup.h split, 22 of my files that nobody else had touched: no real loss. The score says 4,246, but the 10 "lost" are
          online_007 / online_008 functions p4x renamed, looked up by their new names in the old objects.
  p5x_d   everything in the tree after the split, with the half-done graphicsmgr.h work: 4,250. Lost 0x2AEA0 0x33740 0xBA6A0 0xEDDC0 0xF2570 0xF9410. None is in a
          file of mine; 0x2AEA0 and 0xBA6A0 are ties (padscan), the other four I did not trace. Look at them when that batch lands.
- Ties: padscan gives 0x5C380 0 at 5 of 16 pads, 0x5F4A0 0 at 3 of 64 (measured before the split), 0xBA6A0 0 at 5 of 8, 0x2AEA0 0 at 5 of 8.
  So "0 lost" holds except for ties. 0x5F4A0 stayed lost with both pads I tried.
- /OPT:REF was not re-run after the split.

RULES
- A header that every widget file includes must pull in nothing new. component.h with core/matrix.h behind it (+420 lines) turned 0x5F0A0, 0x5F4A0, 0x5FD30
  and 0xBA6A0 in the harness (p3x saw it); with a header that includes nothing all four are 0 again. Check load-order ties after a header change.
- An inline member that is called because the inliner's budget ran out is the game's out-of-line function: annotate the inline, do not add a plain twin.
- Replacing a wrapper by the real call can change the callee's frame in the link only (0x1ADA40): relink after such a change; the cure is a static
  __forceinline step in the caller.
- A text in the const block is `extern const char x[]`; in the string pool it is a literal.

OPEN
- 0xA59A0: in p2x's final link both operands had the same address before the data redirect too (default.exe: 0x95E258 twice), in ltcgfull_i30 two addresses.
  I did not find the cause. The two were written in ways the game does not use (a finished number in the wrong file, a run-time constructor); now
  s_scrollPivot is a plain struct and 0x56ECCC / 0x56ECD8 / 0x56ED58 are set at start-up in C_vt_003AC0C0.cpp from the same values as in the game (0x299FA0,
  0x299FC0, 0x29A000). Look at 0xA59A0 in the next final link.
- Not fixed, second names: LobbyRequestGetId = 0x1B35F0 (EA library function), SetScreenSpaceOffsetCall in water.cpp = 0x34E4E0.
- 0xFC3D0, 0x1A9930, 0x1A99F0 are still not emitted with /OPT:REF: only start-up code calls them (item 5).

MERGE ITEMS
- Func_ED140, Func_E3980, Func_CCC90 are the Release functions of their widgets (about 280 calls in 40 files): rename when nobody else edits those files,
  then drop the three aliases.
- PC port: port/gamegaps/{nullslots,widgetnops,widgetgaps,childgroup_alias,racegaps}.cpp adapted, NOT BUILT. src/ now defines the members they defined.
- tools/datadefs.py would put 0x56ECCC / 0x56ECD8 / 0x56ED58 back into C_vt_003AC08C.cpp (it goes by address).

BEHAVIOUR: no change intended; the values made at start-up are the same numbers as before (496; 600, 96; 224).
Split corrections: none. Proposed config/symbols.csv rows: none.
Files: src/ {app/discerror, render/{radialblur,shadow,water}, frontend/{loadscreen,screenmgr,widgetmgr}, frontend/flow/C_vt_003AC128,
  frontend/screens/{screens_010,screens_021}, frontend/online/{C_vt_003AC094,xblserver,C_vt_003AC0C0,C_vt_003AC08C},
  frontend/widgets/{C_vt_003AB480,C_vt_003AB588,C_vt_003AB5A0,C_vt_003AB5A8,carstats,widgets_002,widgets_007}, cg1/online/online_007,
  cg1/render2d/refcounted_3a9aec, cg1/fs/fs_001, camera/cameratuning, score/{score,boostbar}, ai/ai_014, track/track_002, debug/entitymgr, net/netsession,
  core/objdata}.cpp; include/ {ai/aiavoidance, cg1/childgroup, cg1/groupchild (new), frontend/component, frontend/screenmgr, physics/physicsdebug,
  frontend/online/{screenclasses (new), onlinescreens, screens_*: ABE04 ABE74 ABE7C ABE84 ABECC ABFA4 ABFAC AC0C0 eatos online_004 xblserver}}.h;
  harness/ drivers of ai_014, C_vt_003AC128, C_vt_003AC0C0, screenmgr, widgetmgr, carstats, shadow, water.lobby, refcounted_3a9aec, fs_001; port/gamegaps (5 files).
Scratch: build/agent_p5x/ (vtcheck.py, rlall.py, slots.py, check.sh).

o5x: 0x44CFC8..0x44D240 is ONE typed object, g_calculatedData; final checks for o4x + o5x together (Opus, 2026-12-26)
====================================================================================================================

RESULT
- CB3ProfileCalculatedData g_calculatedData (0x278 bytes, include/profile/calculateddata.h, defined once in src/core/zerodata.cpp) replaces g_carUnlocked
  and about 30 globals and macros behind it. Every user reads members, for all compilers. n13x's four x86-only blocks for it (profile_001, loadscreen, screens_021,
  C_vt_003AB538) are gone, also esc694's second name for 0x44D00B with its /alternatename. No old name is left in code, only in old comments.
- Harness, whole tree, both batches: 4,252 of 4,254, no ERROR. 0 lost against o4x's run; loadscreen and statkeys build again.
- Relink o5x_3 (both batches, 74 objects, real tree, on ltcgfull_i29): 4,248 -> 4,254 of 4,257. Gained 0x4A470 0x5B670 0x5C380 0x5F4A0 0xB0AC0 0x11D460 0x1AB820.
  LOST 1: 0x186030 (6). So "0 lost" is NOT reached. See OPEN.
  0x1C340 0xEFF90 0x61FC0 0xB4B10 0xF31E0 0x73CE0 0x1BFD0 all match there.

va       | size | harness / link before -> after | status | note
0x1B2B0  | -    | 0 / 0 -> 0 / 0   | MATCH | typed members instead of byte offsets
0x1B3A0  | -    | 0 / 0 -> 0 / 0   | MATCH | 16 with the stores written out; one loop per count
0x1BFD0  | -    | 0 / 0 -> 0 / 0   | MATCH | one name for 0x44D00B now
0x1C9D0  | -    | 0 / 0 -> 0 / 0   | MATCH | esc338's view struct is not needed any more
0x1D4C0  | -    | 0 / 0 -> 0 / 0   | MATCH | SProfileStats gone
0xD2D50  | -    | 0 / 0 -> 0 / 0   | MATCH | 16 in about 40 forms; the crash cell as a by-value parameter
0x186030 | -    | 0 / 0 -> 0 / 6   | MATCH in the harness, differs in the link | physics/corona.cpp, touched by neither batch
0x5CA10  | -    | differs / differs | not mine |  open before
0xF2010  | -    | MATCH / differs  | not mine |  open in the link before

OPEN: 0x186030, a tie on the number of symbols in front of the file (two neighbouring loads exchanged)
0 at 56 of 64 symbol pads, 6 at 8 of them (padscan.py). The object's new symbol count lands on one of the 8. Fix found, NOT APPLIED, because corona.cpp was not given to me:
    src/physics/corona.cpp, FxCar186030:   Q2.x = r;  Q2.z = r;  Q2.y = 0.0f;      (now x, y, z)
Harness: 0 at all 64 pads, the other 53 functions of the file unchanged at every pad (build/agent_o5x/f/cor.py qylast, chk/pad_qylast.txt). No behaviour change.
Not proved in a relink. To do so after the edit: `python build/agent_o5x/rlall.py NAME` (it takes every src file changed since 90afaf8a7, so corona.cpp comes along).

RELINKS: 3 INSTEAD OF 2
o5x_1, o5x_2 from the scratch tree (4,246; 4,248), o5x_3 the final one for both batches that the coordinator asked for. o5x_3 leaves out the snapshot's two stand-in objects
of the old event-request names, as o4x did.
It used game_010.cpp, render_001.cpp and entitymgr.cpp as committed; render_001.cpp has been changed since by o3x.

FALSE LEADS / COST
About 90 harness builds of scratch files, 68 of them for 0xD2D50.

CHECKS
Done on the real tree: progress.py whole tree; difftest 0x1B2B0 0x1B3A0 0x1BFD0 0x1D4C0 0x1C9D0 0x1DE50 0xD2D50, all SAME (0x1D4C0 covers only 44% and passed 82 of 83 trials,
the last one gave no verdict);
xcuvals --operands (8 main TUs, 0 rows); datacheck (nothing in the files changed for this object; 0x5F0A0's WRONG 0x4D3408 / 0x4D340C is o4x's file, not looked into); argroles and
switchcheck (8 main TUs, nothing crossed); annbind.
gate o5x: 0 errors, 0 warnings before this report named o4x's files; with them named 2 errors, both "merge item" (o4x changed existing lines of eventrequest.h and raceobj.h, its report says why),
and 1 warning for a comment in render_001.cpp (o3x).
Not done: tuscore --save / --cmp (progress.json before and after compared instead, per function); argroles / switchcheck / xcuvals on the other 36 TUs; fieldcheck (reads NONMATCHING functions
only); a full ltcgfull run; any PC build.

BEHAVIOUR
Intended: none in the game's logic. In a real link of ours it matters: 0x1B3A0 clears and 0x1B5C0 copies 0x278 bytes from 0x44CFC8, and only the parts are now sure to lie there.
For other compilers the medal grid copies one 20-byte struct per getter call. port/ names none of the old globals (one comment, port/xd3d/device.cpp:694).

NEW RULES (docs/research/ltcg-matching.md "o5x", one line in docs/RULES.md)
1. A global that only harness_objects.csv's support file defines does not count as escaped: define it in a /GL driver and escape it there (0xD2020 2, 0xE7640 2, 0xBE250 301).
2. Three hoisted loads of one symbol: a by-value struct parameter for one cell changes the order (0xD2D50).
3. One loop per field keeps float stores in front of a clear (0x1B3A0).
4. Two names for one address are a sign of a missing object (0x1BFD0).
5. Try the store order of one vector with padscan.py --spec before calling a function a flipper (0x186030).
docsplit.py was run as CLAUDE.md asks; the file had passed 700 KB, so it moved the older sections to the NEW file docs/research/ltcg-matching-4.md. Land both.

CONFIG
data_cppescape.csv: the 18 rows for parts of this object removed (the relink holds without them). harness_objects.csv: g_calculatedData for g_carUnlocked and g_profileStats.

MERGE ITEMS
1. config/symbols.csv (not edited): row 0x0044CFC8 is still named g_vehicleUnlocked and should be g_calculatedData. The rows of its parts (0x0044D00B, D068, D0CC, D0F0, D0FA, D104,
   D118, D122, D127, D134, D13C, D140..D14C, D150, D15C..D168, D16C, D1B8..D1C4, D23C) are members now; names in calculateddata.h. No new address, so no new rows.
2. 0x186030: the edit above.

LEADS
- 0x44D240 g_profileCopyA (0x278) and 0x44D4B8 g_profileCopyB (0x162) are copies of this object / of its SProfileUnlocks head, but g_goalDoneCopy 0x44D4FB, g_44D50F, 558, 5E0, 5EA, 5F4,
  608, 612, 617 are still globals of their own inside the second: the same fault, and RefreshMenuLists 0x62470 reads them. In a real link of ours the copy never reaches those globals.
- The member names of the two slam percentages, the headlines and the car series follow the use in the screens and the PS2 names; m_seriesOpen is the least sure.

FILES FOR THE LANDING
build/agent_o5x/files_both.txt (mine + o4x's files.txt) and, from o4x's own list: config/inobject_keep.txt harness/game/eventrecords.{cgsid,sm,sprintf.nogl}.cpp include/core/inobject.h
include/game/eventrequest.h include/game/raceobj.h src/frontend/screens/C_vt_003ABEBC.cpp tools/membername.py tools/relink.py. include/profile/calculateddata.h and ltcg-matching-4.md are untracked.
NOT from o4x or me, though changed in the tree: src/eaonline/buddyapi.cpp, src/eaonline/tagfield.cpp, src/frontend/render/render_001.cpp, tools/finallink.py.

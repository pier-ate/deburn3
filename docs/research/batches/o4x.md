o4x: the event request 0x463AF0 is one object; n16x's eventrecords.cpp taken over (Opus, 2026-12-26)
=====================================================================================================

RESULT
- Behaviour bug gone: g_eventRequest (0x463AF0..0x463C68, 0x178 bytes, defined once in src/app/feloadtask.cpp) is the only object. 28 names are
  places in it (macros), 21 definitions are gone from src/: g_gameMode, g_gameSubMode, g_fe_463AFC / B00 / B08 / B0C, g_tourSetup, g_463B28,
  g_fe_463B70 / B74 / B78, g_tourRaceArgs, g_tourTrack, g_seriesTable, g_tourEvent, g_fe_463C3C, g_flowMessage, g_463C60, g_tourPairs,
  g_fe_463C65 / C67. Evidence for one object: Reset 0x5E6C0 clears +0x00..+0x177 through one pointer.
- Whole-tree harness run (after all edits but the last comment and the restored g_linkEscapeTour line, whose TU was built again): 4,252 of 4,254, no DRIFT, no ERROR.
- Whole-program relink o4x_5 on build/ltcgfull_i29: 4,252 of 4,257; gained 0x4A470 0x5B670 0xB0AC0 0x11D460 (landed before), LOST 0.

va       | before -> after (harness / link) | status      | note
0x5E8C0..0x5FF80 (11) | 0 / 0x5F4A0 2 -> 0 / 0x5F4A0 2 | MATCH | n16x's form; 0x5F4A0 open in the link, as at HEAD
0xB4B10  | 0 / 0 -> 0 / 0 | MATCH | lost with n16x's file alone, back with one object
0x73CE0  | 0 / 0 -> 0 / 0 | MATCH | 6 in between; the dead slides moved behind the inlined set-up, 2 instead of 3 (about 90 scratch forms)
0x1544C0 0x154800 | 0 / 0 -> 0 / 0 | MATCH | 6 in the first relink, an error of relink.py (below)

OPEN: 0x5F4A0 (2 IN THE LINK, 0 IN THE HARNESS)
n16x's relink on i28 had it at 0. The order also follows the distance between g_game and the file's three strings; in the i29 state 14 symbols fewer stand between them.
By a trace of the link (tr.py, strsim.py) 11 to 25, 28, 29, 47 or 48 symbols more give the game's order. Every function in a file in front of eventrecords.cpp
counts two there (game_010.cpp's helpers come right before it), so settle it last. A symbol pad on the link line moves both and helps only at +28 / +29 (predicted, not linked).

RELINKS: 4 FINISHED INSTEAD OF 2
o4x_1 (showed the relink.py error), o4x_2 (first true state, 1 lost), o4x_3 (2 lost: I had removed g_linkEscapeTour), o4x_5 (0 lost).
o4x_4 did not link, because o5x was in the middle of an edit of loadscreen.cpp. o4x_5 therefore uses the objects compiled for o4x_3, and for C_vt_003AA0F8.cpp the one compiled
for o4x_2. It does NOT contain o5x's changes to flow_018, flow_019, loadscreen and statkeys. o5x takes away about 24 more names, so the ties
(0xB4B10, 0xF31E0, 0x5F4A0, 0x73CE0) can turn again: relink both batches together before calling it final.

TOOLS CHANGED
- tools/membername.py: g_eventRequest in the object table.
- tools/relink.py: exports only data that a full run exports (names with an extern declaration; g_musicCueVolume 0x3EC95C was exported here only and turned 0x1544C0 and
  0x154800), and drops /EXPORT lines of names no object has any more. test_relink.py passes. No null relink with the changed tool.
- config/inobject_keep.txt: the 7 eventrecords rows gone. config/harness_objects.csv: g_fe_463B70 gone.

SOURCE NOTES
- include/game/eventrequest.h: m_events[5] (was 10), m_lobbySlot, m_11C, m_seriesTable, size check 0x178; the OWN_ blocks gone.
- harness/game/eventrecords.drv.cpp: 8 unread names instead of 31; without any 0x5F4A0 is 2.
- g_linkEscapeTour (src/track/C_vt_003AA0F8.cpp) stays: without that one symbol 0xB4B10 and 0xF31E0 are lost in the link.
- CgsID for m_cars not done: n16x's trial lost 0x5EBE0 and 0xB4B10 in the link.
- port/: only mpmenu.cpp (comments) and C_vt_003AC12C.cpp (g_gameMode through the shared headers) name these parts; no edit needed. Not compiled.

BEHAVIOUR
Online races: SetupOnlineRace 0x5FD30 now reads the event the flow states wrote. The same for every other reader / writer pair of the 28 names, among them SLobbyRaceBlock
(flow_019.cpp), which wrote 0xC0 bytes from a 4-byte global on. No other behaviour change intended.

CHECKS
Done: whole-tree progress.py, annbind, gate o4x (0 errors, 0 warnings), argroles and switchcheck on the main TUs (nothing crossed), test_relink. xcuvals --operands ran over the whole tree (36 rows, not compared
with an earlier run). fieldcheck checked nothing: it reads NONMATCHING functions only.
Not done: difftest (no new harness MATCH), a full ltcgfull run, any PC build.

NEW RULES (docs/research/ltcg-matching.md "o4x", docs/RULES.md)
1. A function that clears or copies a whole object gives its extent; every global in it is a place in it.
2. A sum's operand order on symbol numbers: put the filler between the two numbers that must differ (opsort.py per form).
3. A match lost in a relink: compare link.rsp with the snapshot's first.

LEADS
- g_frontEndRequest 0x463C78 (0x3A0 bytes in harness_objects.csv) has the same fault: g_fe_463C98, CE5, CE6, CE8, CE9, D48..D57 are globals of their own although 0x463C98 is its m_20.. area.
- symbols.csv 0x00463AF0 is still named g_fe_463AF0; it is g_eventRequest.
- CEventView (flowscreens.h), CEventCars (eventcars.h), STourSetup (toursetup.h) and SLobbyRaceBlock are views to fold into CEventRequest.

FILES FOR THE LANDING
build/agent_o4x/files.txt (61) and: include/core/inobject.h include/game/eventrequest.h include/game/raceobj.h src/game/eventrecords.cpp harness/game/eventrecords.{drv,cgsid,sm,sprintf.nogl}.cpp
src/frontend/screens/C_vt_003ABEBC.cpp tools/membername.py tools/relink.py config/inobject_keep.txt config/harness_objects.csv docs/research/ltcg-matching.md docs/RULES.md
Shared with o5x at hand-back (both batches' hunks): src/frontend/flow/flow_018.cpp, flow_019.cpp, src/frontend/loadscreen.cpp, src/online/statkeys.cpp, config/harness_objects.csv, perhaps harness drivers.

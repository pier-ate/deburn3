q5x (Opus), 2026-12-26: src/ closer to the original's file bounds

RESULT
No function of this batch was decompiled; every function that was moved matched in its harness when it was moved. I have NO clean 4,254 run: other agents were
editing the tree. Best whole progress.py --no-map: 4,240 of 4,240 attempted match, EA 433/433, 14 functions of 4 files without a build. The very last one: 4,227 of
4,227, 27 functions of 6 files without a build (assets_011 and assets_r417 broke in between, both somebody's work in progress). See "In the way". Make one run of the
whole tree when the others have stopped, before landing.
Logs: build/reports/filemerge.tsv, build/reports/sortfiles.tsv, build/agent_q5x/*.log.

va | size | result | attempts | note
(moves, not decompilation: the files are the units here)

1. FILES JOINED (26 source files gone)
  game_001, game_003, game_006 -> game/game_002 | game_007, game_008 -> game/locks | gamemodes_015 -> gamemodes_013
  gamemodes_002, 003, 004, 005 -> gamemodes/C_vt_003AAE48 (row 35, CB3GameMode) | gamemodes_012 (28900) and 28940 -> gamemodes_011
  hud_010 -> hud_009 | score_001, score_002 -> boostbar | traffic_004 -> traffic_003
  C_vt_003AC054 -> screens_002 | C_vt_003ABEC4 -> screens_015 | screens_013 -> screens_014 | screens_022 -> C_vt_003AC0D0
  online_003 -> C_vt_003ABDFC | online_005 -> C_vt_003AC094 | C_vt_003AC084 -> online_001 (968F0) and C_vt_003ABF84 (96A90)
  widgets_004, 005, 006 -> C_vt_003AB4D0 | C_vt_003AB548 -> widgets_011
2. FUNCTIONS MOVED INTO A FILE THAT EXISTS
  56DB0 -> hud_012 | 59840 -> hud_014 | 75DB0 -> C_vt_003ABDE4 | 85590 -> screens_023 | D3EA0 -> C_vt_003AB5D0 | F0DF0 -> C_vt_003AB558
  E9D20 -> widgets_007 (by hand) | 13E5B0 -> audio_003 | 1BF590 -> cg1/online/online_010 | 18C2C0 18C3B0 18C3C0 18C3D0 -> vehicle_010
3. NEW FILES (18)
  gamemodes_007 cut into C_vt_003A9B18, C_vt_003A9048, C_vt_003A9D50, C_vt_003A99A8, gamemodes_r043, gamemodes_r044 (rest: 0x3A9170, row 42)
  gamemodes_013 cut into C_vt_003AA240, C_vt_003A9528, C_vt_003A98A0 (rest: CModeCOnline, row 50)
  app_r024 (20CD0), hud_r117 (5A390), hud_r119 (5A920), physics_r381 (131780 1318F0), world_r509 (19E2A0), vehicle/C_vt_003B11A0 (18E670),
  cg1/online/online_r549 (1BEEF0), online_r550 (1BEF30 1BEFF0), cg1/audio/audio_r577 (1C9500 1C9580)
4. ADDRESS ORDER: about 115 files sorted (148 files / 1,328 functions out of order before, 32 / 334 now; 22 of the 32 are frontend/widgets, left to q6x).
   Not sorted, put back: ai_016, C_vt_003ABF9C, game_010, score, track_002, surfaces, trafficmodels (a macro or a type between the functions has to go
   to the head by hand); not tried: C_vt_003B1188, playercarrumble, camera/C_vt_003A93D0.
5. ROWS: 15 rules added to config/xcu/row_rules.csv (game modes 243A0-2C080 = rows 36-51, and 380D0-389E0 = row 71). Starts: high 262 -> 289, medium 124 -> 100, low 199 -> 195;
   functions with P >= .9 for their row: 2,152 -> 2,347. Rows 59-97, 121-125, 344-588: no better evidence found (below).
6. config/tu_split.csv is generated: tools/tusplit.py, run by filerows.py --write (675 lines, 520 files; --check says "up to date"). Checked with it: datadefs.Owners() (every
   path exists; 0x4AEDDC -> gameobj, seg 0), and finallink.tu_of() against the annotations: 1 of 4,257 differs, the
   compiler's 0x11000, which has no source by design. integrate.py was not run (it takes a report).

NOT DONE
  FAE00 net_004_panelex -> net_004: differs in the merged harness in all three ways; 22 other harnesses have their own stand-in of it. Put back, both match.
  526C0 hud_008 -> hud_009: both drivers define the widget globals and classes (CB3HUDCrashCombo ..).
  ECA20 ECB60 ECE60 ED090 ED140 ED280 widgets_007 -> widgets_009: q6x is in that folder. The `#ifdef B3_MVP .. #pragma comment(linker ..)` block goes with ED140.
  120BA0 surfaces -> traffic_001: g_fsink twice in the two drivers.
  Row 378 (122D00-123FD0 of playercarrumble, 125100-126520 of C_vt_003B1188 -> traffic_r378): 122D00 loses its match in the first cut; doubled definitions in the second.
  18DE00-18E3E0 vehiclemodel -> C_vt_003B1204: 18C940 and FindFreeRoadNode 18E2F0 must stay in one file (18C940 differs, 18E2F0 is not emitted), so row 488's start is doubtful.
  gamemodes_016 (the copy of NormaliseLength 2C0D0) -> track_001 (row 52): filemerge refuses two folders.
  Low-confidence moves (663): not touched, as the task said.

IN THE WAY (not mine)
  Another agent joined assets_006/007/008 into assets/vehiclelist with tools/filemerge.py while I finished. At my last run these did not build:
  flow/flow_004, flow/C_vt_003AC13C, widgets/C_vt_003AB530 (they include harness/assets/vehiclelist.assets_006_cgsid.cpp, now called vehiclelist.cgsid.cpp) and track/C_vt_003AA0F8
  (2 unresolved names). I left them alone. xcuvals --check: 4 wrong values, the ones I saw are kFrameUVUVs in render/render_026.cpp, a file this batch did not change.

NEW RULES (docs/research/header-constants.md "More files cut and joined", one line in docs/RULES.md)
  - A method several vtables hold stands in the file of their common base class, or in the first file with an equal folded copy (27700; 25930 and 25970 are in the tables of
    0x3A99A8 and 0x3A9B18). The first plan cut files on one label and was wrong for rows 37-48.
  - A row's own constant proves something only when few functions of the game read the value: 4.8 (only 27AD0, row 44), 1/96 (only 38200, row 71). Over all rows such rare
    constants agree with the cut 142 times and disagree 120 times, mostly far away, so they are no general test.
  - After moving code between files run the whole progress.py. My game_006 merge, finished by hand, had broken the links of 24 other harnesses; I found it only
    later, by the whole run. Repaired: 22 drivers got /FORCE:UNRESOLVED, profile/profiles.standins.cpp got UpdateRumble; all match again.

TOOLS
  filesplit.py: --try, --undo, a pair of inline_depth per function, annotations go down to their function, prototypes, two folders.  filemerge.py: three ways, --move, --keep / --undo.
  harnessrepair.py (new), sortfiles.py (new), tusplit.py (new), funcsort.py (#else braces, prototypes with their types, includes to the head).
  Tests: test_filesplit.py (10) and test_funcsort.py (7) pass. harnessrepair, sortfiles, tusplit and --move have no tests of their own.

port/src OVERRIDES (port/ not edited)
  hud_012: has 56DB0 now, the override needs it | hud_013: lost 59840 | hud_014: has 59840 now
  Only the order of the functions changed: ai/C_vt_003A94F4, screens/C_vt_003ABEEC, screens_021, game/gameobj, render/radialblur, render_009, water

BEHAVIOUR DIFFERENCES: none intended; only whole items moved. Not proven by a link: no whole-program link was made.

MERGE ITEMS
  - gate.py q5x fails only on "tracked file deleted" (83 lines, a few of them the other agent's assets files): needs --force-gate.
  - The order of the functions and the number of files change the whole-program link: compare ltcgfull before and after (g_game's file gameobj.cpp is sorted too; q1x should re-read it).
  - annbind.py: 3 annotations bind to a helper: 38200 (render_006), 488A0 (C_vt_003AB368), FF0E0 (C_vt_003AC6E8). tuscore.py mis-scores those; the helper goes above the annotation.
  - Old names left: config/symbols.csv notes (gamemodes_005, hud_010), config/ltcgfull_order.txt and tools/ltcgfull.py (C_vt_003AC084), include/gamemodes/modec.h, include/hud/positionwidget.h,
    include/core/vec4.h (gamemodes_016 stays), port/web/f2u_fixes.json (traffic_004), config/waves/*.json (history).
  - src/frontend/widgets/widgets_007.cpp has about 37 include lines (core/consts/*, 37-73) from C_vt_003AB500 that E9D20 may not need; q6x was in the file.
  - CLAUDE.md, for its owner: `python tools/sortfiles.py`, `python tools/tusplit.py --check`, `python tools/filesplit.py --try`, `python tools/harnessrepair.py TU --write`.
  - docs/research/file-split.md still describes the first tu_split.csv.

CHECKS
  progress.py --no-map: per file through the tools, whole tree five times (more than the two I should have used, because of the broken harnesses).
  annbind, docrefs (0 OUTSIDE, 0 NOFN), undefdata (46 rows "ours", not compared with HEAD), switchcheck (1 CASES row, 1BDE00 in online_007, not touched here), argroles (run, its
  rows not read), xcuvals --check, gate.
  NOT done: whole-program link, smoke test, PC build, integrate.py, comparison of undefdata / argroles / docrefs --cites (58 unresolved) with HEAD.

symbols.csv: only the file column of moved functions changed; no new rows.

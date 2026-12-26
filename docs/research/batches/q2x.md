q2x (Opus), 2026-12-26: rows of config/xcu/header_profiles.csv <-> functions <-> files of src/

RESULT
1. Rows -> functions: 586 of 589 rows have their code range (3 rows have no code of their own). 4,257 functions, all placed.
   Confidence of a file's start: 265 high (P >= .9), 121 medium (>= .6), 199 low. These are weights of the evidence, not a measured error rate.
2. Plan: link order of all files, 889 functions that still change file (42 high, 101 medium, 746 low confidence), 150 files with functions out of address order (1,334 functions).
3. Moves carried out: 39 new files split off (103 functions), 24 files merged into their neighbour. 0 matches lost: whole tree 4,254 of 4,254 (and 433 of 433 EA) after the last
   source change. No function was a matching target of this batch, so there is no per-function attempts table; the moved functions are listed below.
Not carried out: 21 merges that the tool tried or refused (reasons below), everything at low confidence, sorting of files (plan only), the game-mode file gamemodes_007.

FILES
config/xcu/row_functions.csv   row, first_va, last_va, n_funcs, start (high/medium/low), start_p, row_p, evidence, why, classes, present files, ps2_file, ps2, target
config/xcu/link_order.csv      order, row, src (target), present, note: for the link tools. Files without a function of the game stand at the end, place not known
config/xcu/file_moves.csv      va, name, from, to, row, confidence, kind (split / merge / inline copy)
config/xcu/file_sort.csv       file, functions, to_move, first_wrong
config/xcu/row_rules.csv       30 ranges put into rows by hand, with the reason
tools/filerows.py (+ filerows_plan.py)  the alignment and the four files above; --rows, --funcs show the evidence; 9 s, no compile
tools/filesplit.py             functions into a new file, harness included; --plan
tools/filemerge.py             one file into another, harness included; --try keeps it only when every function of the file and of all harnesses that include it matches
tools/test_filesplit.py        8 tests, OK
docs: header-constants.md "Rows and files", batch 2 of its table; one line in RULES.md

HOW SURE
Solid: rows 126-327 (menus, pages, screens, online, widgets). The 56 menu states and the 56 rows with highlightfade.h stand one against one, and the 4 states that read data of their own
  (0x698E0, 0x6B920, 0x6BC40, 0x6D4C0) fall on the rows that own it.
Weak: rows 35-57 (game modes), 59-97 (render), 121-125 (loading screen), most of 344-588: neighbouring rows with the same headers and no constants. row_functions.csv marks each start.
PS2 file names: 64 rows (52 from names, 12 only by alphabet between two known rows). The other 522 keep our file name; I renamed no file to a PS2 name.

RULES (docs)
- one vtable class = one source file
- header-inline copies stand at the head of the first file that needs them; one-line inline virtuals where the vtable is made (0x15570-0x157xx in g_game's file)
- constructor and drawing function of a 2D object are one file (rows 328-343)

SPLITS DONE (old file -> new file, row, functions)
ai_001 -> ai/C_vt_003AA0DC (459: 168BF0), ai/C_vt_003A9044 (460: 168CF0)
worldtime -> app/C_vt_003A9E5C (14: 1A8F0-1AF30, 8)
audio_014 -> audio/C_vt_003AD190 (403: 149FE0-14A490, 6)
cameratuning -> camera/C_vt_003A9C28 (15E060 15E550 15EF00), camera/C_vt_003A94FC (15EF20 15F0A0 15F270)
strikeout -> hud/C_vt_003AB38C (54610-54C60, 8); hud_010 -> hud/C_vt_003AB3B0 (53ED0 54240 542D0)
net_002 -> net/net_r341 (FAC70); profiles -> profile/profile_r031 (21B40)
race_003 -> race/C_vt_003A94F8 (168260), C_vt_003A9510 (167EC0 167F50), C_vt_003AA0D8 (168170)
playercarrumble -> vehicle/C_vt_003B1120 (119F40-11A720, 6)
filedevice -> cg1/fs/C_vt_003AAD78 (1B3CA0-1B3E20, 7)
flow_003 -> C_vt_003AC10C; flow_004 -> 13C; flow_005 -> 160, 1B4; flow_006 -> 134; flow_007 -> 11C; flow_013 -> 140; flow_014 -> 118; flow_018 -> 120, 1A4, 1C4, 1C8, 1D8; flow_019 -> 144, 1A8
eatos -> frontend/online/C_vt_003AC02C (8DC60-8EF30, 7); render_001 -> frontend/render/render_r329 (F24A0 F2570)
screens_014 -> C_vt_003AC05C; screens_017 -> C_vt_003AC0B0; screens_019 -> C_vt_003ABE5C, C_vt_003AC09C; screens_021 -> C_vt_003AC004; screens_026 -> C_vt_003ABEA4
widgets_010 -> C_vt_003AB590
exact lists: build/agent_q2x/splits.txt. The new files' names are placeholders (class or row number).

MERGES DONE (gone -> into)
cg1/movie: movie_002 -> movie_001, movie_003 -> movie_004
frontend/online: online_002 -> password
frontend/screens: C_vt_003ABE2C -> screens_012, C_vt_003ABEDC -> screens_004, C_vt_003AC00C -> screens_006, cheats -> screens_009, screens_003 -> screens_002, screens_005 -> C_vt_003AC0A4,
  screens_007 -> C_vt_003ABEBC, screens_016 -> screens_017, screens_020 -> C_vt_003ABFB4, screens_031 -> C_vt_003ABF1C
frontend/widgets: widgets_003 -> C_vt_003AB5A0, widgets_008 -> widgets_009
game: game_004, game_005 -> game_002; gamemodes: gamemodes_010 -> 009, gamemodes_014 -> 013
physics_005 -> vehiclephysics, track_003 -> C_vt_003AA0F8, traffic_005 -> traffic_003, world_010 -> world_009, world_012 -> world_011

MERGES NOT DONE (put back as they were), what stopped them
game_001, game_006 -> game_002     CPad::IsComboHeld, ClampedButton16 defined in two harness files
game_003 -> game_002               the harness of game_006 has a second CInput::UpdateRumble
game_007, game_008 -> locks        virtual stubs of CStatusTable in two harness files
gamemodes_015 -> gamemodes_013     duplicate symbols (not looked into)
C_vt_003AC054 -> screens_002, C_vt_003ABEC4 -> screens_015, screens_022 -> C_vt_003AC0D0, screens_013 -> screens_014   the two families of screen stand-ins (fe_standins.h / screen_standins.h)
online_003 -> C_vt_003ABDFC, online_005 -> C_vt_003AC094   storage of different size, stand-ins only one driver has
widgets_004, 005, 006 -> C_vt_003AB4D0; C_vt_003AB548 -> widgets_011   g_eventKinds, CFeTexDict::Free defined twice
net_004_panelex -> net_004         0xFAE00 no longer matches (the file was split off for that, config/inobject_keep.txt g_feArrowTexture)
score_001, score_002 -> boostbar   the harnesses of gamemodes_013 / playercarrumble that include them stop compiling
traffic_004 -> traffic_003         CTrafficAxle differs in the two files
hud_010 -> hud_009                 another harness includes hud_010.standins.cpp
Functions that go to an EXISTING file from a file that stays (56DB0, 75DB0, 85590, 968F0, 96A90, D3EA0, E9D20, ECA20-ED280, F0DF0): not tried; filesplit to a scratch name, then filemerge.

MERGE ITEMS
- gate.py q2x: 53 errors, all "tracked file deleted": the 24 merged source files and their 29 harness files. Every definition of an object or plain function in HEAD's src/ is still there exactly as
  often as before (build/agent_q2x/dups.py: none lost, none doubled). Needs --force-gate, or the gate needs to accept a file whose functions are all in another one.
- config/tu_split.csv still has the old ranges: integrate.py will print "not a TU" / "outside its range" warnings, finallink's name lookup and datadefs.py's owner rule read it too. It should be
  made from row_functions.csv; I left it because datadefs / finallink have other owners.
- The link orders by lowest function address (ltcgfull --order addr, finallink), so the new files fall into the game's order without a change. link_order.csv is only needed for files without functions.
- Whole-program effect of the 63 file changes is NOT measured. If a function is lost there, look at the new file's place first, then at splits / merges one at a time (relink.py).
- comments that still name a removed file: include/gamemodes/modec.h, src/physics/corona.cpp, src/vehicle/playercarrumble.cpp, tools/mkbatch.py
- CLAUDE.md, one line: `python tools/filerows.py [--write | --rows A B | --funcs LO HI]   # (q2x) the original source file of every function (config/xcu/row_functions.csv, link_order.csv, file_moves.csv);
  tools/filesplit.py --plan high / tools/filemerge.py --plan high --try carry the moves out (header-constants.md "Rows and files")`
- header lists: a split file got all includes of its old file, not the row's own list; hdrconsts.py's forced include (batch 1) decides there.
- symbols.csv: the source column of the moved functions was changed by the tools; no new rows proposed.

SPLIT CORRECTIONS (rows and file bounds): row_rules.csv; the ones that move code most: 0x15510-0x17740 is one file (row 8); 0x17750-0x18280 CInput is one file (row 9), not six; 0x21920-0x21A50 is row 30, not
the disc error screen's; 0xB52A0-0xB53F0 is its own file (row 280); 0xF9C00 and 0xF9CE0 belong together (row 338).

CHECKS
progress.py whole tree: 4,254 / 4,254, no error row (once, after the last move). I compared match counts, not tuscore.py scores; with every function matching before and after that is the same.
annbind 0; argroles 0 rows; switchcheck: 476 same, 1 CASES row, 4 NOBUILD (locks, gamemodes_013, screens_002, C_vt_003AB4D0: rebuilt afterwards, all match, switchcheck not repeated)
xcuvals --check: 0 wrong. undefdata: nothing of mine new. docrefs: ran, 308 suspicious; not compared with the count before.
NOT DONE: whole-program link, play or PC build, tests on another tree than this one.

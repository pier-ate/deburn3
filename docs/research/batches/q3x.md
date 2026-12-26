q3x: data our source defines with wrong or missing values (2026-12-26)
=====================================================================
Result: 18 wrong objects / reads found, 18 repaired. 0 matches lost. No whole-program link was made; the values the repaired functions
read in a link still have to be confirmed with `python tools/linkvals.py LINKDIR` after the next one. Nothing committed.

1. Repaired (address | object, file | was | is now | reader | what it changes in play)
--------------------------------------------------------------------------------------
0x4182A0 | g_streakDefs[24], core/gamedata.cpp | only record 0, and its +0x5C.. slid by a padding array | all 24 (core/streakdefs.inc)
         | CStreak::Init 0x35740 | smoke, snow, gravel, glass, fire and debris streaks: every type but the first had no segments and no colour
0x418EA0 | g_trailDefs[6], render/render_007.cpp | only colours and life of record 0 | all six (render/traildefs.inc)
         | CTrail::Init 0x36450, AddPoint 0x365D0, AllocTrailMemory 0x380D0 | spark / light trails: gravity, drag, number of points, five of six types
0x419188 | g_fe_419188[2][5], new, core/gamedata.cpp | read as g_trailDefs[6], past that table | 1 1.5 1.5 8.8 8 / 0.5 1 1 8.8 8
         | C_vt_003AB478::Setup 0xB8850 | start values of that front-end widget's five animated numbers (were neighbouring data)
0x419B90 | g_fe_419B90[100], core/gamedata.cpp | row 0 only, count 0 | 100 rows (core/vehiclepaths.inc)
0x41A360 | g_fe_41A360[28], core/gamedata.cpp | count 0 | 28 rows (core/eventpaths.inc)
0x3ED118 | 62 path arrays g_uiItems.., 1,023 segments | missing | core/uipaths.inc (121 KB of text)
         | C_vt_003AB4D0: 0xD8530 0xDB4E0 0xE1CA0 | front end: the lines from a vehicle / event to its place on the map were never drawn
0x41A440 | g_trafficHornTimes[25], core/gamedata.cpp | first 4 numbers | five patterns of five
         | 0x1A6B40 | traffic horns: in four of the five patterns the steps ran out within five frames instead of over three seconds
0x407888 | g_fe_407888, core/vecdata.cpp | (0, 32) | (480, 32), x made at start-up by 0x2AAA30 | 0x7A030 | extent of the team crash tally on the results screen: its width was 0
0x406EC0 | g_fe_406EC0, widgets/C_vt_003AB518.cpp | (0, 0) | (0, 71) | 0xC3370 | place of that widget's root: 71 pixels too high
0x4D60EC | kBarWidth, render/eatrax.cpp | 0.862365603 | 0.862365544 | 0x2DF00 | EA Trax bar, last bit only (needed for the exact link)
0x403DA0 | g_fe_403DA0, core/gamedata.cpp | 564 floats | 2 (1, 1)  } the rest were other files' constants: no change in play, but 0x4046A0's
0x4046A0 | g_fe_4046A0, core/gamedata.cpp | 420 floats | 2 (1, 1)  } copy held eatos.cpp's layout a second time
0x394158 | g_onlineRowTexts, online/C_vt_003ABE74.cpp | 11 elements | 16 | 0xAAD00 | five column captions of the online game list were wrong texts
0x406A30..84 | g_feTune (macro over seven objects), widgets/C_vt_003AB578.cpp | read through the game's distances | the objects themselves
         | Update 0xBF5F0, Slot0 0xBF7F0 | car cursor: size, picture part and slide-in place of the two arrows / bars
0x406C60 | g_fe_406C60 as CVec2[4], widgets/C_vt_003AB540.cpp | defined nowhere: zeros | the four objects (48,192) (0,1) (560,96) (560,240)
         | 0xC1630 | chat / help log, layout style 0: box at 0,0 with no size
0x5576B0 | g_feUnitUV5576B0, backgroundopen.h + 2 files | defined nowhere: zeros | g_feIconUVs[0]
         | 0xB9620, 0xD5180 | full-screen background picture and the notification icon showed one texel
0x56FD98 | g_fe_56FD98, widgets/C_vt_003AB4F0.cpp | defined nowhere: zeros | g_fe56FD98[4]; g_uvTopLeft / g_uvBottomRight are places in it
         | 0xB9D10 | picture part of the fader's top strip
0x3F7B0C | g_minusSign | zero stand-in | '-' in core/pooldata.cpp (native: its value must stay hidden) | 54 reads | no number showed its minus sign
0x391CB4 | kValues, screens/screens_024.cpp | `g_fe_391C8C[cursor + 10]`, past that table | kValues[cursor] = 4 / 6 / 8 | 0x85AC0 (instruction 0x85B95)
         | the third option of screen C_vt_003AC0E0: any number, not 4, 6 or 8

2. Understood, not wrong (allow lists config/xcuvals_ignore.txt and config/linkvals_ignore.txt hold the reasons)
----------------------------------------------------------------------------------------------------------------
- g_world, g_netSession, g_localSlotA: vtable pointers made by start-up constructors; see 4.
- g_soundMgr tail = g_vehicleAudioMgr; s_buttonUV = constructor in another file; kUvSel = table split by the link; pool constants by name.
- Tables whose smallest index is not 0 (10 operands), one- and two-byte reads next to other data. Each compared on both sides from the
  smallest index on; that comparison is what separated 0x391CB4 from them.
- 13 initialised aggregates with padding members and 6 short array initialisers in the text: every one with an address compares equal; the
  short ones are zero fills. This compiler has no warning for a short initialiser (/W4), so the text scan was a script: build/agent_q3x/textscan.py.

3. Not written into the repository (large assets)
-------------------------------------------------
g_globalFont 0x3E7B98, g_smallFont 0x3E7BA4, g_headFont 0x3E7BB0, their dictionaries 0x3E7B9C / A8 / B4, and g_resourceImages 0x3E7B9C: about 128 KB of
fonts and pictures from 0x3C84D8. They stay zero in a link from source alone.

4. Merge items (not mine)
-------------------------
- g_world 0x60EA00 (constructor 0x1A9930, start-up 0x2CB2E0) and g_netSession 0x572980 (0xFC3D0, 0x2B7CD0): our start-up code does not call them. A build
  without the initialiser blob needs the calls (a B3_MVP version is in entitymgr.cpp).
- p8x: C_vt_003AC13C.cpp reads g_fe5501F4_, g_fe550886_, g_sfx411BE4_, g_sfx411C15_, g_fe44CFC0_, g_eventDb4D1FE8_ as objects of their own: zero for ever,
  while the owners write their members. xcuvals lists 44 such names as UNDEF0 (zero in the game too, so --check does not fail on them).
- progress.py's full run stops with FileNotFoundError when a source file is moved while it runs (q2x's moves; happened twice today).
- PC build: any override under port/ that replaces one of the objects in 1 can go. I did not look at port/.

5. Tools
--------
- tools/xcuvals.py: `--check` (exit 1 on a wrong value or a file that does not compile), classes UNDEF / UNDEF0 / PAD / PTR? / ZERO?, sizes of vector forms.
- tools/linkvals.py, new: values the functions read in a finished link. On build/ltcgfull_i30 it exits 1, with the rows repaired above; they should
  be gone in the next link.
- tools/gentables.py: struct tables (RECORDS) and the path arrays. tools/test_gentables.py new, tools/test_xcuvals.py extended (it failed before my
  change: the INFILE class of b4x).

6. Checks
---------
- xcuvals.py --check, whole tree (before the repair of 0x391CB4, which changes no definition): 563 files, 3,844 objects, 0 unexplained. Again over
  frontend/ core/ render/ at the end: 0.
- Harness: progress.py --no-map over the whole tree, twice. Both runs printed only matched files (575 in the second) and then stopped at a file
  another agent moved, so there is NO total from them. tuscore.py --cmp for the touched files: 0 lost.
- test_xcuvals, test_gentables, gentables --check, annbind: ok. tablesize.py: the same 2 rows as before.
- gate.py q3x FAILS (exit 1): 31 "tracked file deleted" rows, all from the file moves in progress (not mine), and 4 merge-item rows for
  the four shared headers this batch changed (trails.h, C_vt_003AB578.h, backgroundopen.h, letterboxwidget.h; reviewed, 0 lost). It needs a second look
  or --force-gate at landing.

7. Files changed
----------------
src/core/gamedata.cpp src/core/vecdata.cpp src/core/pooldata.cpp src/render/render_007.cpp src/render/eatrax.cpp
src/frontend/widgets/C_vt_003AB478.cpp C_vt_003AB4F0.cpp C_vt_003AB518.cpp C_vt_003AB540.cpp C_vt_003AB578.cpp C_vt_003AB5D0.cpp
src/frontend/online/C_vt_003ABE74.cpp src/frontend/screens/screens_024.cpp screens_012.cpp (a comment)
include/render/trails.h include/frontend/C_vt_003AB578.h include/frontend/screens/backgroundopen.h include/hud/letterboxwidget.h
harness/frontend/widgets/C_vt_003AB478.drv.cpp C_vt_003AB4F0.drv.cpp C_vt_003AB4F0.open.cpp C_vt_003AB540.drv.cpp C_vt_003AB5D0.fold.cpp
harness/frontend/screens/backgroundopen_standins.h harness/hud/C_vt_003AB374.drv.cpp
new: src/core/streakdefs.inc vehiclepaths.inc eventpaths.inc uipaths.inc src/render/traildefs.inc
     tools/linkvals.py tools/test_gentables.py config/xcuvals_ignore.txt config/linkvals_ignore.txt
tools/xcuvals.py tools/gentables.py tools/test_xcuvals.py config/symbols.csv config/undefdata_hints.csv config/data_native.csv
docs/research/final-link.md ("q3x") docs/RULES.md

Matching table: no function was assigned; none gained or lost.

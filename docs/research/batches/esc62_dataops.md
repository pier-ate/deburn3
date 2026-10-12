esc62_dataops: data-operand errors the harness cannot see: fixed in the source, and now checked by the harness
=================================================================================================================

STATUS: done (Part 2 complete; Part 1 wrong globals + floats done except files owned by p574; the 160/324 LIT
operands not attempted, grouped for batch work). Finallink --data-redirect was NOT re-run (budget); verification is
the new harness data check plus a full progress run.

Baseline: build/agent_esc62/progress_before.json (2603 MATCH). Final full progress run (all 521 TUs rebuilt, because
harness.py changed; one C1083 temp-file race in C_vt_003AC0A4 rebuilt alone with --force):
2604 matched / 4245 attempted. LOST: none. GAINED: 0x1BEAE0 (cg1/online/online_009.cpp, not mine).
Per touched TU, before -> after MATCH counts: all equal (render2d_006 15, trafficmodels 32, gamemodes_007 64,
worldtime 13, audio_009 1, audio_014 28, vehicleaudio 15, cameratuning 20, C_vt_003AC014 1, C_vt_003AB510 2,
C_vt_003AC6E8 34, radialblur 16, render_009 5, environment 9, audio_020 36, vehiclemodel 21, profile_001 36,
discerror 2, hud_009 12, eatrax 4, loadscreen 36, water 7, and every other TU via the full run).

FIXES (function: old -> new). All harness MATCH before and after; data check clean after.
Wrong / swapped globals (11 functions fixed + 1 source-size bug):
  0x27700 CModeSlots::V02: g_race.feLocalPlayer (0x4D537C) -> new member g_race.fe2E1E0 (0x4D5380; was pad6)
  0x19EBA0 SplineBasis: g_splineBasis (0x415BA0, ai's copy) -> trafficmodels' table renamed g_splineBasisFrame
          (0x417390, symbols.csv name); the game has two identical tables
  0x1C7150 Init2DState: g_2dBatchCount=0/g_2dTexture=0 moved first (zero stores keep source order)
  0x214B0 discerror, 0x538B0 hud_009, 0x2EB50 eatrax: g_safeAreaLeft/Right addresses swapped in the declarations
          (Left = 0x4D6B20, Right = 0x4D6B24: eatrax.h, loadscreen.cpp, water.cpp; water's x0/x1 renamed to match)
  0x18DD20 CModelBase::Slot2, 0x153A40, 0x153E50 (audio_020): `f0c | f10` -> `f10 | f0c` (load order)
  0x1BE60 (profile_001): `g_numCarsUnlocked + g_profileCount1B8` -> operands swapped
  0x1D2C0 IsGoalMet case 14: `set+0x200 + racer[0x1138] + g_44D14C` -> `set+0x200 + g_44D14C + racer`
  0xA3420 ScrollBack: `g_netSession.m_numPlayers + g_fe_4A1D4C` -> swapped
  0xBF5F0 (C_vt_003AB578): `T[0]*T[0x10]*v, T[1]*T[0x11]` -> `T[0x10]*T[0]*v, T[0x11]*T[1]`
  0x67B40 (C_vt_003AC12C): `+0x2D7C0 = +0x2D7C4 = 0` -> `+0x2D7C4 = +0x2D7C0 = 0`
  0x78160 (C_vt_003ABFEC): g_promptButtons[4] -> [2] (0x3EBCA8/AC; the game uses prompt 2)
  0x8A0E0 InitBoardLayout: `char g_fe_56D810[16]` -> [0x20] (SFeGrid; it writes +0x10..+0x1C; the esc61 final-link
          "reads 0x56F230.." finding) - definition, header extern, 4 harness definitions
Wrong float literals (13 functions):
  0x142020 PlayStart volume 0.5f -> 0.25f (game 0x3B1730)
  0x39D60 render_009 16777216.0f -> 16777200.0f (0x4B7FFFF0)
  0x1A590 worldtime 0.00208333f -> 0.00208333344f
  0x1432A0 0.000735294f -> 0.000735294132f; 0x147DF0 2.23694f -> 2.23693633f (audio_014)
  0x137600 vehicleaudio 3.3333333333333335 -> 3.3333332008785725 (double), 0.18f -> 0.179999992f
  0x162350 cameratuning 1.52588e-05f -> 1.52587891e-05f (x3)
  0x77B20 0.142857f -> 0.142857149f
  0xEED30, 0x102FD0 3.14159f -> 3.14159274f
  0xFF650 RAD_TO_DEG (0x42652EE1) -> 57.2957764f (the game's 0x42652EE0 here; macro left alone)
  0x1BE60 0.00421941f -> 0.00421940908f
  0x2ECC0 radialblur 0.261799f -> 0.261799395f
  0x189660/0x189940/0x1899D0/0x189A90 environment: 0.159155f (x8), 0.00775194f, 0.00408163f, 0.00641026f,
          0.00925926f, -0.00735294f, 0.00290698f, 0.00714286f -> 9-digit exact values
NOT fixed (p574 files / owned by another agent): corona 0x17F290 (21.0526314f, 0.0174532924f, 27.0676689f),
  score 0x196940/0x196BE0/0x196E10/0x197EA0 (2.23693633f), playercarrumble 0x1202A0 (0.0223693624f),
  C_vt_003AB4C8 0xEF450 (g_fe_572104+4 vs g_fe_408A28 swapped).
NOT examined: esc61's 0x269A0 C_vt_003A9170::V06 (datacheck does not flag it), 0x715F0 (.data 0.455 global).
Literal vs const object (LIT): 0 fixed. datacheck finds 324 operands, 92 objects, 222 functions:
  build/agent_esc62/lit_groups.txt (largest: 0x3A69C4 0.1f x27, 0x3A2928 100.0f x19, 0x3A69B4 0.2f x17,
  0x3A7F34 10.0f x15, 0x3A7950 20.0f x15, 0x3A7964 30.0f x12 incl. esc61's 0x26BD0/0x28900/0x2ECC0/0x10ED30).
  Batch work: per object, an extern const with its address, keeping the harness count.
Counts: wrong/swapped globals 16 functions fixed (+1 size bug) / 1 left (p574); floats 13 functions fixed / 6 left
(p574); LIT 0/222; symbols rows 22/22.

HARNESS-SIDE FIXES (false positives of the check)
  harness/cg1/render2d/render2d_006.drv.cpp: g_blurSlotValue/Queued [16] -> [0x100], List [64] -> [0x400]
  harness/world/trafficmodels.drv.cpp: kTrafficFixedStep 0.5f -> 45.0f (the game's value)

PART 2: THE DATA-OPERAND CHECK (tools/datacheck.py)
Design: for every MATCH, each (original, ours) address pair of the instruction compare whose original lies in
0x36B7C0-0x76B940 is resolved on our side to symbol+offset via the harness map (data symbols outside .text):
  __real@ -> FLOAT if the original's bits differ (or it is .bss); ??_C@ -> STR if the bytes differ; a named global
  with a known address (symbols.csv + `// 0x` comments: datadefs.data_address_map + finaldata.definition_addresses)
  -> WRONG if address+offset != original. Suppressed: `next symbol - k` (strength-reduced loops), an earlier symbol
  + offset landing on the original (stand-in arrays too small), offsets past the known sizeof (sizeof_cache.json),
  literal/string offsets >= 8 (unlisted statics). WRONG? = may be an unlisted static; LIT = right bits but the game
  reads a const object outside the float pool 0x3B1684-0x3B2354 (info).
Usage: harness.py prints `  0x<va> DATA? FLOAT|STR|WRONG <detail>` after the status line (--data-verbose: also
  WRONG?/LIT; --no-datacheck); progress.py stores per-TU "data" in progress.json/cache and prints
  "data-operand check: N MATCH(es) ..."; MATCH still counts. `python tools/datacheck.py --all [--verbose] [--json F]`
  re-checks all MATCHes from the last builds, no compile, ~10 s. Cost inside harness.py: ~0.7 s per TU with a MATCH.
Flags: first run 51 of 2605 MATCHes; now 8 of 2606 (7 in p574 files, 1 harness artefact 0x18AF90 function static).
  WRONG? 8, LIT 324.
Also: tools/permuter.py adapted to progress.run_one's new 4-tuple.

NEW RULES (docs/RULES.md esc62 line; final-link.md "esc62")
- A DATA? line is a real source error. Typical causes: operand order of commutative loads / chained stores (compiler
  loads in reverse), zero stores in source order, swapped name/address pairs, wrong index, a second identical table,
  rounded literals, definitions smaller than their use.
- Harness stand-in arrays must cover the indexes the src uses, and harness const stand-ins should carry the game's
  value, or datacheck reports the harness.

SPLIT CORRECTIONS: none.

MERGE ITEMS
- p574 owners: corona/score/playercarrumble float literals and C_vt_003AB4C8 0xEF450 swap (above).
- include/core/maths.h RAD_TO_DEG is 0x42652EE1; 0xFF650's game constant is 0x42652EE0 (local literal used).
- LIT batch: build/agent_esc62/lit_groups.txt.
- 0x18AF90: the function-local static `gravity` (game 0x754B50) - datacheck WRONG is a harness artefact.

PROPOSED config/symbols.csv ROWS: the 22 esc61 rows were ADDED to config/symbols.csv (all addresses were absent).

FILES CHANGED
tools/datacheck.py (new), tools/harness.py, tools/progress.py, tools/permuter.py
config/symbols.csv
include/game/raceobj.h, include/render/eatrax.h, include/frontend/online/screens_C_vt_003ABF04.h
src/gamemodes/gamemodes_007.cpp, src/world/trafficmodels.cpp, src/cg1/render2d/render2d_006.cpp,
src/audio/audio_009.cpp, src/app/worldtime.cpp, src/audio/audio_014.cpp, src/audio/vehicleaudio.cpp,
src/frontend/screens/C_vt_003AC014.cpp, src/frontend/widgets/C_vt_003AB510.cpp, src/profile/profile_001.cpp,
src/render/radialblur.cpp, src/render/render_009.cpp, src/net/C_vt_003AC6E8.cpp, src/camera/cameratuning.cpp,
src/world/environment.cpp, src/frontend/loadscreen.cpp, src/render/water.cpp, src/audio/audio_020.cpp,
src/vehicle/vehiclemodel.cpp, src/frontend/online/C_vt_003ABF34.cpp, src/frontend/widgets/C_vt_003AB578.cpp,
src/frontend/screens/C_vt_003ABFEC.cpp, src/frontend/flow/C_vt_003AC12C.cpp, src/frontend/screens/C_vt_003ABF04.cpp
harness/cg1/render2d/render2d_006.drv.cpp, harness/world/trafficmodels.drv.cpp,
harness/frontend/online/C_vt_003ABF84.refresh.cpp, harness/frontend/screens/screens_008.drv.cpp,
harness/frontend/screens/screens_026.a4slot2.cpp, harness/frontend/screens/screens_030.drv.cpp
docs/RULES.md, docs/research/final-link.md
build/reports/esc62_dataops.txt; scratch build/agent_esc62/

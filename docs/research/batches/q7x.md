q7x: the big const tables from our source (assets, camera, physics, score, cg1/audio), 2026-12-26
Worktree wave-i, nothing committed. All numbers are per file (harness + hdrconsts file); no whole-program link was made with these changes.

RESULT PER FILE
"run" = dwords of the file's const run that are there in the game's order, of all; "start-up" = start-up functions equal / the game's. Matches = tuscore, all score 0, 0 lost.
"before" is only given where it was measured under the right file.
row | file                       | run              | start-up | matches | missing from the run (who has it)
379 | physics/physics_001        | 13 / 13 (12)     | 1 / 1    | 3 / 3   | -
382 | physics/physics_003        | 37 / 37          | 4 / 4    | 4 / 4   | -  (include lines only, no own constants)
383 | physics/physics_004        | 36 / 36          | 4 / 4    | 1 / 1   | -  (include lines only)
384 | physics/vehiclephysics     | 16 / 16          | 3 / 3    | 5 / 5   | -  (include lines only)
414 | assets/assets_001          | 49 / 49          | 17 / 17  | 1 / 1   | -  (include lines only)
415 | assets/assets_002          | 22 / 22 (18)     | 3 / 3    | 1 / 1   | -  (and g_axisNegY 0x413110 from vecdata)
416 | assets/vehiclelist         | 380 / 386        | 19 / 19  | 18 / 18 | 39DD20 g_rankTable (profile_001)
417 | assets/assets_r417         | 46 / 49          | 3 / 3    | 1 / 1   | 39DE40 g_milestoneTrack (profile_001)
418 | assets/assets_011          | 600 / 627        | 18 / 18  | 14 / 14 | 39E2F8 g_eventRank, 39E778 g_eventGroupSizes (profile_001)
419 | camera/camera_r419         | 36 / 56          | 3 / 3    | 1 / 1   | 39E8D0 g_modeTextIdsOff1, 39E8F8 g_modeTextIdsOn1 (C_vt_003AB570)
420 | camera/camera_001          | 62 / 102         | 3 / 3    | 3 / 3   | 39E9C8 g_modeTextIdsOff2 (C_vt_003AB570), 39EA18 g_goalTextIds (awarddebug)
421 | camera/camera_002          | 742 / 778        | 43 / 43  | 3 / 3   | 39ED70 g_optionTextIds (C_vt_003AC0F8)
422 | camera/camera_003          | 203 / 215        | 43 / 43  | 3 / 3   | 39F830 kPickerBackTex, 39F848 kPickerFrontTex (C_vt_003AB4D0)
423 | camera/camera_004          | 55 / 133         | 17 / 17  | 1 / 1   | 39FB00 g_goalCarTable, 39FBB0 g_goalTypes, 39FC00 g_goalTargets (profile_001), 39FB60 g_modeTextIds3 (widgets_007)
424 | camera/camera_005          | 885 / 885 (16)   | 4 / 4 (3)| 7 / 7   | -  (the "table of 869")
497 | score/score_007            | 60 / 60 (52)     | 22 / 22 (17) | 3 / 3 | -
498 | score/score_008            | 16 / 16          | 3 / 3    | 1 / 1   | -  (include lines only)
588 | cg1/audio/audiostream      | header part only | 1 / 1    | 26 / 26 | the rest is not the file's own, see below
96 of 96 functions in these 18 files match. The .bss order of the start-up results is the game's in all of them.
In rows 416 and 418 the start-up functions hold addresses of path arrays as numbers. I compared them with those masked, so a wrong path array in one entry would not show there;
the entries come from the XBE by tools/gentables.py.

Rows 414-425 changed owner: files were cut and joined first (config/xcu plan): assets_006, 007, 008, 010 -> vehiclelist; 0x157C20 -> new assets_r417; 0x158610 -> new camera_r419;
0x1585A0 and 0x1585F0 camera_001 -> assets_011.

THE TWO BIG TABLES THAT ARE NOT GAME DATA
- Row 588, "2,015 dwords": 0x3A8088-0x3A8304 are D3D8.h's D3DCONST (selectany) arrays; the same bytes are in d3d8.lib, d3dx8.lib, and even libc.lib, because XDK libraries are built with that header.
  The D3D section reads them. Behind them: text literals and vtables. The file's own run ends at 0x3A8084; the dword there is 0 (a constant or padding, not decided, not written).
- Row 542, "891 dwords" (planned file src/cg1/timer/timer_r542.cpp, not cut yet): mostly UPnP request texts, one of them also in xonline.lib. No reader found (28 address-like byte patterns, none of
  them looks like a reference). Text, not numbers: not done.

NOT DONE AND WHY
- Dirty by another agent (rule: leave and list): profile_001, awarddebug, C_vt_003AC0F8, physics_002 (row 380: 32 constants, 2 start-up), physics_r381 (row 381: 0.3, 0.03, and g_partProbeT 0x40B050,
  whose driver is physics_002.drv), corona (481: 587, 4 start-up), boostbar (474/475), score_004 (496: 372, with score_005 and score_006 to be joined into it), audioengine (rows 578-587), audio_r577,
  camera_006 (row 425: 46 ints at 0x3A0A64, plan camera_r425), and score.cpp (row 495; only its harness score.gate.cpp is dirty).
- score.cpp, read but not written: 0x3A4908 FLT_MAX, 3, 0.4, 0; 0x3A4990 a char array of 64 bytes with a file name; 1, 1, 1, 60, 40; g_seriesPointTab 0x3A49E4 (6 4 3 2 1 0); 160;
  g_scoreAirPoints 0x3A4A00; g_scoreEvtVt3A4A0C_ (8 15 30 120). The last three tables are in core/gamedata.cpp.
- score_003: is to be joined into fx/fx_001 (row 476); its constants wait for that.
- Fenced (frontend/widgets): the five tables marked above.
- assets_003, 004, 005 still to be joined into vehiclelist. assets_009 -> vehiclelist was tried and rolled back (its driver: const CgsID without initialiser, kNumVehicleIds undeclared).

OPEN QUESTIONS IN THE SOURCE
- No reader was found for: g_vehicleRegion 39DB90, g_courseVehicles 39DD88 (ten numbers, sum 100; "vehicles per course" is a guess), g_uiPaths419A20, g_unread39E960, and the constants
  krHullValueA/B, krMetresPerSecToMph, krVideoFrameTime (assets_002), krDebrisValueA (physics_001), krShadowValueA-D and krShadowRange15..200 with their squares (score_007).
  Their names say only what the value is. They sit in the UnplacedConstants<row> functions or say so in a comment.
- krShadowGrowth and krShadowPlaneOffset: placed by equal value at 0x19A7C0 and 0x19A580 (0.4 stands twice in the run; which of the two is read is not known).

FIXED ON THE WAY (my merges had broken these; both kinds were missed by filemerge's own check)
- flow_004.callees.cpp and C_vt_003AB530.c5b20.cpp included a harness file that a later merge had removed (one-line change each; the second is in harness/frontend/widgets).
- track/C_vt_003AA0F8 did not link (vehiclelist.cpp now calls 0x1E050 and 0x1E2B0): /FORCE:UNRESOLVED as in gamedata.drv.cpp.

CHECKS
- progress.py --no-map: every file above and every file whose harness includes one: entitymgr, frontend_001, C_vt_003ABE74, C_vt_003ABECC, render_007, assets_009, C_vt_003ABF1C, C_vt_003AC0F8,
  track/gamedata, C_vt_003AA0F8, trackbloom, worldstream, C_vt_003AB4D0 (50/50), C_vt_003AB500 (60/60), C_vt_003AC13C, flow_004, C_vt_003AB530, surfaces, C_vt_003B1108, boottask, vehicle_001,
  audio_020, score (73/73), vehicle_012, score_003, C_vt_003ABFEC, C_vt_003AB374: all matching when I ran them.
- Merged tree at 14:04: 4,248 of 4,254. The six that differ were 0x89330, 0x7C210, 0x4DD00, 0x51C70, 0x5A3F0, 0x66C40. I did not edit their sources; another agent did, between 14:00 and 14:04.
  0x66C40 matched after my include fix and differed after that edit at 14:03. 0x5A3F0 matched again at 14:05. 0x11AEF0 (playercarrumble) differed at 14:01, before I changed that harness, and was
  no longer in the list at 14:04. Re-run these when that agent is done.
- xcuvals --check: assets, camera, score, physics, vehicle, core: 0 wrong values. gentables --check: all ok; tools/test_gentables.py ok. annbind: 3 hits, none in my files
  (net/C_vt_003AC6E8, render/C_vt_003AB368, render/render_006).
- gate.py q7x: 86 errors, all of them "tracked file deleted" (merges, mine and q5x's); no other kind. It needs --force-gate.
NOT CHECKED: whole-program link (the alternatename lines and the new .rdata order are only proven per file), final link, smoke test, tools/dropdef.py has no test.

MERGE ITEMS
1. header_profiles.csv: the src column is stale for rows 416-425 and 495-499; run `python tools/hdrconsts.py table` after tu_split.csv is right. Row 588's const_end should be 0x3A8084 or 0x3A8088.
2. tools/hdrconsts.py file: copy the .inc files of the source's folder beside the scratch copy; mask path addresses (0x3EC000-0x3F7FFF) in start-up code; report the dwords behind a gap
   (build/agent_q7x/q7.py does all three).
3. tools/ownwrite.py: a constant in front of allmaths.h's comes out behind that include (row 415; fixed by hand in assets_002.cpp).
4. tools/filemerge.py --try: also build the harnesses that include a removed harness file, and those that include the target through another harness file.
5. When profile_001, awarddebug, C_vt_003AC0F8, C_vt_003AB570, C_vt_003AB4D0 and widgets_007 are free: move the tables listed above; each place has a comment line with the address.
   src/assets/eventrank.inc is ready for g_eventRank.
6. include/frontend/C_vt_003AB4D0.h (g_fe_39F530) and include/frontend/feicons.h (g_feIconRemap) declare const data without const; with const the alternatename lines in camera_002 / camera_001 can go.
7. assets_011.cpp and vehiclelist.cpp leave their tables (or the path tables) out when FRONTEND_C_VT_003AB4D0_H is defined, that is, only in harnesses of the navigation screen.
8. config/waves/*.json and some comments still name assets_006-010.

SYMBOLS (proposed config/symbols.csv rows)
0x0039DB90,g_vehicleRegion,data,int[100],medium,q7x,region of each vehicle (1 US 2 EU 3 AS); no reader found
0x0039DD88,g_courseVehicles,data,int[10],guess,q7x,ten numbers with the sum 100; no reader found
0x00419A20,g_uiPaths419A20,data,SPickList2[46],medium,q7x,paths on the navigation screen; no reader found
0x0039E960,g_unread39E960,data,signed char[20],low,q7x,track of each of 20 events; no reader found
0x0039F5C0,g_trackPoints,data,CVec2[36],high,q7x,map point per track variant (GetTrackPoint 0x158790); defined as g_trackPointTable

FILES I CHANGED
src/assets: vehiclelist, assets_001, assets_002, assets_011, assets_r417 (new), 9 new .inc files and bonusevents.inc; deleted assets_006, 007, 008, 010
src/camera: camera_001-005, camera_r419 (new), 6 new .inc; bonusevents.inc moved to src/assets
src/core: gamedata.cpp, vecdata.cpp, zerodata.cpp, uipathdecls.inc (new); deleted vehiclepaths.inc, eventpaths.inc
src: score/score_003, score_007, score_008, physics/physics_001, 003, 004, vehiclephysics, vehicle/vehicle_012, cg1/audio/audiostream, frontend/screens/C_vt_003ABFEC, hud/C_vt_003AB374
include: assets/uipaths.h (new), assets/events.h (g_courses[] without a bound)
harness: assets/* (merges, uipath_storage.h, *.paths.cpp), camera/camera_001-003, 005, r419, frontend/screens/C_vt_003ABFEC.drv, hud/C_vt_003AB374.standins, score/score_003.drv,
  vehicle/{C_vt_003B1108.hull, playercarrumble.crashobj, surfaces.crashobj, vehicle_012.p170}, track/C_vt_003AA0F8.paths, frontend/flow/flow_004.callees,
  frontend/widgets/{C_vt_003AB530.c5b20, C_vt_003AB4D0.assets_r417_src}, and the includes that filemerge/filesplit rewrote (entitymgr, C_vt_003ABE74, C_vt_003ABECC, C_vt_003ABF1C, C_vt_003AC0F8,
  track/gamedata.lists, trackbloom.lists, worldstream.vehiclelist, assets_009.vehicles)
tools: gentables.py, dropdef.py (new). docs/research/header-constants.md (section "q7x"). config/symbols.csv, inobject_keep.txt (by filemerge/filesplit)

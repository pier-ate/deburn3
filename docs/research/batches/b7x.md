b7x: the last data names without a definition in the whole-program link (2026-12-25)
============================================================================================

RESULT
- Undefined names of ours (tools/undefdata.py on build/ltcgfull_i25): 499 before, 125 after. Of the 125, 59 are no names any more
  (43 class n + 16 class b/f are now only macros into another object) and one is defined, so 65 names are really left (list below).
- Addresses for which datadefs.py writes a stand-in for the i25 link log: 315 before, 61 after.
- Harness: 163 TUs re-run (every TU I changed or that includes a header I changed), 0 LOST, 0 worse. One "better", 0x16C4B0 30 -> 2,
  is m54x's change in ai_014.cpp, not mine.
- WHOLE-PROGRAM LINK: THE FINAL STATE HAS NOT BEEN RELINKED. All three relinks are used and each showed losses; I fixed their causes
  afterwards. Evidence for the fixes is indirect (section 2). Please make the next full ltcgfull run the test, and expect 4207 + 3.

  relink   data files                                       total (i25: 4207)   gained   lost
  b7x_a    /GL, not exported                                4202                3        8
  b7x_b    without /GL (experiment, dropped)                4188                3        22
  b7x_c    /GL, every object exported; pool literals native 4183                3        27
  final    /GL, exported by ltcgfull's own rule             NOT RELINKED

  Gained in all three: 0x5E8C0 (eventrecords.cpp), 0x9BF20 (C_vt_003ABECC.cpp), 0x1C8510 (render2d_006.cpp).
  Neither new nor lost: 0x1BFD0 (score 0 in b7x_a). 0xD8530 did NOT start to match: 146 -> 144; m56x's idea that its last two rows
  hang on g_pickBgIcons explains two points only.

1. FUNCTION TABLE
va | size | status | attempts | note
(none assigned: data batch. No function changed state in its harness.)

2. WHY THE FINAL STATE SHOULD LOSE NOTHING (evidence, not proof)
- Cause of the losses: in the snapshot, a generated stand-in carries its own /EXPORT pragma when its address escapes. relink.py
  reuses the snapshot's export list, so an object that moved from a stand-in into src/ lost its /EXPORT; LTCG then moves loads over
  stores (0x21C20, 0x5A010, 0xBAB00, 0xC1630, 0xD3060). A full ltcgfull run exports them itself (export_data). Exporting everything is
  wrong too (0x14090, 0x4C390, 0x53DE0, 0xF24A0, ...).
- relink.py now adds the /EXPORTs a full run would add (data_exports). Compared name by name with the snapshot's stand-ins (402 names):
  0 were exported there and are not now; 13 are exported only now: g_dvdDevice, g_dvdFiles, g_rwDevice, g_rwFiles, g_saveFlowMaster,
  g_statusTable, g_flareQuad, g_feTextBoxPos/Size/Align, g_hudManager, g_uiSplitLeft/Right. If the next full run loses something, look
  at these 13 first.
- For the 35 functions lost in b7x_a / b7x_c I listed the new names they read (build/agent_b7x/whyexp.py). Each a-loss reads a name
  that is exported now, apart from 0x380D0 / 0xC6720 (g_k386EF4, see below) and 0xD6D20 (table order). The c-losses with names in that
  list read names that are not exported now or a literal whose value is visible again. Eight audio_015 functions (0x14D2C0-0x14FE60)
  showed no name in the list, because the literal sits in code they inline; they matched in b7x_a with the literal visible.
- A small link of the 14 TUs concerned (not a relink; scores there are only comparable with each other), with against without the new
  exports: exactly 0x21C20 50 -> 34, 0xBAB00 527 -> 513, 0xC1630 221 -> 199, 0xD3060 703 -> 698 change, nothing gets worse.
- 0xD6D20: the end of g_specialEvents and the start of g_trackVariants were one address; g_courses now stands between them.
- After those checks only g_feIconUVs grew (9 -> 21 entries) in zerodata.cpp.

3. THE FOUR TASK ITEMS
 1. tools/datadefs.py: a stand-in for a TU of config/inobject_keep.txt, and for every name a header asks about with `#ifndef OWN_x`,
    gets `#define OWN_x` above its #include. Tests: tools/test_datadefs.py (5 OK). 12 stand-ins that did not compile in i25 now do.
 2. g_pickBgIcons, g_events, g_eventGroups (+ g_eventGroup0-6), g_trackVariants, g_specialEvents, g_scoreEvents, g_eventSelectable,
    g_pickKindIdx, g_pickKindMode: defined in src/core/gamedata.cpp with the XBE's values.
 3. Remaining names: section 4. g_2dTexelBias is no undefined name any more (b6x).
 4. config/data_native.csv, row g_vehicleDb: DELETED. The name is a macro since b6x (include/assets/vehicledb.h:50), no object of the
    snapshot contains it, and the generated stand-ins are file by file the same with and without the row, so a relink would have had the
    same inputs; I did not spend one on it. Lead: 0x1E5C0, which the row once fixed, differs in i25.

4. WHAT IS DEFINED WHERE
- src/core/gamedata.cpp (138 names), vecdata.cpp (57), zerodata.cpp (74: .bss buffers and start-up values), objdata.cpp (10 objects with
  a vtable), pooldata.cpp (g_k386EF4), src/render/shaderdata.cpp (71 shader tables), hud_009.cpp (27 widgets) and hud_008.cpp.
  They are separate files because the owners' harnesses match only while the table is not visible, or define the name themselves.
- Names that turned out to be places in a bigger object are IN_OBJECT macros now: view cameras and boost effect views in
  g_graphicsManager (racetask.h), ten profile names in g_carUnlocked[0x162], g_feBox* in g_2dScratch, event request fields,
  g_flareCorners, g_shadowQuad, g_modelBlur*, g_streamGroupVolumes, g_vehicleStatsBytes, g_awardRows, g_seriesPoints.
- Types corrected: g_feTextBoxPos/Size/Align (float [2], were const char []), g_scoreEvtVt* (float category minima, not vtables),
  g_rsDefault93 (unsigned long), g_recordsTrackId / g_recordsCrashEventId (one 64-bit CgsID each; g_45B9B4 / g_44D67C were separate objects before).
- Found by tools/tablesize.py: my own first g_feIconUVs had 9 entries while src/ reads [13], [14], [19], [20]. It has 21 now.

5. STILL UNDEFINED (65)
- 15 on purpose: g_k3B* pool literals and g_minusSign (config/data_native.csv).
- 6 fonts (g_globalFont .. g_headFontDict) and g_resourceImages: table 0x3E7B98 points at 128 KB of font data that is not in src/.
- g_netTypeHook: not done. (g_appCallback is on undefdata.py's list only because the tool does not read a function pointer definition;
  it is defined in zerodata.cpp:47 and is not among the 65.)
- Places in g_game and other big objects that the TUs name through OWN_ or as plain externs: g_modeA/B, g_multiRules0/1, g_onlineRules0,
  g_onlineSetup, g_onlineOwner, g_crashSetup1P, g_eventList, g_netComms, g_xnetLink, g_snapshot, g_slotCars, g_localSlotA,
  g_fxContactCount, g_envSlotValue, g_pickupState, g_hudShowIcon, g_app25F4, g_app2609, g_fe_5A3759, g_textBank, g_feArrowTexture,
  g_feFlagBoxTexture, g_sign* (hudsigns.cpp), the six `..._` names in flow_004.cpp, g_flow47A134, g_fe_56FD98.
- g_trafficModelTab, g_feUnitUV5576B0: other agents' files (merge items). g_trafficLights: no address known.

6. RULES (candidates for i_rules_late.md / final-link.md)
 R1. An object that moves from a generated stand-in into src/ needs the export state its stand-in had. Unexported, LTCG moves loads of
     it over stores through pointers (b7x_a: 5 functions); exported without need, others lose (b7x_c). ltcgfull.py decides this in a full
     run; relinks need relink.py's data_exports, which exists only now. Relinks of b5x / b6x that added definitions lacked it.
 R2. A pool literal that a TU matches with a visible value must be defined with /GL (g_k3A69C4, g_k39B2B0: 0xD6600 and the audio_015
     functions lose otherwise). Only g_k386EF4 must be invisible (0x380D0, 0xC6720). A src file whose first line is
     `// WHOLE-PROGRAM: native` is compiled without /GL by ltcgfull.py and relink.py.
 R3. Two tables that the game keeps apart must not touch when a loop compares with the end of the first (0xD6D20).
 R4. Run tablesize.py after every new definition: the harness cannot see a table that is too short (g_feIconUVs).

7. MERGE ITEMS
 - traffic_003.cpp:50,117 + harness/traffic/traffic_003.drv.cpp:76 (m58x): g_trafficModelTab = IN_OBJECT(g_vehicleStats, 0x88, ..).
   Not measured.
 - C_vt_003AB5D0.cpp:475, C_vt_003AB4F0.cpp:320, backgroundopen.h:20 (m59x): g_feUnitUV5576B0 = g_feIconUVs + 0. Not measured.
 - g_fe_557740 (C_vt_003ABE74, C_vt_003ABE7C) and g_feTitleLogoUV (C_vt_003AB510) are g_feIconUVs[9] and [11]. Both are defined twice
   now with equal values, which behaves the same but cannot stay for the byte-exact link.
 - Second decorated names that stay undefined: g_feBoardTracks (SFeCell / SFeCellRaw / SFeCell026), g_feBoardStyleTemplate (SFeStyle / SResultStyle /
   SBoardStyle), g_fe_406C60 ([4] in C_vt_003AB540, scalar in online_004), g_feCaptionColour [2] and g_feBoardRecords [9] in screens_030.cpp.
 - render_006.cpp:313 g_flareGhostUV[8]: only 4 sets are the table's; from +0x80 it is other files' unit vectors.
 - Profile block 0x44CFC8 goes on behind g_carUnlocked[0x162] (0x1B5C0 copies 0x278); g_unlocked 0x44D068, g_trackOpen 0x44D0CC and
   g_profileStats 0x44D0F0 even lie INSIDE it and are still objects of their own. tablesize.py reports this. A batch of its own; until
   then a write through one name is not seen through the other in OUR link (the port binds all of them to the XBE's storage).
 - tools/membername.py writes container sizes to config/harness_objects.csv that can be too small; I corrected them by hand.
 - standin_cpp_race_race_003 does not compile ('MvpRacerId'); it did not in i25 either.
 - config/symbols.csv: no new rows proposed.
 - CLAUDE.md, Commands: python tools/dataspec.py SPEC [--apply]   # (b7x) data definitions from one line per object (address, file, C
   declaration, value format), values from the XBE or after start-up code; for structs tools/defdata.py cannot type
   (tests: tools/test_dataspec.py)

8. PORT
 Files that name something whose definition or form changed: port/audio/dsstream.cpp (g_streamGroupVolumes, comment only),
 port/frontend/pcsettings.cpp (g_fe_572104), port/gamegaps/data_alias.cpp (g_feBarUV: src now has a definition with the address, the
 alias may be unnecessary), port/hud/hudlayout.cpp (g_hudAnchors), port/render/interp.cpp (g_viewCamera, g_viewCamera2 are macros now;
 g_soundMgr, g_dvdDevice, g_trailCamHist, g_flareQuad, g_random478A40, HUD widgets), port/render/wideviews.cpp (g_invViewWidth, comment
 only), port/rw/audio/rwa3d.cpp and rwasound.cpp (g_soundMgr, g_listenerCtl). Non-const definitions are still bound to the XBE's
 storage; the `extern const` tables of gamedata.cpp and shaderdata.cpp now use our copy.
 portbuild.py compiles 10 of 10 changed src files tried (5 core, shaderdata / radialblur, hud_009, profile_001 / 002). The port's own
 files were not compiled and nothing was linked or run; interp.cpp is the one to watch.

9. CHECKS
 gate.py b7x: 0 errors, 15 [alias] warnings, all false: it reads `= 0.03f;` as a second name "f" (gamedata.cpp:52-66; the names are
 the declared ones). A small fix for gate.py's alias pattern. annbind: clean. switchcheck (profile, hud, frontend/online): 66 SAME. argroles: no crossed
 arguments. tablesize: 2 rows left (g_carUnlocked above; g_comboRepeatMsg, not mine). Tests: datadefs 5, dataspec 7, relink 15, all OK.
 No behaviour change intended; real corrections: g_44D67C / g_45B9B4 are now the high halves of their ids, g_feTextBox* read as floats.

10. FILES
 New: src/core/{gamedata,vecdata,zerodata,objdata,pooldata}.cpp, src/render/shaderdata.cpp, tools/dataspec.py, tools/test_dataspec.py.
 Tools: datadefs.py, ltcgfull.py (native mark), relink.py (data_exports), test_datadefs.py, test_relink.py.
 Config: data_cppescape.csv (+3: g_fe_406C60/80/88 for 0xC1630), data_native.csv (-1), harness_objects.csv, undefdata_hints.csv (+16).
 Headers: app/racetask.h, cg1/audiostream.h, frontend/{eventcars,flowscreens,screens_026}.h,
 frontend/online/screens_C_vt_003{ABECC,AC0F0}.h, gamemodes/racestats.h, hud/strikeout.h, render/flare.h, track/series.h.
 src/ and harness/: see git status, EXCEPT other agents' files: ai_014, ai_016, airoad.h, screens_030, C_vt_003AB5D0, hud_013 +
 hud013widget.h, playercarrumble, physics_003.cpp, C_vt_003AB368, traffic_003.
 Scratch: build/agent_b7x/, relink outputs build/relink/b7x_a and b7x_c (28 MB each, may be deleted).

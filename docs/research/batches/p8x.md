p8x: more split game objects made one typed object each (Opus, 2026-12-26)
=========================================================================
All eight containers are done. Harness: nothing lost (4,704 of 4,707; the 3 open ones, 0x5F0A0 0x5F4A0 0x5FD30, were open before I began and are ties).
Relink on ltcgfull_i30: 4,252 of 4,257, i.e. 2 gained and 5 lost against 4,255; all 5 are ties by padscan. NOT CLEAN, read this first:
  in that relink g_feFade had NO definition (my tool had dropped the line in src/frontend/loadscreen.cpp). It was an unresolved symbol; the functions matched because addresses are masked. I found it afterwards in link.log,
  put the definition back and fixed the tool. The task allowed one relink, so THE CORRECTED TREE HAS NOT BEEN LINKED. The definition can still move functions that use g_feFade (LTCG sees the object now).
  To check: python build/agent_p8x/rl.py p8x_2 (all 530 TUs, ~6 min), then `grep g_feFade build/relink/p8x_2/link.log` must be empty.

OBJECTS
va       | object                      | before -> after                                   | status | note
0x44CAA8 | g_saveJob (CSaveJob, 0x78)  | 3 parts -> 1                                      | done   | game/savegame.h; +0x6C clusters needed, +0x70 free, +0x74 cluster size
0x4A4B90 | g_app (CAppState, 0x2610)   | 5 parts -> 1                                      | done   | app/appstate.h; debug is a CDebugDisplay; g_game follows
0x49F550 | g_lobbyPlayInfo (0x4E0)     | 5 parts -> 1 LobbyApiRoomT                        | done   | eaonline/lobbyroom.h (new)
0x478A50 | g_tuningBank (0xB10)        | g_vehicleTuning + g_cullTotals -> 1 CTuningBank   | done   | physics/vehicletuning.h
0x75DB80 | g_rsQueuedTab, 0x75D4A0 g_rsValueTab | g_rsQueued / g_rsValue are [0x42]        | done   |
0x4D6170 | g_graphicsManager (0x9C8)   | 33 parts + 2 second names -> members              | done   | render/graphicsmgr.h; 252 files
0x3F9CC0 | g_statusTable (0x9F8)       | 52 names -> CLock entries                         | done   | game/statustable.h, gamemodes/statustable_aae48.h; 76 files
0x557880 | g_feFade (CFeFade, 0x1A00)  | 31 parts and CFeObject (a second view) -> members | done   | frontend/fefade.h; 413 files

FUNCTIONS THE MERGES TURNED (harness score)
va      | before -> merged -> now | status | note
0xEDDC0 | 0 -> 29 -> 0  | MATCH | two named constants (27.0f, 28.0f) are plain numbers now
0xE8BC0 | 0 -> 12 -> 0  | MATCH | 8 named constants, not 11
0x90FC0 | 0 -> 5 -> 0   | MATCH | `CFeTexDict &dict` in both allocation helpers
0xF1410 | 0 -> 80 -> 0  | MATCH | `float flash = d.m_C8;`
0xF2570 | 0 -> 24 -> 0  | MATCH | `const CVec2 &k = g_feFlagCellK2;`
0xF9CE0 | 0 -> 135 -> 0 | MATCH | `const CVec4 &panelA = g_feFade.m_panelA;`
padscan: 0xE8BC0 0xEDDC0 0xF2570 0x90FC0 0xF1410 are 0 at 8 of 8 pads. 0xF9CE0 was 0 at the one pad its variant run used.

RELINK (build/relink/p8x_1, log build/agent_p8x/rl1.log): every src TU of the real tree, so it also holds p7x's, p5x's and p9x's work of that moment
gained: 0x5CA10 (o1x), 0xF31E0 (tie). lost, with the padscan result (32 pads, step 2); each link score is one of the scores padscan gives:
  0x2AEA0 link 5  | 0 at 21 pads, 5 at 11           0x66C40 link 2 | 0 at 23, 2 at 9
  0x303D0 link 2  | 0 at 27, 2 at 5                 0x5C380 link 6 | 0 at 11, 6 at 21
  0xB4B10 link 27 | 0 at 23, 3 / 27 / 31 at 3 each
Ties not in the link's list, harness: 0x186030 and 0x73CE0 0 at 32 of 32; 0x1B64E0 0 at 30; 0x5F0A0 0 at 30; 0xF31E0 0 at 29; 0xBA6A0 0 at 20; 0x5FD30 0 at 9; 0x5F4A0 0 at 1.
Not made neutral: 0x66C40 (6 forms: order of i, k, j and db, i set to 0 in the declaration, no nitems) and 0x303D0 (4 forms: place of `i = 0`, `arg` first, cast): the same pads or worse. 0x2AEA0: k1 had tried 12 forms.

BEHAVIOUR (only in a real link; the machine code of the functions is the same)
- the loaders read the lock entries C_vt_003AAE48::V00 fills; before, separate zero globals (g_lsTexLocks, g_slotStateA/B/C declared [1] but indexed by slot, g_btvSizeA/B, g_lock*)
- the tuning reset clears the slots the readers use; the save menus read the sizes Setup 0x21C20 writes; g_app's debug flag at 0x4A52B2 can be set
- the running screen, phase and timer of the front end are one place for all writers and readers

NEW TOOLS
tools/partmember.py (+ test): globals -> typed members, `--config` for the rows of config/. tools/objcensus.py (+ test): p3x's census, moved from build/agent_p3x/census.py, with readonly.py's classes.
tools/xemurun.py: the screen anchor is g_feFade + 0x1F0 in new builds, the old symbol in older ones. Compiled only, not run.

RULES (docs/research/ltcg-matching.md "p8x", one line in docs/RULES.md)
1. Merging parts takes names out of a function and turns operand orders at EVERY pad (no tie): name one member by a reference, or make a named constant a number.
2. One definition of the container must survive in src/: a missing one matches everywhere and shows only as unresolved in link.log.
3. A class with virtuals as container: raw storage + /alternatename in the driver, address in an escape array.

CENSUS NOW: 63 pairs in 17 containers (tools/objcensus.py build/relink/p8x_1 -> build/reports/objcensus.tsv; g_feFade was missing in that link and so is not a container in it)
Look like real parts, worth a next batch (my reading of the names and addresses, not checked in the game code):
  0x47A0D0 g_raceKfsLoad: 0x47A0D4 0x47A100 (read only) 0x47A104 0x47A105 0x47A10C 0x47A110
  0x54FF30 g_widgetMgr: 0x5501F4 g_fe5501F4_, 0x550886 g_fe550886_ (both read only)
  0x40B310 g_soundMgr: 0x411BE4 g_sfx411BE4_, 0x411C15 g_sfx411C15_ (parts of g_sfx; both used in flow_004.cpp)
  0x4A71A0 g_game: 0x4D1FE8 g_eventDb4D1FE8_ (read only), 0x4D532C g_textBank
  0x464018 g_carSlots: 0x464688 g_feFlagBoxTexture (read only), 0x464654 g_feArrowTexture
  0x5A9A00 g_effectsManager: 0x60DF78 g_fxEpoch (read only), 0x5B93A4 0x5C74F4 0x5D5644 0x5E3794 0x5E38BC 0x5E39AC 0x5E3A9C 0x5E3B8C 0x5E3C7C 0x5E3D6C (start-up writes)
  0x64B288 g_snapshot: 0x734FA0 g_fxContactCount (read only), 0x64B380 g_slotCars, 0x667E90 g_localSlotA
  0x572980 g_netSession: 0x57392C g_netComms, 0x57BC28 g_xnetLink
  0x60E200 g_fxFireSys: 0x60E2F0 g_fxRng.   0x47A140 g_aiTuning: 0x47A270 g_trailMemory
  0x467A28: 0x4682E8.   0x56C850: 0x56D250.   0x56FD98: 0x56FDA0
Look false (an extent that runs into the neighbours): 0x40B310 / 0x40E120 with audio_018.cpp's ten s_* statics and with each other; 0x40F7E0; 0x3F7140 / 0x3F7174 (g_blendWaves, g_blendFrom1, g_blendFrom3)

MERGE ITEMS
- LobbyApiSetPlayInfo is a second name of LobbyApiRoomDecode 0x216810 (p4x)
- symbols.csv, proposed new row: 0x0049F550,g_lobbyPlayInfo,data,LobbyApiRoomT,likely,p8x,0x4E0 bytes (include/eaonline/lobbyroom.h)
- config rows changed: symbols.csv 63 + 17 renamed (`was g_x` in the notes; p3x's list is in it) and 6 texts; data_cppescape.csv 4 and data_noescape.csv 5 rows of parts dropped, harness_objects.csv 7, undefdata_hints.csv 2.
  g_statusTable.mode / m_modeHold and g_feFade.m_result / m_pad had "do not escape" rows (0x12790, 0x7BC60, 0x85590). None of the three is lost in the relink; for g_feFade that says nothing yet (see the top).
- port/: the tool renamed the parts in port/ sources too. No PC build was made.
- harness: a few drivers got their include or storage by hand (locks, headdu, worldtime, entitymgr, playercarrumble, screens_030, carstats)

SPLIT CORRECTIONS: none.

CHECKS
progress.py whole tree after the last source change: 4,704 of 4,707, no error rows; compared with build/progress.json of the batch start (build/agent_p8x/lost.py), not with a tuscore --cmp per TU for the 413 files
argroles: 0 rows. annbind: 0. gate.py p8x: 0 errors, 0 warnings. symstarts: clean. undefdata: g_feFade and the other containers are no longer missing
switchcheck: 485 same, 1 CASES row, 0x1BDE00 (online_007.cpp): documented there as the same behaviour, not mine
xcuvals --operands: 38 rows. By their symbols they read as neighbours of a string or table in the harness DLL, but I did not check them one by one; one names my object: 0x17EE00 0x549E30 "g_feFade+0x40"
  (src/physics/corona.cpp uses only g_feFade.m_screen; probably a static the map does not list)
NOT DONE: a relink of the corrected tree; a full ltcgfull run; a play or PC build; xemurun.py in use.

FILES: about 290 src, 110 include and 365 harness files differ from 9cb5003b6 in the tree (all agents together). Mine by container: the maps build/agent_p8x/m_*.txt and `partmember.py MAP` name them. New: include/eaonline/lobbyroom.h,
tools/partmember.py, tools/test_partmember.py, tools/objcensus.py, tools/test_objcensus.py. Backups before the last three containers: build/agent_p8x/before_gm.tar, before_st.tar, before_fe.tar (delete after landing).

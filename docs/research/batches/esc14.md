esc14 (Opus): typed data definitions for the whole-program link
=================================================================

Summary
- New tool tools/datadefs.py: collects the unresolved C++ data symbols of the first ltcgfull link (build/ltcgfull/link1.log),
  finds declaration/type/address, assigns the owner TU by address (XCU hull -> segment -> TU; else sole user TU with a
  member guard; else link-order neighbours), emits per-TU definition blocks (initialisers from the XBE for builtin
  scalars/arrays; .data in address order; .bss in predicted bss_order) and checks the predicted .bss order against the
  original addresses. Dry run by default; --apply writes a marked block and dedupes the TU's own harness files.
- tools/ltcgfull.py: link1.log; data stand-in TUs (build/ltcgfull/standins/, one per declaring header) for every still
  unresolved data symbol; /EXPORT of escaping data (export = escape); --extra, --no-data-standins, --no-export-data.
- config/data_noescape.csv: 20 measured non-escaping globals, each with the function(s) that prove it.
- ltcgfull: 1255/2249 -> 1283/2249 on the same tree (+28, 0 lost). (The task's 1252/2244 was an older tree; other agents
  added 5 functions meanwhile; 1255 is the same-tree baseline.)
- Applied to camera (3 defs, 2 TUs) and hud (9 defs, hud_009.cpp). gamemodes was tried first: after the member guard all
  5 of its candidates are refused (fields of the lock tables / foreign tuning tables), so nothing to apply there.
  progress.py camera / hud: per-function results identical to the baseline (no DRIFT/ERROR/lost match).
- Full progress.py before/after: 1709 -> 1640 matched, but all 69 lost functions are in gamemodes_009/011/013, which
  ANOTHER AGENT changed during this run (git status: src/gamemodes/gamemodes_009/011/013.cpp, include/gamemodes/modec.h,
  harness/gamemodes/moderules.standins.h, new modec.v02.standins.h; also cg1 audioengine/render2d_005). Their harness
  builds now fail with LNK2001 on stand-in functions (CMusicPlayer::SetModeOol, CSnapshotBuffer::FillHeader, ...).
  esc14 did not touch gamemodes (no datadefs block or harness dedupe there). No change in any other file.
  Before: build/esc14_before.json; after: build/esc14_after.json.

Table (this was a research/tooling task; the "functions" are the ltcgfull gains/losses measured)
va | size | status | attempts | note
0x00027D50 | - | ltcgfull differs -> MATCH (experiment only) | 4 | needs g_race2E1F0 (=g_raceObj+0x2E1F0) and g_752D80 to escape; the stand-in for app/racetask.h doesn't compile alone, so it is not in the 1283
0x00165460 | - | ltcgfull kept MATCH | 2 | lost when g_3F7278 is exported; denied (open: why the original keeps the load first)
28 functions | - | ltcgfull differs -> MATCH | - | with stand-ins + default escape: 0x110E0 0x20860 0x27920 0x29AE0 0x2BBB0 0x2DE40 0x3B180 0x44EF0 0x511C0 0x89FE0 0x92160 0x991F0 0xAA240 0xBEB80 0xBF5F0 0xBF7F0 0xBFC40 0xC2D90 0xC3CA0 0xE2D30 0xE9D20 0xEF060 0xF0DF0 0xFB810 0x155720 0x16A310 0x190110 0x1BD420 (see build/agent_esc14/ltcg_after2.json)

New matching rules
- R-ltcgfull-3: under LTCG a defined global whose address doesn't escape behaves exactly like an undefined external
  (483 stand-in definitions without export: 0 changes). /EXPORT or dllexport of a data symbol = address escape
  (0x27D50: escape array and dllexport give identical +4).
- Most game globals escape, and the original's instruction stream doesn't tell which (imm32/data-dword scan: 0 effect).
  Escaping every missing global: +28/-19; the 19 losses trace to 20 globals (config/data_noescape.csv), many in the
  0x4A1B98-0x4A1F70 "one or two scalars per TU" stream = likely explicitly zero-initialised or function-local statics.
- An "unresolved global" inside a constructed object (g_raceObj 0x4A71A0-0x4D53C0; XCU obj= containers within their
  own hull) is a member: it escapes with the object. xcu_segments' obj=0x40E120 (g_audioGame) is in .data, not in
  its segment's hull; using hull end as extent over-escaped half of .bss (-17).
- Placeholder names don't reproduce .bss order: 20 TUs with >=2 .bss items, 4 consistent, 783/1543 pairs inverted
  (chance). Rename per bss-order.md section 5 before the final link.

Split corrections
- None to tu_split.csv. Note: datarefs sole-user ownership is unreliable for struct fields in .data (0x3F9DD4..0x3FA5C4 are
  lock-table fields used only by gamemodes_013, next to fields used by vehicle/world TUs); the tool refuses these.

Merge items for header owners (same address, several names; full list: python tools/datadefs.py --verbose)
- 0x004A4B90: g_app / g_debugFont / g_paused (three unrelated names: at least two are members/offsets)
- 0x004D6520: g_cameraHolder / g_currentView / g_feView; 0x004D6524: g_currentView2 / g_feViewRecord
- 0x004D6198: g_screenOffset / g_screenOffsetX / g_steerX; 0x004D619C: g_screenOffsetY / g_steerY
- 0x004D6170: g_graphicsManager / g_splitView; 0x004D6180: g_font / g_hudFont; 0x004D6B30: g_feClearedFlag / g_loadingFrameDrawn
- 0x0060EA00: g_entityMgr / g_raceClock; 0x006137E0: g_roadNet / g_trafficWorld; 0x00572980: g_netSession / g_netSessionShutdown
- 0x00557880: g_feFade / g_feObject; 0x00557990: g_feWhite / g_feCameraTarget; 0x00557A70: g_557A70 / g_feCurrentScreen
- 0x00567170: g_frontEndFlow / g_menuFlow; 0x00463AF0: g_eventRequest / g_fe_463AF0; 0x00463B70: g_fe_463B70 / g_lobbyServiceId / g_tourRaceIds
- 0x00463C08: g_fe_463C08 / g_seriesInfo; 0x00463C64: g_fe_463C64 / g_tourPairs; 0x00463C78: g_frontEndRequest / g_463C78
- 0x0044CFBC: g_goalSet / g_profile; 0x0044CFC8: g_records / g_carUnlocked / g_vehicleUnlocked; 0x0044D00B: g_goalDone / g_savedGoalMet
- 0x00731F90: g_localCountA / g_numPlayers; 0x00731F9C: g_hudCarCount / g_numFlowCars / g_numSlotsC; 0x00734FA0: g_fxContactCount / g_numContacts
- 0x00667E90: g_localSlotA / g_playerCars; 0x00478A50: g_tuningBank / g_vehicleTuning; 0x004115E8: g_musicPlayer / g_sfxVolume
- 0x003EAF30: g_gameDataFile / g_gamedataName; 0x003F9D24: g_snapBufferLock / g_unk3F9D24; 0x003FA5C4: g_3FA5C4 / g_scratchLock
- 0x0047A134: g_47A134 / g_replayCameraBase; 0x004A1D2A: g_debugTextured / g_texturedFlag; 0x0075DB70: g_2dBoundTexture / g_rwBoundTexture / g_rwXbStageTexture
- 0x005A3759: g_5A3759 / g_fe_5A3759 / g_trafficFrozen2; 0x005A375A: g_5A375A / g_fe_5A375A
- 0x00752D32: g_752D32 / g_raceOver; 0x00752D33: g_752D33 / g_noFrontEndReturn; 0x00752D80: g_752D80 / g_trafficFrozenFlag
- Conflicting types: g_carMgr (CCarMgr in hud/racestate.h + traffic/carview.h vs CEntityTable in src/vehicle/crashprops.cpp),
  g_carUnlocked (char[67] vs bool[NUM_CARS]), g_hudBarTexture (CTexture* vs C2DTexture*), g_laneKeys (SLaneKey[128] vs int[128][2]),
  g_promptIconTex (CTexture*[] vs C2DTexture*[]), g_saveFlowMaster (CStateMachine vs CSaveFlowMaster), g_snapshotInData (void* vs char*),
  g_trackVariants (two bounds), g_vehicleCategory (two bounds).
- Headers that don't compile standalone (stand-ins skipped): app/racetask.h, assets/skeldebug.h, frontend/eventcars.h, fx/fxtypes.h, hud/racestate.h.
- 80 declarations are g_raceObj members (0x4AE1FC..0x4D53B0, e.g. g_race2E1F0, g_playerFlows, g_timeStep): should become g_raceObj fields.
- 112 declarations are `T x[]` with no bound: give them their bound.

Not touched: src/frontend/widgets/C_vt_003AB5A0.cpp / C_vt_003AB5D0.cpp (the tool would place g_fe_570D40 and
g_promptBoxTextH in C_vt_003AB5A0.cpp; left for that agent). No frontend TU was applied.

Next (cheap batch work)
- Run `python tools/datadefs.py --subsystem <s> --apply` per subsystem, then `progress.py <s>`; resolve LNK2005 in shared *.standins.h by hand.
- Fix the 5 non-standalone headers (gives racetask.h's stand-ins, incl. the 0x27D50 group).
- Resolve the alias and conflict merge items above; add bounds to the 112 `[]` declarations; move the 80 g_raceObj members into CRaceObj.
- Grow config/data_noescape.csv only with measured evidence (a function lost when the global is exported).

Proposed config/symbols.csv rows (placed globals whose address isn't in the file yet)
0x0047A10C,g_47A10C,data,,likely,esc14 datadefs,owner src/race/race_003.cpp
0x0047A0D4,g_47A0D4,data,,likely,esc14 datadefs,owner src/race/race_003.cpp
0x005A3718,g_5A3718,data,,likely,esc14 datadefs,owner src/net/netsession.cpp
0x005A3764,g_5A3764,data,,likely,esc14 datadefs,owner src/net/netsession.cpp
0x005A376C,g_5A376C,data,,likely,esc14 datadefs,owner src/net/netsession.cpp
0x0057BD1C,g_fe_57BD1C,data,,likely,esc14 datadefs,owner src/net/netsession.cpp
0x0057C1B8,g_fe_57C1B8,data,,likely,esc14 datadefs,owner src/net/netsession.cpp
0x0057C1C4,g_fe_57C1C4,data,,likely,esc14 datadefs,owner src/net/netsession.cpp
0x0057C390,g_fe_57C390,data,,likely,esc14 datadefs,owner src/net/netsession.cpp
0x0057C3CA,g_fe_57C3CA,data,,likely,esc14 datadefs,owner src/net/netsession.cpp
0x005A3740,g_fe_5A3740,data,,likely,esc14 datadefs,owner src/net/netsession.cpp
0x005733DC,g_lobbyAddr,data,,likely,esc14 datadefs,owner src/net/netsession.cpp
0x005729A8,g_netNumPlayers,data,,likely,esc14 datadefs,owner src/net/netsession.cpp
0x005729F8,g_netTick,data,,likely,esc14 datadefs,owner src/net/netsession.cpp
0x0057BC28,g_xnetLink,data,,likely,esc14 datadefs,owner src/net/netsession.cpp
0x0064B30C,g_64B30C,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x00735520,g_735520,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x00735524,g_735524,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x0073553C,g_73553C,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x00735540,g_735540,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x0073554B,g_73554B,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x0073B2A8,g_73B2A8,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x0073B8A8,g_73B8A8,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x00752D30,g_752D30,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x00752D31,g_752D31,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x00752D81,g_752D81,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x007397C0,g_boostFxA,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x007397C4,g_boostFxB,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x0060EA18,g_clockState,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x0073A214,g_debugPlaneY,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x0060EA1C,g_frameTime,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x0073BACA,g_hudHidden,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x00731F98,g_localCountB,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x00734FB0,g_maskA,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x00734FA8,g_maskB,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x007397B0,g_meshRenderer,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x00667E80,g_numEntities,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x0073A164,g_pickupState,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x00738748,g_score0,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x00739798,g_score1,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x0064B288,g_snapshot,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x0060EA20,g_worldTime,data,,likely,esc14 datadefs,owner src/debug/entitymgr.cpp
0x003C1068,g_audioDevice,data,,likely,esc14 datadefs,owner src/audio/b3xboxfx.cpp
0x004130E0,g_axisNegX,data,,likely,esc14 datadefs,owner src/assets/assets_002.cpp
0x004130C0,g_axisNegZ,data,,likely,esc14 datadefs,owner src/assets/assets_002.cpp
0x004130D0,g_axisPosX,data,,likely,esc14 datadefs,owner src/assets/assets_002.cpp
0x00413100,g_axisPosY,data,,likely,esc14 datadefs,owner src/assets/assets_002.cpp
0x004130F0,g_axisPosZ,data,,likely,esc14 datadefs,owner src/assets/assets_002.cpp
0x003EC8D8,g_bankDir,data,,likely,esc14 datadefs,owner src/audio/audio_020.cpp
0x003EC8E8,g_bankExt,data,,likely,esc14 datadefs,owner src/audio/audio_020.cpp
0x003EC8EC,g_bankRegion,data,,likely,esc14 datadefs,owner src/audio/audio_020.cpp
0x0054F46C,g_breakerRandScale,data,,likely,esc14 datadefs,owner src/render/C_vt_003AB368.cpp
0x004073C8,g_carArrowLeftUV0,data,,likely,esc14 datadefs,owner src/frontend/widgets/C_vt_003AB568.cpp
0x004073D0,g_carArrowRightUV0,data,,likely,esc14 datadefs,owner src/frontend/widgets/C_vt_003AB568.cpp
0x004073D8,g_carArrowRightUV1,data,,likely,esc14 datadefs,owner src/frontend/widgets/C_vt_003AB568.cpp
0x004073C0,g_carArrowSize,data,,likely,esc14 datadefs,owner src/frontend/widgets/C_vt_003AB568.cpp
0x005A62D0,g_contactScratch,data,,likely,esc14 datadefs,owner src/vehicle/vehicle_004.cpp
0x005A7F9C,g_debugDisplay5A7F9C,data,,likely,esc14 datadefs,owner src/vehicle/vehicle_006.cpp
0x0060E040,g_environment,data,,likely,esc14 datadefs,owner src/world/environment.cpp
0x00557980,g_feBackdropColour,data,,likely,esc14 datadefs,owner src/frontend/loadscreen.cpp
0x0055927D,g_feFlag_55927D,data,,likely,esc14 datadefs,owner src/frontend/loadscreen.cpp
0x0055927E,g_feFlag_55927E,data,,likely,esc14 datadefs,owner src/frontend/loadscreen.cpp
0x0055927F,g_feFlag_55927F,data,,likely,esc14 datadefs,owner src/frontend/loadscreen.cpp
0x00557A4C,g_feHeapLayers,data,,likely,esc14 datadefs,owner src/frontend/loadscreen.cpp
0x00557A64,g_feScreenPhase,data,,likely,esc14 datadefs,owner src/frontend/loadscreen.cpp
0x00557A5C,g_feScreenTimer,data,,likely,esc14 datadefs,owner src/frontend/loadscreen.cpp
0x0038A280,g_feSlotTexNames,data,,likely,esc14 datadefs,owner src/frontend/loadscreen.cpp
0x00557A20,g_feTexDict,data,,likely,esc14 datadefs,owner src/frontend/loadscreen.cpp
0x005578C0,g_feTextColour,data,,likely,esc14 datadefs,owner src/frontend/loadscreen.cpp
0x005578D0,g_feTextColour2,data,,likely,esc14 datadefs,owner src/frontend/loadscreen.cpp
0x00557838,g_fe_557838,data,,likely,esc14 datadefs,owner src/frontend/loadscreen.cpp
0x00557A60,g_fe_557A60,data,,likely,esc14 datadefs,owner src/frontend/loadscreen.cpp
0x00557A68,g_fe_557A68,data,,likely,esc14 datadefs,owner src/frontend/loadscreen.cpp
0x00557A6C,g_fe_557A6C,data,,likely,esc14 datadefs,owner src/frontend/loadscreen.cpp
0x00404DF0,g_feListAnchor,data,,likely,esc14 datadefs,owner src/frontend/online/C_vt_003ABF94.cpp
0x00556094,g_feLobbyBusy,data,,likely,esc14 datadefs,owner src/frontend/widgetmgr.cpp
0x0055609E,g_feLobbyCursor,data,,likely,esc14 datadefs,owner src/frontend/widgetmgr.cpp
0x00550E8C,g_fe_550E8C,data,,likely,esc14 datadefs,owner src/frontend/widgetmgr.cpp
0x0055490A,g_fe_55490A,data,,likely,esc14 datadefs,owner src/frontend/widgetmgr.cpp
0x00554948,g_fe_554948,data,,likely,esc14 datadefs,owner src/frontend/widgetmgr.cpp
0x0055494A,g_fe_55494A,data,,likely,esc14 datadefs,owner src/frontend/widgetmgr.cpp
0x00554954,g_fe_554954,data,,likely,esc14 datadefs,owner src/frontend/widgetmgr.cpp
0x00554968,g_fe_554968,data,,likely,esc14 datadefs,owner src/frontend/widgetmgr.cpp
0x0055496A,g_fe_55496A,data,,likely,esc14 datadefs,owner src/frontend/widgetmgr.cpp
0x00554990,g_fe_554990,data,,likely,esc14 datadefs,owner src/frontend/widgetmgr.cpp
0x00554994,g_fe_554994,data,,likely,esc14 datadefs,owner src/frontend/widgetmgr.cpp
0x00555994,g_fe_555994,data,,likely,esc14 datadefs,owner src/frontend/widgetmgr.cpp
0x0055599C,g_fe_55599C,data,,likely,esc14 datadefs,owner src/frontend/widgetmgr.cpp
0x005559A4,g_fe_5559A4,data,,likely,esc14 datadefs,owner src/frontend/widgetmgr.cpp
0x003C8378,g_feMovieBank,data,,likely,esc14 datadefs,owner src/app/feloadtask.cpp
0x004D61D2,g_feViewPasses,data,,likely,esc14 datadefs,owner src/render/radialblur.cpp
0x004D617E,g_fe_4D617E,data,,likely,esc14 datadefs,owner src/render/radialblur.cpp
0x004D617F,g_hudWideBar,data,,likely,esc14 datadefs,owner src/render/radialblur.cpp
0x004D6290,g_invViewWidth,data,,likely,esc14 datadefs,owner src/render/radialblur.cpp
0x004D6330,g_invViewWidth2,data,,likely,esc14 datadefs,owner src/render/radialblur.cpp
0x004D64D8,g_rwCamera,data,,likely,esc14 datadefs,owner src/render/radialblur.cpp
0x004D6B24,g_safeAreaLeft,data,,likely,esc14 datadefs,owner src/render/radialblur.cpp
0x004D6B20,g_safeAreaRight,data,,likely,esc14 datadefs,owner src/render/radialblur.cpp
0x004D6B28,g_safeAreaTop,data,,likely,esc14 datadefs,owner src/render/radialblur.cpp
0x004D6190,g_screenAccumY,data,,likely,esc14 datadefs,owner src/render/radialblur.cpp
0x004D6530,g_screenHeight,data,,likely,esc14 datadefs,owner src/render/radialblur.cpp
0x004D652C,g_screenWidth,data,,likely,esc14 datadefs,owner src/render/radialblur.cpp
0x004D6730,g_shadowConst,data,,likely,esc14 datadefs,owner src/render/radialblur.cpp
0x004D66F0,g_shadowMatrix,data,,likely,esc14 datadefs,owner src/render/radialblur.cpp
0x00567820,g_fe_567820,data,,likely,esc14 datadefs,owner src/frontend/flow/menuflow.cpp
0x00567822,g_fe_567822,data,,likely,esc14 datadefs,owner src/frontend/flow/menuflow.cpp
0x00567178,g_netEventArg,data,,likely,esc14 datadefs,owner src/frontend/flow/menuflow.cpp
0x0056B1D4,g_fe_56B1D4,data,,likely,esc14 datadefs,owner src/frontend/screens/screens_012.cpp
0x0056D810,g_fe_56D810,data,,likely,esc14 datadefs,owner src/frontend/screens/C_vt_003ABF04.cpp
0x0056ECCC,g_fe_56ECCC,data,,likely,esc14 datadefs,owner src/frontend/online/C_vt_003AC08C.cpp
0x0056ECD8,g_fe_56ECD8,data,,likely,esc14 datadefs,owner src/frontend/online/C_vt_003AC08C.cpp
0x0056ED58,g_fe_56ED58,data,,likely,esc14 datadefs,owner src/frontend/online/C_vt_003AC08C.cpp
0x0056FD58,g_feBackgroundWidth,data,,likely,esc14 datadefs,owner src/frontend/widgets/widgets_002.cpp
0x00570D40,g_fe_570D40,data,,likely,esc14 datadefs,owner src/frontend/widgets/C_vt_003AB5A0.cpp
0x00571318,g_fe_571318,data,,likely,esc14 datadefs,owner src/frontend/widgets/C_vt_003AB4A0.cpp
0x00571348,g_fe_571348,data,,likely,esc14 datadefs,owner src/frontend/widgets/C_vt_003AB4A0.cpp
0x00571368,g_fe_571368,data,,likely,esc14 datadefs,owner src/frontend/widgets/C_vt_003AB4A0.cpp
0x00571394,g_fe_571394,data,,likely,esc14 datadefs,owner src/frontend/widgets/C_vt_003AB4A0.cpp
0x0057198C,g_fe_57198C,data,,likely,esc14 datadefs,owner src/frontend/widgets/C_vt_003AB500.cpp
0x00571A54,g_fe_571A54,data,,likely,esc14 datadefs,owner src/frontend/widgets/C_vt_003AB500.cpp
0x00572034,g_fe_572034,data,,likely,esc14 datadefs,owner src/frontend/widgets/C_vt_003AB528.cpp
0x00572070,g_fe_572070,data,,likely,esc14 datadefs,owner src/frontend/widgets/C_vt_003AB528.cpp
0x0060DFD0,g_fxTable60DFD0,data,,likely,esc14 datadefs,owner src/physics/corona.cpp
0x0054F394,g_hudGridLeft,data,,likely,esc14 datadefs,owner src/render/render_026.cpp
0x0054F374,g_hudGridRight,data,,likely,esc14 datadefs,owner src/render/render_026.cpp
0x003F9BE8,g_saveLoadPending,data,,likely,esc14 datadefs,owner src/game/savegame.cpp
0x003F9BEC,g_saveLoadResult,data,,likely,esc14 datadefs,owner src/game/savegame.cpp
0x0055A296,g_tagsHidden,data,,likely,esc14 datadefs,owner src/frontend/screenmgr.cpp
0x00408F10,g_unitX,data,,likely,esc14 datadefs,owner src/frontend/render/fe3d.cpp
0x00408F20,g_unitY,data,,likely,esc14 datadefs,owner src/frontend/render/fe3d.cpp
0x00479EC0,g_boostLoopVolume,data,,likely,esc14 datadefs,owner src/audio/vehicleaudio.cpp
0x0039D158,kAmbientSoundA,data,,likely,esc14 datadefs,owner src/audio/audio_017.cpp

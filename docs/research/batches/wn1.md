# wn1: names that said the opposite, or something else

Sources: "Hindering" in dr1, dr2, dr3; "Wrong names" in dr5 and dr4. Each thing was checked in the code before its rename.
Names in src, include, harness, port and `config/symbols.csv` were changed together with the comments that explained them away.

- About 260 functions, globals, types and macros, 89 members, 20 groups of locals, 35 files (`config/file_renames.csv`).
- Before and after: 4254 of 4254 functions match, EA 433 of 433. No final link and no port build were made; port was only searched.

## Globals (the order of .data and .bss has to be checked by the next final link)
- State: `g_gameRunning` 0x4A4B90 (g_paused), `g_replayRunning` 0x752D32 (g_raceOver), `g_autoImpactTime` 0x4AE1DC
  (g_hudShowIcon), `g_numFlowCars` 0x731F9C, `g_flowCarTags` 0x731E90, `g_flowFilm` 0x463C48, `g_saveFlowSlaveObject` 0x3F9A30
  (was "Master"), `g_2dZTest` 0x4A1B98.
- Contacts and props: `g_contactStore` 0x5A3AA0, `g_contactStoreTris` 0x5A3AB0, `g_contactStoreIds` 0x5A52B0, `g_propAnchorPad`
  0x3EBF5C, `g_fxCollidingPairs` 0x731FA0, `g_loosePropTable` and `g_loosePropCount` 0x737680, `g_loosePropRecords` 0x737690,
  `g_propMatrices` 0x737678, `g_propKinds` 0x73767C, `g_numPropTypes` 0x737686, `g_propCounts` 0x737688, `g_propLists` 0x73768C.
- Event data: `g_nearRampKinds` 0x7353E8, `g_trackDataTables` 0x73A164, `g_eventMarkers` 0x734FC0, `g_markerHalfHeight`
  0x41A7A0, `g_markerHalfWidth` 0x41A79C.
- Cars and traffic: `g_impulseCapSpin` 0x3EBF64 and `g_forceCapSpin` 0x3EBF68 (swapped), `g_dentScaleA/B` 0x40AF40/0x40AF50,
  `kSparkMaxRate/MaxSpeed/MinSpeed` 0x3B0400/0x3B0404/0x3B0408, `g_trafficTimedSections` 0x649B97, `g_trafficScripted` 0x649B98,
  `g_vehicleCrashValues` 0x4D2A08, `g_trafficModelStats` 0x479560.
- Fields named with an address: `numAIDrivers` 0x73A1C4, `padRumble` 0x4AE1CC, `crashTournament` 0x4D5270,
  `onlineSingleRaceLogic` 0x4D4F14, `onlineRoadRageLogic` 0x4D4F78.

## Swapped pairs (done through a third name, uses checked by hand)
`m_impulse`/`m_force`, `m_angImpulse`/`m_torque`, `ApplyImpulse` 0x106500 / `ApplyForce` 0x1064B0, `ApplyImpulseCapped` 0x1206D0 /
`ApplyForceCapped` 0x1205E0, `litColourScale`/`unlitColourScale`, `CDebugBox` min/max, `SFxBodyBox` lo/hi (now max/min).

## Left, and why
- `CLAUDE.md` still gives `vehicle/surfaces` as an example for ebxhunt.py; the file is now `vehicle/entitytable`. Not mine to edit.
- `GetStats` 0x18C280 and `m_stat`: three amounts of money of a crash event; which is which is not established.
- `CLaneLimits` behind/ahead, `g_trafficFrozen2` 0x5A3759, `g_trafficFrozenFlag` 0x752D80, `SOnlinePad::stick`, `CScreenView0D78`,
  `g_onlineRowTexts2` 0x3938C4, `CAudioGame1150/1A90`, `CLightVolume`, `SweepKey`, `g_pickupSplineCount`: not established.
- Not reached: five locals of friendslist.cpp's button texts, newaccount's `s_dayIds`/`m_phase`, OnlineAddGame's parameters, `Close()`
  of the extras list 0x813B0 (it opens), `m_fromPause`, "Trail" in trackmesh.cpp, "Vt" names in score.cpp, sumFloor/sumSteep in
  playercarphysics.cpp (~1029, crossed), `fwd`/`up` in propphysics.cpp (~739), folder `src/debug` of b3world and entitymgr.
- `numLaneSteps` (camera/trackdata.h) and `m_numLaneSteps` (debug/entitylayout.h) count the corners (`SCornerEntry`).
- `raceobj.h` holds CB3Game; `CB3HUDLap` is the original's own name. `MODE_STATE_*` is gm1's.

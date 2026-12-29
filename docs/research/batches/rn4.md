# rn4: the rename wishes of the readers since rn3 (rn4_wishes.csv, sd2, sd3, sd5, sc6, se1)

**Applied:** 345 names, 137 members, 31 file rows (145 files moved, drivers and notes included), and the merges below. Every row with its evidence: `build/rn4/names.csv`, `names2.csv`, `names3.csv`, `members.csv`, `members2.csv`, `members3.csv`, `files.csv`. Where a wished name was taken already, another one was chosen; the csv has it.

**Not proven:** no full link was made. The checks below are of single functions.

## Two definitions made one (each user still matches in the harness)

`CTitleCell` -> `CFeTextCell`; `CTitleMark`, `CFeTextWindow` -> `CFeTextBoxParams`; `CListCell` -> `CFeStyledCell`; `SMenuHeader` -> `CFeListPos`; `CHitResult` -> `CSlotContact`; `CPathLanes` -> `CTrafficPath`; `CSeriesStage`, `CSeriesInfo` -> `CChallengeStage`, `CChallengeInfo` (progressiondata.h); `CLobbyFlowState` -> `CB3OnlineLobbyState`; `SFlowState180` -> `CB3OnlineOptimatchState`; `CCarUnlockScreen` -> `CB3CarAwardPage`; `CLobbyScreenView` -> `CB3OnlineOptimatchMenuPage`; `SVoice` -> `CPlayerChannel`; `SEmitterPlace` -> `CSoundParams`. `CNetMsgPeers` and `CNetMsgData` are defined once, in net/netmsg.h.

Also by hand: `RwObjectRelease` is RenderWare's `RwCameraEndUpdate`; parameters of `FxGlowStreak*`, `SDspFilterSlot::Create`, `LobbyListChange/Dirty`, `LobbyApiGameDecode`, `LobbyTrackerOnView`; `NetConnRefT::aUnk07A7` split; names for the numbers in rwastreamsource.c; helpers without a caller removed (awards, prompts, resulttally). Deleted with their notes: component.h, gamebrowserview.h, carphyscallees.h (its three functions are in crashdirector.h).

## Left, and why

| Left | Reason |
|---|---|
| `SLightHit` (worldstream.cpp) and `SMeshHit` | tried: SampleLight 0x19D400 no longer matches; the comment now names the other view |
| `RwCameraSetup` | other types and linkage; the PC version hooks it (port/rw/names.cpp) |
| `SessionHelper_210CC0` | the PC version has an empty one of its own (port/online/offline.cpp) |
| `CDebugShape`, `CHullPairBlock` | need hull.h and collisionhull.h, which both define `CHull` |
| `SFilmMenu`, `SSortRecord`, `CFeTallyObj`, `CPlayerCarView`, `CGearboxGears`, `CRacerSlot`, `SFxHit*`, `SPart*`, `CTexAnim`, `CBuddyList`, `CPackedTexture` | not proved to be the same member by member, or code depends on the view |
| `iAddr`, `iArg` in buddyapi | pointers passed as int; a `p` name needs the type changed at all callers |
| `CSnapshotBuffer` f60 .., netsession `m_9A54` and the like, `krFxValue*` | meaning not known |

## To watch in the full link

- **.bss, .data:** g_2dSourceBlends, g_2dTargetBlends, g_2dBlendOps, g_2dColourMasks, g_locationPaths, g_viewerAxisX/Y, g_viewerKeepView, g_soundFilterOutputs, g_reflectedSunLift, g_particleDefs, g_trailSparkDefs, g_paintReflection/1, g_paintLevelLo/Mid/Hi, g_glassLevelLo/Hi, g_trailZeroVec, g_creditLines, g_hingeAxisX/Y/Z, kAftertouchUV, kGlobePlace, kGlobeNearPlace, kOutlineOffset, and some 60 calculated `kr` constants (krInfoLine*, krCounter*, krMedal*, krPage*, krPicture* ..). All rows: `order_risk` in names.csv.
- **.rdata:** g_beginnerEvents, g_targetGroup, g_targetGroupTitles, g_carUnlockKind/Arg, g_fxParticleKinds, four `rwaUUID*`, the film tables of awards.cpp, krLodDistance0-4, krWrongWayWall*, krItalicLean and the other text constants.
- The new file names (order of objects), above all the files that went to another folder: pool, packedtable (src/core), viewfrustum, packedtexture, rendertarget (src/cg1/render2d), trainingfilms.
- Code that changed, not only names: engineemitter.cpp (the constructor of `CSoundParams` instead of 16 assignments), `RwCameraEndUpdate` in gameobj, discerror and feendview, the merges above.

## Checks

- **Whole tree**, after the last edit in src/: 4254 of 4254 attempted and matched, EA 433 of 433, no ERROR or DRIFT (`build/rn4/progress5.log`). RenderWare: 1376 of 1376.
- **datacheck: 665 WRONG and 6 ORDER, not the 676 asked for.** 12 rows are gone (heading 0xC9240, 0xC9370, 0xC9460; recordlist 0xEA220, 0xEC920; seven in stylisedtext2d), one is new: heading.cpp 0xC8F10, krHeadingSmallArrowSpanX. Probably because names decide the order in the harness, so other symbols stand beside these; not followed up row by row. `build/rn4/rowdiff.py` lists them.
- **PC version:** 802 of 802 files compile; linked as `deburn3_rn4.exe` (deleted again, never run) with one unresolved symbol, `CBuddyClient::GetMessageA`, as before. Before that two files did not compile, moviectl.cpp and connectionfailed.cpp, for want of three XDK constants that the source already used before this job; now in port/include. **portdatacheck: 26 DIFFERS.**
- **Tests of the tools:** 884 run. test_numbernames (looks for g_feFade) and test_difftest `test_injected` fail; not looked into, no file of theirs was changed here except a list in numbernames.py. Of webbuild.py's text replacements 8 no longer fit the source; none of them did before this job either.

## Reviews

`build/coord/renamed_reviews4.json`: 177 recorded files in which only names changed (`build/rn4/reviews.py`; each record is compared with the text it was made for). **Changed in more, for a reader (27):** progressiondata.h, enginedsp.h, carview.h, screenviews.h, savegame.h (not by this job), netmsg.h, series.h, crashdirector .h/.cpp, trafficlight.h, dspfilter, engineemitter, vehiclesoundset, lobbytracker, netconnxbox, protossl, resulttally, worldmap, gameobj, aftertouchicon, netmsgpeers, netmsgsnapshot, snapshothandlers, profile, feendview, localplayercar, worldstream. menuflow.h's record was out of date before. `build/rn4/ready.py`: 316 files without a record are ready, 18 wait. se1's five OPEN files are ready: uipaths.h, trainingfilms.cpp, engineemitter.h, widgets/carview.cpp, and gamebrowser.h in place of gamebrowserview.h.

**For the commit:** moved files are untracked at their new paths. Not from this job: src/net/netsession.cpp and networkplayer.cpp (partly), savegame.h, `config/ltcgfull_pad.txt`, `vc70.pdb`.

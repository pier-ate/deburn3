# rn3: the rename wishes of the third review round (rv8 to rv16, judged by rvr to rvz)

**Applied:** 206 names, 122 members, 47 file rows (268 files moved, drivers and notes included), and the merges below. Every row with its evidence: `build/rn3/names.csv`, `names2.csv`, `names3.csv`, `members_now.csv`, `files.csv`. The readers' judgement replaced the rows that were marked as waiting.

**Not proven:** no full link was made. The checks below are of single functions.

## Two definitions made one (each checked in the harness)

`CTrafficRoute` -> `CTrafficCar`; `CJunction` -> `CTrafficPath`; `CBreakerState` -> `CB3CrashScore`; `CHudElement` -> `CHudSprite`; `SFxFireSlot` -> `SSparkParticle`; `SRoadDbgNode` -> `CRoadNode`; `CChoiceView` -> `CB3RecordsSelectPage`; `CExtrasList` -> `CB3MyBurnoutRewardsPage`; `CCrashCar` -> `CB3TrafficVehicle`; `CSfxVoiceOwner` -> `CSfxPlayer`; `CLapSource` -> `CEventHeader`; the second `EmptyConstructor` -> `SEmptyRecord`.

Also by hand: the `FlowStep*` functions have names of their own (`AskToConfirm`, `OpenPostEventPage`, `OpenEventMenu`, `OpenKindMenu`, `ShowNextAwardTakedowns/Race/Crash`); `RestartSave` and `NotifyMenuFlow` are declared in `savestate.h`; false comments in idlist.h, appstate.h, eventmarkers.h, input.h and racers.h corrected; old names in original-bugs.md, game-architecture.md and symbols.csv.

## Left, and why

| Left | Reason |
|---|---|
| `CTexAnim`, `CTexAnimSet` and `CStaticInstance`, `CStaticWorld` | they read the flags in different widths |
| `SEntTypeEBody` and `CVehicleBank`; `SStreamedBody` and `CVehicle`; `CPlayerCarView` and `CVehicle` | a constructor or the layout depends on the partial class; only renamed |
| `CTrackAudioPlace`, `CAmbientSlotsPlace` | `CVehicleSoundSlot` is defined twice under them |
| `CChaseState` and `CB3BehaviourRotate`; `CGearboxGears` and `CGearbox` | not proven to be one class |
| `g_firstPlayerCar` and `g_playerCars` | one address, two types |
| `RwCameraSetup` (is `RwCameraShowRaster`) | declared with other types and C++ linkage in discerror.cpp, gameobj.cpp, the harness and port/ |
| `CSnapshotBuffer` f60 to f74, `SRec16`, `SObjD0`, `GetRec`, `padRumble`, `krRank*`, `krGauge*` | meaning not known, or the names decide the order of constants |

## To watch in the full link: renamed globals

- **.data, .bss:** g_firstPlayerCar, g_firstNetworkCar, g_numPlayers, g_numNetworkCars, g_twoPlayerWins, g_splitScreenStage, g_onePlayerStage, g_carViewer, g_firstSeriesStage, g_revPause, g_heldFrameRuns, g_reqStepFrame, g_skyBackdropTex, g_skyViewTex, g_skyCubeTex, g_stageStateValue/Queued/Count/List, g_carMeshTex, g_pointBone, g_boneMirror, g_crashScore, g_hudMaxNodes, g_frontEndShared, g_player1LastInputTime, g_player2LastInputTime, g_viewModePlayer1/2, g_launchHostId, g_outMsgBuffer, g_rwCurrentCamera, g_netPlayerPtrs, s_aftertouchGlow/Tint/Verts.
- **.rdata and shader data** (sections not checked one by one): g_vsDeclTrackLine, g_vsTrackLineCode, g_psTrackLineDef, g_vsMirroredSkyCode, g_psMirroredSkyDef, g_trackTrailerLoads, g_startFlagAngle, g_awardMessageDefs, g_goalGroupTextIds, kTrackHintTexts, krImpactTextLineHeight, kImpactButtonSize, kImpactIconSize, krAftertouchIconU1/V0/V1 and the other renamed `constant` rows of names.csv.
- The new file names (order of objects), and `CIdList`, whose arrays are now 128 long.

## Checks

- **Whole tree**, after the last edit: 4254 of 4254 attempted and matched, EA 433 of 433, no ERROR or DRIFT (`build/rn3/progress5.log`).
- **datacheck: 676 WRONG and 6 ORDER, not the 743 asked for.** The 67 rows that are gone are all LOW ("WRONG?"), in 21 functions of src/hud; no row is new, and the sure ones are the same. Most of them named `g_hudMaxTexts` as the symbol in front of a static. In the two harness maps looked at (crashcombo, letterbox), the renamed `g_hudMaxNodes` no longer stands there, but a harness symbol without a known address, which the tool skips. So those statics are now unchecked, not found right. The new number to compare with is 676.
- **PC version:** 802 of 802 files compile. Linked in this worktree as `deburn3_rn3.exe` (deleted again, never run): one unresolved symbol, `CBuddyClient::GetMessageA`, as before.
- **portdatacheck: 27 DIFFERS, 26 in rn2.** Of the names renamed here only `kTrackHintTexts` is among them, so it is probably the new one (no older list to compare). The PC's table is right; the row in symbols.csv is wrong and older than this job: it says 0x38FBFC, the table starts at 0x38FC00 (0x8CE). Left, because tools of the full link read that file.

## Reviews

`build/coord/renamed_reviews3.json`: 184 recorded files in which only names changed, compared word by word (`build/rn3/reviews.py`; `physics/corona` -> `fx/effectsmanager` counts as a name). hudmanager.cpp's record was out of date before.

**Changed in more, for a reader (24):** sfxplayer .h/.cpp, fescreen.h, menuflow.h, racers.h, savestate.h, crashbreakerwidget.h, hudbar .h/.cpp, trafficcar.h, trafficlight.h, flow/mainmenu.cpp, flow/records.cpp, burninglap, crashmode, eliminator, roadrage, roadrage2p, menuinput, crashcamera, score.cpp, roaddebug, trafficvehicle, vehiclefire. In the five game modes it is one `#include`; in crashcamera one cast.

**Ready for a reader now:** `python -X utf8 build/rn3/ready.py` lists 167 files that rv8 to rv16, rvt and rvu read but did not record (it does not know what rvt, rwa to rwd recorded since: trafficdraw, hudboostbar, boostwidget, and the eaonline and renderware rows). First the ones that changed most: trafficcars, trafficsystem, roadnode, roadnetwork, roadnet.h, effectsmanager, breakerstate.h, memorymanager, awardmessage, takedowns, carmeshdraw, scrapes, flow/awards, flow/rewards, profilemenu, rewardsmenu, stats, trophies, eventmarkers.h, idlist.h. **Still waiting (13):** cameratuning, debugdisplay, snapshotbuffer.h, vehiclebank.h, vehiclesim.h, staticworld, texanim, discerror.cpp, hudscore.cpp.

## For the commit

The moved files are untracked at their new paths. `config/ltcgfull_pad.txt` and the comment changes in src/renderware are not from this job. tools/onlinetest.py:272 has old names in a comment only (it uses addresses). The running log pc-port.md keeps old names.

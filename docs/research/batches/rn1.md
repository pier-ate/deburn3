# rn1: the rename wishes of the review reports (rv1, rv2, rv3, rvc, rvd, rve, rvf)

**Applied:** 35 members, 52 other names, 9 file renames (7 sources, 2 headers). Lists with evidence: `build/rn1/members.csv`, `names.csv`, `files.csv`.

| Old | New |
|---|---|
| `m_shortUpdate`, `m_fullUpdate` (CPlayerInput; the same in SNetCarInput, SNetRaceRec) | `m_timedUpdate`, `m_predictUpdate` |
| CSnapHeader `racerFlag`, CRacer `snapFlag`; CNearResult `a b x y z` | `colours`, `colour`; `nearShare resistShare fullPhysics mayHit mayCrash` |
| car tables `idle`, `applyInput`; CNetworkCarSlots `ApplyInput` | `outsideStream`, `setUpCollisionBools`, `SetUpCollisionBools` |
| CCarView `m_force[4]` (the fifth) | `m_pushOut` |
| `CModeCOnline`, `CModeCRun`, `CModeCRacing`, `CModeCStates`, `CModeCStated` | `CB3OnlineStageLogic` (PS2 name), `COnlineStateMode`, `COnlineCrashMode`, `COnlineJointCrashMode`, `COnlineRaceMode` |
| `SModeSlot` `Check`, `Activate`; `m_finished51` | `STakedownShow` `MayStart`, `Start`; `m_stageFinished` |
| `CB3HUDLap` | `CB3HUDImpactTime` (the PS2 list has both; this one shows IMPACT TIME, its size fits better: likely, not proven) |
| `CopySnapshot`, `BreakerAddHit`, `SetMusicMode6`, `LeadFlashTick` | `CopyCarDefinition`, `BreakerAddWreck`, `SetCrashMusic`, `LastPlaceTick` |
| `MarkPlayers`, `MarkPlayersPending`, `..2`, `..4` | `SendModeStatus`, `SendLeaveCountdown`, `SendLeaveNow`, `SendLeaveCancelled` |
| `IsStructuralPart`, `CarPartsLocked` | `IsFrontPart`, `IsCarCrashed` |
| `g_lapMedalPercent`, `g_timeScaleMode`, `g_raceViewReset/Flag` | `g_lapMedalTimes`, `g_raceClockNewRate`, `g_player1Active/2Active` |
| `g_onlinePlayers`, `g_onlineActivePlayer`, `g_camFlag1/2` | `g_pads`, `g_padOfPlayer1`, `g_stopWorldRequest` / `g_runWorldRequest` |
| `g_strikeWidget`, `g_awardsWidget`, `g_barWidget`, `g_popupBarWidget`, `g_strikePipTexture` | `g_primaryMessage`, `g_takedownsWidget`, `g_scoreWidget`, `g_crashComboWidget`, `g_skullTexture` |
| `colourHi/Mid/Lo`, `barColour`; pool and view `layer` | `orange/red/yellow`, `white`; `clipNode`, `root` |
| HUD `m_flag`, `m_spriteA/B`, `m_icons`, `m_padE8`, `layerA/B`, `pad03C` | `m_sizeIndex`, `m_line/m_panel`, `m_showNext`, `m_scoreDigits`, `textPool/iconPool`, `title` |
| `m_mount`, `g_camMount*`, `krMount*`; two unread tables | `m_tuning`, `g_camFollow*`, `krFollow*`; `g_unreadEyePts`, `g_unreadAimPts` |
| `krFirstStartTimer`, `SHAKE_SWAY`, `STATE_WATCH`, series `m_event` | `krCrashTimeLimit`, `SHAKE_TREMBLE`, `STATE_WAIT_REPLAY`, `m_firstStage` |
| files `mountcamera`, `watchownstate`, `crashmodestate`, `keytrackstate` | `followcamera`, `outrocamerastate`, `crashmodecamerastate`, `editorcamerastate` |
| files `onlinecrashtour`, `modelstats`, `netsnapshot` | `onlinecompcrash`, `networkcarsetup`, `snapshotbuffer` |

**By hand:** `kMenuState..` names for the four numbers in the online modes; `Start(SHAKE_CRASHBREAKER, SHAKECLOCK_REAL)`; `m_slamCount` is a `char`, `title` and `m_scoreDigits` are `wchar_t`, `m_firstStage` and `g_seriesTable` hold `CSeriesStage *`; the views CCountdownCar and CAwardProgress are gone (CCarEntity, CRaceProgress); comments that excused the old names.

**Left:** `GetRacePositionType` / `positionType` (the original's own name, explained in the header); `kTextLeftEdge` and `krLap..` of buttonprompt.cpp (the name decides the data order; a comment says what they are); `m_guestsReady` / `m_restartOrdered` (another meaning in each mode, documented); CSnapshotBuffer `f60`..`f74` as one CMemStream (seven files; not tried); CChaseState and the other large second views; members without a reader.

**Checks:** whole tree 4254 of 4254 attempted and matched, EA 433 of 433, no ERROR or DRIFT; after it only one comment in gamemode.h changed, three of its users checked again. `datacheck.py --report`: 744 WRONG, 6 ORDER, as before. The PC version builds (one unresolved symbol, `CBuddyClient::GetMessageA`, as in rwp3); it was not run. **No full link.**

**To watch in the full link:** the renamed .bss globals (HUD widgets), the constants `krFollow*` and `krCrashTimeLimit`, and the order of the harness files. `applynames.py` refused `g_pads` and `krCrashTimeLimit` because the names exist elsewhere (harness drivers; onlinecrash.cpp's own constant); forced.

**Reviews:** `build/coord/renamed_reviews.json` has 17 files in which only names differ (compared word by word, `build/rn1/reviews.py`). Two recorded files changed in more: `onlineturncrash.cpp` (`kMenuStateLoading`), `crashmodecamerastate.cpp` (the two enum names); they need a look. `quality_reviews.json` still has the keys `src/race/keytrackstate.cpp` and `crashmodestate.cpp`: remove them when recording. `renamefiles.py` had changed that file's text too; put back, it is as in HEAD.

**The 8 files that waited** have their renames and are ready for a reader: networkcarsetup.cpp (modelstats), cartables.h, trafficwreck.cpp, carview.h, outrocamerastate.cpp (watchownstate), onlinecompcrash.cpp (onlinecrashtour), flowblend.h, camerashake.cpp.

**For the commit:** the moved files (sources, harness, port, matching-notes) are untracked at their new paths. `config/ltcgfull_pad.txt` and `vc70.pdb` are not from this job.

# rn2: the rename wishes of the second review round (rv4, rv5, rv6, rvg, rvh, rvi, rvj)

**Applied:** 38 members and methods, 25 other names, 13 file renames (8 sources, 5 headers). Lists with evidence: `build/rn2/members.csv`, `names.csv`, `locals.csv`, `files.csv`.

| Old | New |
|---|---|
| slot 46 `CanRestart`; page `m_canRestart`; local `notRestartable` | `HasRollingStart`; `m_closesItself`; `standingStart` |
| `RACESTATE_GRID`, `RACESTATE_ROLLING` | `RACESTATE_ROLLING_START`, `RACESTATE_STANDING_START` (values 0 and 1 as before) |
| `CLobbyIface` `IsConnected`, `GetUserId` | `AmIInGame`, `GetGameID` |
| `UpdateReplay`, `m_replay`; `IsTeamCrashTwoPlayer` | `UpdateTally`, `m_tallyView`; `IsSplitScreen` |
| `ResetTarget`, `SetFlagAndReset`; `ClearTarget`; `ResetNetState`; `SetSpeedAlongRoad` | `FreePart`, `ResetAndSkipStep`; `FreeProp`; `SetUpLocalCar`; `SetSpeedAlongVelocity` |
| `m_cornerSpeed`, `m_driftCornerSpeed`, `SCornerEntry::m_speed` | `m_cornerRadius`, `m_driftCornerRadius`, `m_radius` |
| `DistanceToCarSeg`, `..Fwd`, `UpdateRoadDistance`; `m_kind4Allowed/Soft` | `CarAlongShare`, `CarAcrossShare`, `UpdateTargetAcross`; `m_restrictedAllowed/Soft` |
| `m_catchupEndLap`; `angerRate`, `m8EE` | `m_catchupEndShare`; `aggressionGain`, `mayStopCrashing` |
| `SEventKey`, `SEventEntry`: `m_event`, `m_track` | the two swapped, every user checked by the compiler |
| `SCarPick` `car`, `prefix`; `CViewSlot` `m_startTime`, `m_reset`; `idLo`, `idHi` | `carClass`, `carNumber`; `m_lastInputTime`, `m_active`; `randomA`, `randomB` |
| `m_slideBlend`, `m_lastSlideBlend`, `m_hullReady`, `m_04` (blend camera) | `m_driftPushShare`, `m_lastDriftPushShare`, `m_hullKind`, `m_posed` |
| `CurrentEvent`; `ProgressPointsA/B`; `g_slamMessages` | `ComboVictim`; `ProgressTotalPoints/EventPoints`; `g_aftertouchMessages` |
| `g_flashPatterns`, `g_nextFlashPattern`; `g_boostFxA/B` | `g_hornPatterns`, `g_nextHornPattern`; `g_bloomThreshold/Intensity` |
| `g_netClockTick`; `g_modeA/B`; `g_camAimLimit/Step` | `g_looseTrafficRestitution`; `g_onlineCoOpCrash/CompCrash`; `g_camDeadZoneSide/Up` |
| `CScoreShadowView/Caster`, `SetupScoreShadow`; `ClearOnlinePadShort`, `ActiveOnlinePad` | `CCarShadowView/Caster`, `DrawCarShadow`; `ReleaseAcceptButton`, `Player1Pad` |
| files `vehicle/vtcar`, `vehicle/crashprops`, `score/scoreshadow`, `fx/roadboxes` | `collidingbody`, `crashdirector`, `render/carshadow`, `crashramps` |
| files `gamemodes/crashturnsresult`, `camera/players`, `track/gamedata` | `crashpartystart`, `flyaroundcamera`, `championshipchallenge` |
| headers `ai/aidriver.h`, `ai/aicar.h` | `ai/b3aicar.h`, `ai/cargap.h` |

**By hand:** `CSlotPair` is gone: 0x111750 uses `SCrashedTrafficMark` (`noTarget`, was `bA`) through `g_crashActionDirector.marks`. Parameters and locals: `tallyView`, `waitForAccept`, `restitutionBits`, `radius` (corner look-up), `cls` / `number` (PickEventCar). Comments that excused the old names; the finished player's camera "goes round the car" (it stands still ahead on the road: raceslots, roadrage). `config/symbols.csv`: `g_comboRepeatMsg` 0x3A4AEC [10], `g_comboRepeatMsgSlam` 0x3A4AF8 [10], `g_slamMsgOwn` 0x3A4B14 [20] (read in the XBE: the first four are 0), also in `undefdata_hints.csv`. `tools/renamefiles.py` leaves `docs/quality_reviews.json` alone now.

**Left:** `m_unusedCornerSpeed` (only ever 0, never read); `camera/cameratuning`'s block as a struct and `CCamOut`'s unknown members (their meaning is not known); `CLobbyIface` as a partial view, `CChallengeInfo` twice (merging the classes is more than a name); the headers that rv4 to rv6 read only once. Old names stay in history (batches, waves, matching notes).

**Checks:** whole tree 4254 of 4254 attempted and matched, EA 433 of 433, no ERROR or DRIFT, run again after the last edit. `datacheck.py --report`: 743 WRONG, 6 ORDER, as before. The PC version builds (one unresolved symbol, `CBuddyClient::GetMessageA`, as in rn1); it was not run. **No full link.**

**Ready for a reader:** all files of the brief's first list (flowrecord.h, crashcamera, gameobj, onlinecompcrash, onlineturncrash, collidingbody, crashdirector .cpp/.h, localplayercar, rigidbody, propphysics, entitytable, aicarphysics, score, combo .cpp/.h, scorestate.h, racers.h, aiplanner .cpp/.h, b3aidriver .cpp/.h), and boostfx .cpp/.h, carshadow .cpp/.h, crashramps, crashpartystart, eventrecords, eventrequest.h, gameobj.h, flyaroundcamera .cpp/.h, championshipchallenge, b3aicar.h, cargap.h.

**Reviews:** `build/coord/renamed_reviews2.json` has 36 recorded files in which only names (or spacing) differ, compared word by word by `build/rn2/reviews.py`. Changed in more: raceslots.cpp, roadrage.cpp (the camera comment), onlinemode.cpp (one comment reworded). onlineturncrash.cpp's record was already out of date.

**To watch in the full link:** the renamed globals of .data and .bss (`g_looseTrafficRestitution`, `g_nextHornPattern`, `g_camDeadZoneSide/Up`), the tables `g_hornPatterns` and `g_aftertouchMessages` in .rdata, carshadow's new folder and the new order of files in the harness; 0x111750 (the merged record). `applynames.py` needed `--force` because submitranking.cpp has its own typed macros of the names `g_onlineCoOpCrash` / `g_onlineCompCrash`; it compiles and matches.

**For the commit:** the moved files are untracked at their new paths (`git add -A` on src, include, harness, docs). `config/ltcgfull_pad.txt` and `vc70.pdb` are not from this job.

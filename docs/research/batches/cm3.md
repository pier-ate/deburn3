# cm3: comments of the game modes, score, game, assets, HUD, audio and network

Comments only. Read whole: src/ and include/ of gamemodes, score, game, assets, hud, audio and net (in the last three with the functions that dr5 did not cover). About 345 wrong or misleading comments corrected, about 35 explanations added. `commentcheck.py`: 0 files with other code, no address gone. No build or link was run. No file of these folders is left.

## Wrong names (what the thing is)

1. Game modes: `BOOSTDRAIN_*` kinds of car damage; `OnBoostRefilled` makes the car whole; `krVoteTime`, `krShortVoteTime`, `krScoreTime`, `krFinishedScoreTime` start delays; `krLightDamageBoost`/`krHeavyDamageBoost` car health; slot 7 `OnQuit` the event begins; `g_modeNoGoalsB` is CB3OfflineCrashPartyLogic (0x2DBAC); `startTime` in OnlineRoadRage::OnWorldPrepared a time limit; `m_state` of CB3OnlineTurnBasedCrashLogic a memory lock.
2. Set-up: `SetupTeamCrash` Crash Party, `SetupTeamRace` split screen, `SetupTracker` car viewer; `IsTeamEvent` 0x5EB90 any crash event; `SRaceSetupData::flag` traffic on; `id` and `track` of SStageRec swapped; `g_vehicleRegion`, `g_courseVehicles`, vehicledb.h, `FindVehicleSlot` crash events; `g_onlineCrashRulesMode` (0x4D4C28) offline Road Rage.
3. Game: `CB3Game::loading` world loaded; `saverOn`, `g_frameSaverOn`, `g_screenSaverOn` 30 pictures a second; `g_racePaused` waits for the track; `g_noFrontEndReturn` a replay plays; `StopSaveFlow` 0x18810 starts the boot check; `CheckSaveFlow` 0x18AC0 formats; `m_crash*` of statustable.h split screen; `m_numCrashes` road node of the crash.
4. Score: `PlaceByScoreF` by finish time; `m_byRacer` hit a wall (text 0x9D); `COMBOSTEP_HEAD_ON` NUDGE!; `g_milestone*`, `kPlayText5b` crash headlines; `g_scoreAirPoints` fast boosting; `NetFlagSet`'s `flag` a shunt; `SetBreakerMode`/`SoloBreakerKind` multiplier pickups.
5. HUD: `CB3HUDLap` IMPACT TIME prompt; `CrashBreakersLeft` 0x17E030 cars still needed; `CVehicle::m_lastBoost` last explosion of the wreck; `m_flashLead` flashes while last; `m_useSlot` place by takedowns; `g_strikePipLayers` icon textures; `CTimeWidget::m_lowerText` the upper bar.
6. Audio: `m_idle*`/`StartIdle` of CVehicleAudioAI loops while the car is in the air; `UpdateEngine`, `g_engineStep*`, `CEngineSurfaceCurves` road noise; `g_hudHidden`, `human` crashing; `grounded` reverse gear; `m_fadeTime`, Play's `fade` start delay (0x1CC700); `PlayLooped`, `loop` kind of voice; `m_voice` of CSoundParams start offset; `RwSoundStop(sound, 1)` starts; `m_paused` of CMusicPlayer mode 5; `g_musicCueVolume` DJ; `g_pitchCurveSpeed` distances; `CAmbientLoop` sliding wrecks; `CAmbientAudio` scraping; `LoadTrackBank` builds a path; `UpdateParamsC` horn.
7. Network: `m_eventShunted`, `shunted`, `ResetPeerStates` 0x1176F0 our crashbreaker went off; `m_eventCrashBreaker` the pickup that blows up others; `SPeerList`, `CNetMsgPeers` start of an event; `CNetMsgJoin`, `SPeerRec`, `PackPeer` results; `HandleMark`, `HandleStamp`, `HandleModeStamp` confirmations; `FewerThanHalfFlagged` red team; `g_flowCars` wrecks of traffic; `LeaveOnlineSession` 0xFE5F0 lobby server lost; `m_savedDriverKind` driveStage; `m_clockStart` last update.

## Likely mistakes of the original (or our reading)

- Modes: 0x2BE90 has no `break`, so the first player's id fills all eight places and state 12 may not end with three players; 0x29F30 kind 1 returns an unset bool; 0x2BFE0 indexes `m_numCrashes[2]` by racer; 0x2C070, 0x28440, 0x28940 test states never set; 0x29140 leaves the time limit unset for an unknown track.
- Score: 0x1994D0 the sixth takedown reads entry 4 (REVENGE!); 0x1989A0 writes the attacker's own `lastWasShunt`; 0x195CE0 gives both awards to the racer who escaped; 0x157C20 event 89 says "in the USA"; escape labels at 0x3F73D8/0x3F73DC swapped.
- Game: 0x18510 compares the time stamp of slot 0 only; 0x22520 step 1 is never set; 0x1797F0 the eased blur jumps.
- HUD: 0x526C0 sets `rectMin` twice, never `rectMax`; 0x5BD36 and 0x5C24E pass the corner counter; 0x508B0 says only "Finished" when both or neither won.
- Audio: 0x14E7D0 dead second branch, and side a's scale carries over to b; `kHayDrumPayloadSounds` all zero; 0x14DDF0 unset id; 0x142550 always returns false; 0x147800 horns use the car volume, "Car Horn Volume" is not read; 0x151D30/0x151B70 the last racer alone stops the loop; 0x1551E0 no name for kind 2; 0x140D30 level above 4 leaves the pitch unset.
- Network: 0xFCC90 two equal limits; 0xFCE80 looks for told players in the last message, not the winner's; 0x102C00 leaves out `finishReason`; 0xFDE90 reads `list` unset when nothing is pending; 0xFD830 sets `m_lookupTime` to 15, not to now.

## Unclear

- Surface flags 0x2000 and 0x200 (probably tunnel); `m_18`, `m_50`, `m_54` of CBoostFx; the sign test for sideswipe or T-bone in CarsMeeting; HUD layout 12 (no mode asks for it); music mode 6; whether the revving engine in the paused game (0x149730) ever runs.
- Outside my folders: the comment at cheatmenu.cpp:50 and symbols.csv call 0x4D4C28 an online mode.

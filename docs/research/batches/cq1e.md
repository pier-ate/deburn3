# cq1e: comments for readers in ai, world, track, assets, game, gamemodes, score

Done: every .cpp file of the seven folders (97 changed). Left: nothing. `commentcheck.py`: 0 with other code or annotations, 0 addresses gone; comment lines 6413 -> 4611. No builds. The names below come from reading the code only; "?" = less sure.

## Mistakes of the original (code kept)
- AI: 0x16C4B0 second side loop `for (i = m_441; i >= m_441 + 4; ..)` never runs; 0x16FCD0 tests the kind at `m_a[j + channel]` but the space at `m_b[j]`; 0x176290 `hopped` used unset; 0x178310 loops 2 and 3 set flag 1 without looking at the node; 0x178B80 walk result unused; 0x169D70 AbsInt of a comparison.
- Score: 0x192EA0 reads through a null segment when no start key is found; 0x197430 reads car +0x4AC5 through a null car; 0x194A80 `MaxF(1.0f, 1.0f)`.
- World: 0x1797F0 m_04/m_08 step the wrong way and m_08's branch tests m_04; 0x1A20F0 leadProgress/leadLap can stay unset; 0x1A5E30 unknown kind uses unset values; 0x1A6590 tests `i == 11` in a loop to 6; 0x19B890 state 2 looks at car m_16 (already NONE), probably m_18 was meant.
- Game: 0x5CA10 second stop compared with 0.48 again (0x5D1BB), end pair's colour unset on one path (0x5D7B2); 0x5B670 passes 4 instead of `count` to the join fix-up (0x5BD36, 0x5C24E). 0x29F30 kind 1 returns an unset result.

## Names that say the wrong thing (evidence: the function itself)
- CTrafficCar `behind`/`ahead` are swapped: `behind` is the next car further along the path (0x1A03F0, 0x1A0600, 0x19F560).
- `progress.boost` (racer +0x16C4) -> car state, 1 whole, 0 wrecked (0x23C20, 0x23DE0, 0x25CC0); so DrainBoost -> DamageCar, RefillBoost 0x241A0 -> RepairCar, krCrashCost / EBoostDrain -> damage per hit.
- `numHumanRacers` counts all racers still in the race (0x24F10, 0x25CC0) -> numActiveRacers; `laps` in 0x24400 = takedowns?
- Score tunables against the ValueDB labels in 0x190430: g_boostEarnBase = Takedown Boost, g_takedownBoost = Prop Hit Boost, g_takedownPointMul = Prop Hit BP, g_scoreWindow = Maximum Crash Wait Time, g_takedownWindow = Race Car Clear Wait Time, g_aftertouchPoints = Psyche Out BP, g_takedownSlamPoints = Aftertouch Takedown BP, g_score4A1E2C = No Mercy BP, g_shuntBoost/Points = Boost Start, g_comboValues = Grinding, g_score3F73F0/F4 = Rubbing; all g_score3F7xxx can be named there. g_scoreEvtVt.. are category minima. 0x197A20 = prop hit, 0x194A80 = rubbing.
- g_aiRiskScale is krInvMoveTime again; GetCoverValue is a distance, GetFreeSpace a time; UpdateRacerTint / EnvTintUS / EU = sun direction by place; g_laneKeys/g_laneValues = vehicle ids / traffic bodies; CGlowModelRef::Streak `vel` = colour, `racer` = camera; AddDriverToBatch / FindDriverInBatch 0x1A4420/0x1A4490 = add a stream block / find the block of a point; IsShowingReplay 0x17310 = crash mode?

## Names that can be given (old -> new)
- Modes: C_vt_003A9170 = Crash for one player, not the single race (corrected by cq1c: a crash event and no opponents; the race is C_vt_003A9770); C_vt_003A99A8 -> CModeRoadRage (0x25500, 0x25CC0); C_vt_003A9B18 -> CModeRoadRage2P; C_vt_003A9D50 -> CModeEliminator, Func_24F10 -> Eliminate (0x24E30 puts the last one out); C_vt_003A9048 -> CModeBurningLap?; C_vt_003AA240 -> online team Road Rage?; CModeSlots -> takedown showing, SModeSlot Activate/Check/Release/Func_27AD0 -> Start/CanStart/Stop/Update.
- Online modes: Func_2A720 -> UpdateResults, Func_2B3B0/2B4C0 -> place by score, Func_2AC30 -> pick the winner. C_vt_003AAE48 -> CMemoryTable (0x22F60).
- Rules by event id (g_offlineEvents): g_multiRules0/1/2 = race, burning lap, road rage, 3 = crash?; g_teamRules0/1 = race / road rage 2P, 2/3 = crash 2P?
- AI: AIBehaviour_Check169D70 -> IsLinedUp, Check16A620 -> CanMatchSpeed, AimAtTarget -> AimToBlock; CB3AICar Func_1709F0 -> PutBackOnRoad, Func_1714F0 -> PlaceAtSplit, Func_1711B0 -> TrackSplineEntry, Func_1712E0 -> CheckSunkBelowRoad; CAIPlanner m_1f8 = lane-change state, m_212 = drifting, +0x1D4 = m_seg; CRoadSeg::Point 0x174740 -> Direction; g_pickupState[4]/[2]/[6]/[5] = road points, lane steps, their count, segments.
- Score: Func_197F90 -> how two cars meet, Func_198E60 -> RegisterTakedown, Func_1986A0 -> FinishRace, Func_197EA0 -> rear-end hit, Func_197840 -> clear the lap's score.
- World: TrafficUpdate_1A20F0 / TrafficReset_1A1E10 -> CB3TrafficSystem::Update / Release; CModelLight::SetColour -> DrawGlow; CEnvironment::DrawEffect.. -> DrawSky.., 0x1891F0 -> render the sky picture.
- Track: CTournament Slot5/6/7 -> Next/Restart/ScoreRace, the same in CSeries; DrawTrafficDebug2C640 -> DrawRoadDebug.
- Files: assets_001 -> main; assets_002 -> hull; assets_003 -> skin; assets_004/005 -> skeldebug/meshdebug; assets_011 -> events; track_001/002 -> neartrafficdebug/roaddebug; C_vt_003AA0F8 -> tournament; track/gamedata -> series; track_006 -> texdict; gamemodes_001 -> saveflow; gamemodes_r034 -> memorytable; gamemodes_013 -> modeonline; C_vt_003AAE48 -> gamemode.
- Files: world_001/002 -> vehiclefire/firesparks; world_004 -> modellight; world_006 -> texanim; world_007/r503 -> staticworld; world_008/009 -> trafficjunction/trafficaxle; world_013 -> trafficcars; world_r509/r510/r511 -> trafficpath/traffic/roadnetwork; world_r515/r516 -> trafficdraw/roadnode.
- Files: ai_002/003 -> aibehaviour; ai_014 -> aiavoidance; ai_016 -> aiplanner; ai_018 -> score/boostfx; C_vt_003B1204 -> b3aicar; score_004/007/008 -> scorecombo/blobshadows/scoregate; game_002/009 -> input/menuinput; game_010 -> hud/stylisedtext2d; locks -> statustable.

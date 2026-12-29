# rvu: second reader of rv10's 29 files; first reader of corona, hudscore, vehiclesim.h, cameratuning, debugdisplay

**Second reading: 16 HOLDS, 12 FIXED, 1 OPEN** (`build/coord/second_rvu.json`, 28 files). **First reading: 1 recorded** (`reviews_rvu.json`). rv10's code changes in the 29 files (linkParam, dtBits,
left/right, AWARD_ names) are only other spellings. Changed files with code or parameters still match in the harness; no full link was made.

| FIXED | What was wrong, proof |
|---|---|
| vehicle/hullcollision.cpp | axis of SetupPairFromBody: straight back, or the last one again (writers playercarphysics.cpp:172-175, cleared rigidbody.cpp:912) |
| vehicle/networkcarphysics.cpp, traffic/trafficvehicle.cpp | layout only |
| camera/orbitcamera.cpp, .h | 0x1631E0 only lifts, it does not snap to the ground; used only by race/incamerastate.cpp |
| camera/pathcamera.cpp, .h | m_fixed seems never set in play: the started tracks have another mode (introcamerastate.cpp:99; nothing enters requestcamerastate.cpp:39) |
| hud/crashtimer.cpp | the limit shows while this player is not wrecked; "nobody wrecked" only with m_allRacers (hudmanager.cpp:401, :405) |
| camera/regions.cpp | g_goalTypes is an EGoalType, g_goalTargets the number needed |
| camera/screenlayout.cpp, .h | parameter `vehicle` is `crashJunction`; caller 0xDAED0 was missing |
| fx/crashrecorder.cpp | `second` = the axis that led before, not the runner-up (0x17BD36) |

**OPEN: hud/hudsigns.cpp**: mostly CB3HUDComponent, so `hudcomponent.cpp`; nTexts counts nodes: `nNodes`, 0x4A1D38 `g_hudMaxNodes`. The same false "texts" corrected in hudmanager.cpp and hudwidget.h.

## Four mistakes of the original, in the disassembly
- **0x12BEB0 CONFIRMED**: no part of type 4 gives index -1 (0x12C19B); 0x12C1A1 reads wheelState[5], and by chance wheelWear[5] is written. Only a front hit on a deformable model without a bonnet; matters only with six wheels. Whether such a model exists was not looked up.
- **0x17DD20 CONFIRMED**: 1/0*0 = NaN passes the limits. A wreck gets a share of 0.1 before that (0x11214B); it needs a player's car whose id is not in 0x4D2408, in crash battle scoring. Whether that happens is open.
- **0x10B500 CONFIRMED**: 0x10BB41 rotates a world normal again. Only with opposite faces, a push over 0.2 m and an angle over 60 degrees; the push then goes the wrong way.
- **0x159750 CONFIRMED, seems unreachable**: the clip is cleared, but m_fixed is never set (above).

New, only listed: **0x17BBC0**: a close pair of spins and flips gives no crash name, the TURN_ROLL branch is dead, a crash led by flips is never a "Cannonball". **0x186030**: the way of one frame is compared with 12 m/s.
0x57040: gap and takedown message share one buffer, but no mode shows both.

## Renames
| Old | New | Verdict |
|---|---|---|
| CTrafficRoute::m_owner, m_state; CB3TrafficVehicle::m_steerAngle, m_slot | m_leavingVehicle, m_mode; m_steerSin, m_entitySlot | AGREE |
| SCarPartFx::nearestDist; SPartMesh::edges, edgeCount; SCarPartHit::kind | nearestShare; vertexBones, vertCount; framesLeft | AGREE (counts down from 3) |
| 0x12A8B0; 0x12AD10, 0x12ACC0, 0x12AC00, 0x12AC70 | BendCrossPart; BendFrontBumper, BendRear3, BendBoot, BendRear6 | AGREE |
| 0x12A210 SolvePairBend, 0x129FF0 GetPairAngle, 0x12BEB0 | FoldBonnet, **GetBonnetFold**, BendPartsAtHit | better / AGREE; PS2 names first |
| g_partSlotTable, g_partPairTable; 0x39EE90, 0x39F4A0; CTrackEntry a/b/c | g_pointBone, g_boneMirror; g_trackTrailerLoads, g_startFlagAngle; points/distances/nodes | AGREE |
| CBreakerState, g_breakerState 0x739C60, Breaker*; CSlotContact::depth | CB3CrashScore, g_crashScore; strength | AGREE (an impulse) |
| CCrashCar; CSnapshotBuffer f60/f70/f74, end; SRoadDbgNode | **CB3TrafficVehicle itself**; a CMemStream member, cur; CRoadNode | better / AGREE |
| buttonprompt krLap*; aftertouchicon krBoost*, s_boost*; strikeout.*; awards.cpp, awardswidget.h | krImpact*; krAftertouch*; awardmessage.*; takedowns.* | AGREE; names of derived constants decide the memory order: full link |
| rvl: 0x10C550 CrashKindIsLow, SlotKindIsLow; 0x120BA0 InitCrashRecord | IsRacerSlot, **IsRacerSlotInl**; InitTrafficWreck | AGREE |
| rvl: m_steerDist, g_slotValue, krTeamCrashTime, RoadNodeEnd | as rvl.md | not checked |
| mine: corona.*; barwidget.h; CChaseState; 0x39FB50 kPlayText1 | fx/effectsmanager.*; hudscore.h; merge into CB3BehaviourRotate; g_goalGroupTextIds | |
| mine: CDebugDisplay::b12, b13 (0x4A52B2, 0x4A52B3) | looseHitWorldAsBoxes, looseHitEachOtherAsBoxes | playercarphysics.cpp:165, entitytable.cpp:1564 |

## Part 2, read whole but not recorded
- physics/corona.cpp, .h: file name; krFxValue*, SFxPoints a/b, SFxSteamKind m08.., `vel` for a colour; second views of CSlotContact and CEntitySlot. No false comment found.
- hud/hudscore.cpp: krRank* and krGauge* constants named for other things (order-sensitive), barwidget.h. `fresh` is now `hold`: it keeps the bar in the middle. barwidget.h's list of types corrected.
- vehicle/vehiclesim.h: one car in three classes, CGearboxGears a second view of CGearbox. Corrected: tuning by model, not racer; eight thin or false comments.
- camera/cameratuning.*: four subjects in one file, CChaseState. "Flow cars" is the wrecked traffic. debugdisplay.h: b12, b13.

# tv2: do the names say the truth? ai, world, track, race, fx, camera

**Read:** every .cpp of the six folders and the headers that belong to them. Only skimmed: the generated tables (`.inc`), the lists of constants without a reader.

**Checked** (estimates, kept by hand): about 780 claims; about 270 false or saying nothing.

| | comments | locals, parameters | enum | members | globals | functions | constants |
|---|---|---|---|---|---|---|---|
| false or empty | about 95 | about 70 | 6 | 37 | 8 | 25 | 27 |

New since 1e592264c: of the 198 comment lines replaced, 28 (counted against git); of the names only LIES_ON_SIDE_A/B, which said too little. All 97 rows of the csv are older names.

**The worst**
- **Left and right.** Row 0 of a car's or camera's matrix points to the LEFT (up x forward), not to the right. Proved with the track data: side 0 of a lane is its left edge. So `m_lastRight`, `m_firstRight`, `GetRightVector`, `Right0` and `g_camRight` are left; SweepLeftVec was right. `core/matrix.h` now says so.
- `AILaneRight2` / `AILaneRight3` are the lane forwards and BACKWARDS: the roadside camera looks back along the road, its comment said further along it.
- `krRoadEdgeC` is the share of gap and lane speed in CalcFormationSpeedChange, whose comment is corrected.
- `NetSendHeartbreaker` sends the crashbreaker pickup; the heartbreaker sends nothing.
- `krGapAhead` / `krGapBehind` are depths below the road, `krSmallHeight` a ramp's half length, `krCrashFxHoldTime` a fall speed, `g_camScanSpeedA` metres shown in the picture.
- StartFlash and `m_flash..` are the horn; `RandomLane` picks a trailer's load; `FlowsPaused` asks whether the flight over the wrecks is over.
- crashrecorder: a head spin can never be recorded. The game tests "more than 50 and more than 130 degrees" for a cartwheel, in front of it (0x17B528, 0x17B531). Behaviour of the original; probably `< 130` was meant.
- The near-traffic debug drawing: cars within 16 m, not 4, and boxes made larger, not smaller.

**Done in the source:** comments, locals and parameters; `PLAYERFLOW_FLAG_400` / `_2000` are PLAYERFLOW_BLENDING / _AFTERMATH; `LIES_ON_LEFT_SIDE` / `_RIGHT_SIDE`; view numbers, pickup kinds and three render states by name; `pos` and `colour` in environment.cpp were crossed as num5 said; words and steps for entitymgr.cpp.

**Checks:** all functions of the six folders, of traffic and score match in the harness (4254 of 4254 in the merged list). No full link. Renamed locals can move on the stack there (tv3), so they want it.

**`build/names2/tv2.csv`:** 97 rows, all sure: 37 members, 27 constants, 25 functions, 8 globals. krReachRayInvLength is a derived constant: look at its place in memory.

**Unclear, or for others**
- `g_raceState.roadDirection`: "probably" only. vehiclemodel.cpp ResetCarInAILanes: the parameter `pointToPoint` is false (vehicle, not mine).
- src/score/score.cpp and networkplayer.cpp also name row 0 "right"; harmless where only the length counts, not checked there.
- CTagEntry's age goes into DrawTag's `scale`: meant as a time or a size, not settled.
- `pad` members in use without a row: CB3BehaviourAftermath +0x10 (only set to 0) and +0x3C, +0x40 (stretch with cars, metres); a comment says so.
- Not reached: no file.

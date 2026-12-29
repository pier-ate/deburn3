# sa1: second-reader reviews, world, traffic, track, AI and race (round 4)

16 files have a record in `build/coord/reviews_sa1.json`: 10 new (`track/series.h`, `world/eventdata.h`, `trafficsystem.h`; `b3world`, `eventdata`,
`laneexit`, `roadnetwork`, `trafficcars`, `trafficsystem`, `worldstream` .cpp) and the 6 changed files, of which only the changes were read.
`progress.py` for src/world, traffic, track, vehicle, ai, race and fx: 4254 of 4254 and 433 of 433. Not run: the whole tree, `datacheck.py`, the full link.
Unused declarations, doubled includes and unused helpers were removed, so the next full link must confirm these files.

## Read, but not recorded

| File | Needs |
|---|---|
| world/roadnode.cpp, roadnet.h | `m_scripted` is not the world's `m_scripted`; `CLinkEvent::arg`. Comments and parameters are done |
| world/eventmarkers.h | `m_value` |
| world/worldstream.h, entitymgr.cpp | `farParts` / `nearParts` say the opposite of what they hold |
| world/trafficdraw.cpp, trafficnode.h | `CDriverBatch`, "StreamUnit": guessed names; `CPathLanes` is a second view of CTrafficPath |
| world/environment.cpp, environment.h, envlight.h | `CEnvHeader` is a second, mostly unnamed view of CEnvironment: merge |
| ai/aireset.cpp, race/placementmatrix.cpp | only constants in them; named after a function that lies in another file |

## Rename wishes

| Where | Old | New | Why |
|---|---|---|---|
| CRoadNode +0x114 | m_scripted | m_alwaysFree | its free traffic also starts with timed sections; not g_trafficScripted |
| CLinkEvent | arg | paint, trailerPaint, spawnFlags | three meanings by kind (union) |
| SStreamLink | farParts, nearParts | firstRowParts, secondRowParts | farParts are the detailed meshes of near blocks |
| CEventMarkers +0x580, CEventRequest +0x14C | m_value, m_worldEnv | m_trafficSet | which shared set of traffic |
| 0x1A4420, 0x1A4490 | AddStreamUnitToCache, FindStreamUnitAt; CDriverBatch | AddBlockOutline, FindBlockAt; CBlockOutlines | outlines of the stream's blocks |
| CEnvHeader | sunTexA, B, C | sky backdrop, view and cube textures | they are not the sun's |
| 0x41A55C | g_flareGreenLift | g_reflectedSunLift | added to the sun direction's y |
| eventdata.cpp (static) | ClearTimer | ClearLineMarker | clears a CLineMarker |
| entitymgr.cpp | krDebugWall* | krWrongWayWall* | the wall is in the game, not a debug drawing; order of the constants! |
| InduceTrafficVehicleCrash (offlinemodes.h) | zero | not known | it also gets 1 |

Same record twice: CSeriesInfo / CChallengeInfo, CSeriesStage / CChallengeStage, SLightHit / SMeshHit; CSnapshotBuffer f60..f74 is a CMemStream.

## False claims corrected

- `eventmarkers.h` m_medalLimits: seconds in a Burning Lap, not "percent of a time". `trafficnode.h` TrafficCarGap can be negative.
- `worldstream.h`: the ring lies around the player's car, not the camera. `trafficsystem.h`: "flow cars" are cars that were hit.
- `laneexit.cpp`, `entitymgr.cpp`: names of members and files that no longer exist. `vehiclefire.cpp`: two headers "clash" (they do not).

## Possible mistakes of the game (only read in the code, not in original-bugs.md)

| Address | What the code does | Probably meant | What a player would see | Sure |
|---|---|---|---|---|
| 0x19F560 UpdateSpeed | Forgets the car that turned off with 0, which is vehicle 0, not "none" (0xFF) | 0xFF | A car may brake for vehicle 0 for a moment | probably |
| 0x1A33B0 StepRacerSection | Goes round the loop only if the slice is exactly 0 or the last one; else it walks back stretch by stretch | Any slice of the neighbour | Not known; traffic late behind the start line at most | probably |
| 0x19F1C0 Advance | At the very end of a path it can read the entry behind the last point | A test in front | Not known; not shown that the table has no such entry | unsure |

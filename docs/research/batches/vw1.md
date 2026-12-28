# vw1: the AI's private views replaced by the full classes

Files: `src/ai/`, `include/ai/`, `src/vehicle/aicarphysics.cpp`, `src/net/networkplayer.cpp`, their harness drivers.
Checked in the harness only; no full link was made.

## Merged
- Into `CRacer` / `CRaceProgress`: all racer views of aicarphysics, aibehaviour, aiavoidance, aigaps, aiplanner and b3aidriver,
  and `CAIDriver`, `CAIOwner`, `CAIDriverState`. `CAIDriver::IsCarFlag1550` is now `CRacer::HasFullPhysics` (0x171880).
- Into `CAIPlanner`: the road, edge, spline and steer views of aiplanner, aiarbitrator and b3aidriver. It has the path as a real
  member, `m_spline` (`CAISplineBlock`, which took over the functions of `CAIPathState` and `CAIPlannerPath`).
- Into `CTrackData` (camera/trackdata.h): the two descriptions of its checkpoints, `CAIProfileRoad` and `CAISplineTable`.
- Into `CSlotRecord` and `CScoreCombo`: the slot views of aicarphysics, `SLocalSlotView` and `SShuntBlock` of networkplayer.

## Still private, and why
- `CAISteerCar/Racer/Driver` (b3aidriver.cpp, 0x171E30): with the full classes the last two sums change registers. Four forms
  tried: free helpers, a helper for each old member, the operands swapped, the driver through a local.
- `CAISegHolder` for `AILanePoint` (0x175390): the name is part of its `// FUNCTION:` line.
- `char` for `m_wideApex` and `m_takeDrifting`: `AIFindNextCorner`'s FUNCTION line names `char *`.
- `CAIFlowCar` (a traffic car in the flow) and `CNearResult` (a result record) are no copies of a class.
- `SRoadPtPair`, `CRoadEdgePoints` and `CAILaneLink` are three names for a pair of point numbers: not looked at.

## Forms that must stay
- 0x16A3E0 writes `CRoadSeg::Node` out. 0x175B10 and 0x178E10 need the racer as the local (`racer->progress...`), not a pointer to
  its progress or planner.

## Names that were wrong
- The checkpoint's "speed" is the distance from the one before: divided by a time it gives the speed.
- `CarGapAhead` takes racers, not cars; the "velocity" it read is the direction of the road.
- `m_bestChannel` is `m_leftChannel`; the owner's `m_target` is `rubbingSlot`, `m_flash` is `hornOn`; `m_lastHitTime` is
  `slamsTaken.when`, `m_lastHitBy` is `takenDownBy`.
- +0x1550 is `m_fullPhysics` in an AI driver's car and the start of `CPlayerCar::m_input` in a network player's.
- `symbols.csv`'s note on 0x104890 still has old field names.

## Probably mistakes of the original
- `IsLinedUp` takes the absolute value of a comparison's result (0 or 1).
- 0x1724F0 reads the compared player's racer through 0 when there is no local player.
- 0x172FA0 works out how much boost is missing and does not use it. `CSlotRecord`'s hold time is counted, but nothing waits for it.

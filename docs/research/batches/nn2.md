# nn2: names for vehicle, physics, traffic, ai, world, track, race, score, gamemodes, game, profile, assets

List: `build/names2/nn2.csv` (439 rows: 278 members, 149 methods, 7 globals, 5 functions; 306 sure, 133 likely). Checked by script only: each old name occurs in its class or in the tree, each new name is free there. Nothing was applied or compiled. Five rows (three globals, `CInput` +0xB38 and +0xB3B) are also in nn1's list, with the same new names.

**Our own names that were wrong**: `SetRaceResult` starts a crash (PS2 `CB3Score::HandleCrashStart`), `ScoreShuntAward` is the Boost Start award (`HandleBoostStart`), `EitherMet` asks for a revenge (`CheckIfNeedRevenge`), `ScoreMarkMet` marks touching cars, `CRaceProgress::boost` is the state of the car, `startTimer` the time limit, `CAIPlanner::UpdateBrakeDistance` sets `m_roadSpeed` only, `bodyRest` / `body` of the damage structs are the six wheels, `CAIDriverStartView::m_lightTimeOn` is the oncoming-lane timer.

**Wrong types** (not renamed for it):
- `int` that holds a pointer: `CRoadTrack::m_04`, `SSaveBlock` +0, `CLaneEntry` +0, `CTrafficSection` +0, `CB3TrafficVehicle::m_leader`, `CB3AIDriver::m_matchedCar` (a racer).
- `CRacer *` that is a mode number: `CAIDriverStartView::m_attackMode`, the return value of `CSessionSlotObj::Slot14`.
- `SCarWheel::lastRideHeight` / `rideHeight` are floats, not ints. `CModeSlots` +0x46 is a counter, not a bool. `CCarSlotState` +0x1554 is `bool` in one view and `signed char` in another.
- `CTrafficBody::boxMin` / `boxMax` are swapped (`boxMin.z` is the front). This needs an exchange of both names, so it is not in the list.

**Doubtful names, no better one proven**: `krBootStartSpin` (a field of view), `kBurntOut` (a height limit), `AddStreamUnitToCache`, `CGlowModelRef`, `CB3TrafficSystem::m_racerFlag` (holds vehicle indices), `CStageBase::VehicleId` (a crash event id), `CAIPlanner::m_state` (the racer that owns it), `CAIProfileEntry::m_speed` (looks like a length or time), `active` in trafficcars' `SRacerView`, `m_muteAudio` in vehicleaudioai.

**Left unnamed**:
- Fields that are only cleared or set once: `CInput` +0xB80 and +0xB88, `CB3GameData` +0x428, +0x564 and +0x588, `CSaveJob` +0x64 and +0x68, several of `CTrafficBody` and `SCarPartFx`.
- Read, but the meaning is not clear: `CAIPlanner` +0x1F1 (node kind 4), `CPlayerFlowMembers` +0xB90, slot 5 of the car tables, and the globals `g_flag3F7B14`, `g_499E48`, `g_3EAD58`, `g_47A100`.
- surfaces.cpp, rigidbody.cpp and corona.cpp were read only in part; more can be named there.
- `g_kXXXXXX` pool constants were skipped.

**Noticed in the code**:
- aiavoidance.cpp: the loop with `i >= m_carHighChannel + 4` never runs (the comment there says it is the game's own mistake; not checked again).
- One address, two names: `g_race_4D0767` is `m_c47` of the first `CB3PlayerCameraManager`; `g_47A134` and `g_flow47A134` are one global.
- qualitymap.py flags `m_def` and `m_dead` as nameless (they read as hex); both are real names.

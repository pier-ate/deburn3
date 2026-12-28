# rh1: the world object gets its layout, the car's partial views go (vehicle, physics, world, debug, ai, traffic)

**Numbers** (`tools/qualitymap.py`): files with nothing flagged 797 -> 804 of 1,269. b3world.cpp 25 -> 15 lines, entitymgr.cpp 23 -> 23,
localplayercar.cpp 31 -> 27, playercarrumble.cpp 23 -> 17, corona.cpp 7 -> 6; cartags, laneend, vtcar.cpp, worldstream.cpp now 0.
The map does not count `Field<T>(base, offset)` or partial views, which is where most of the work went.

**Done**
- CB3World: `SEntityLayout` (include/debug/entitylayout.h, 0x144390 bytes, size check). b3world.cpp and entitymgr.cpp use its members
  instead of about 250 `Field<T>` accesses. One new ONLY-MATCHING form (`ownWorld` in RenderWorldView).
- localplayercar.cpp, playercarrumble.cpp: 8 views and the racer views replaced by CVehicle and CRacer.
- corona.cpp: about 40 views replaced by SCarBody, SCarDefinition, SCarDamage and CRacer. Of FxRacerEffects only the name of one
  member changed. FxWheelLineSparks needs a local copy of its parameter (ONLY-MATCHING): two loads of a sum swap without it.
- Wrong types of rg2's list: CB3AIDriver::m_matchedCar, CRoadTrack::m_distances (new CRoadDistance), CLaneEntry::percents,
  CTrafficSection::spans (and +0x0C `offsets`), the ride heights of SCarWheel, the AI mode in b3aicar.cpp.
- Named: CTrafficCar +0x24 `flow`, CB3TrafficVehicle +0x168 `m_mass`, CWorldStream +0x18 `m_splitScreen`, SCrashTableInit +0x598
  `m_prepared`, CHitMassCar `m_position`, `SkipUpdate()`, `StopCrashingSlot()`; cartags.cpp uses CViewCamera and CRaceResults.

**Left**
- Types in rh2's folders, not touched: CSfxPlayer::m_gameBank / m_frontEndBank and the first parameter of Play; SSaveBlock::name (a
  `const char *`, profiles.cpp casts it); CKeyObj::m_road (CRoadSeg *; also KeyLookup's `id` and return value, and CFlowRoad in
  crashcamera.cpp); CTimeRacer::m_7c (a pointer to three medal times); SPeerRec / SPeerMsg `time` and `bestLapTime` (floats).
  In mine: SCarPartFx::car (+0x1C) is an int that holds a pointer.
- Members that are only cleared or never read, so without a name: environment.h, CSpawnWeights, CLightLanes +0x08, CLightTiming +0,
  aiavoidance.h +0x480 and +0x48C, CPartDyn +0x188, trafficcar.h +0x12C and +0x13C, CTuningBank +0xAF8, gearbox.h +0x74.
- Func_1A98D0 (slot 5 of the car tables): 1 if the car is outside the streamed sections or its wheels did not collide. Its name also
  stands in symbols.csv and in V5 / `Idle` / V05 of three views; give all of them one name together.
- Globals (g_random478A40, g_rumble41A4xx, g_unread416160 ..): no renames in this task. corona.cpp's effects-manager views stay.
- cameratuning.cpp's CRoadTrackView is CRoadTrack.

**Likely mistakes in names and code**
- CRoadNode::m_times are rates (vehicles per minute), not times: RandomTime divides a minute by them. `m_nextTimes` are times.
- CRaceState::f0c / f10 are the id of the loaded track. SetRacerName's `CB3World *mgr` is a racer; DrawDebugTriBuffer's is the
  wall buffer. `noRacer` in corona.cpp's hit functions means "is a local player"; CFx::m_poolArg is the effects' time.
- SDamageSteam is the exhaust's smoke. The "boost scale" GetDrivingControls sets is `m_crashResistance`.
- harness/world/worldstream.drv.cpp tested stream+0x18 in WorldSectionAt; the game tests m_flush. Corrected.

**Checks**: full `progress.py` 4254 + 433, 83 `DATA?` matches as before, every file compiles (but verify_maths.cpp, as before). The corona commit alone (0d4b50cdf) fails in the harness of trafficcars.cpp and
loses RenderTraffic 0x1A4710 (two stand-ins with an old signature); the commit after it repairs that. **Not checked**: a whole-program link.
FxRacerEffects and FxWheelLineSparks are ties of the load order, so run one before the merge counts as done.

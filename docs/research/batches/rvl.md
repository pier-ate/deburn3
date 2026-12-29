# rvl: second reading of the cars and AI files that waited for names (rv4, rv6)

**5 HOLDS, 11 FIXED, 2 OPEN.** Only comments and two parameter names changed. `commentcheck.py`: the only CODE rows of these files are those two names; `progress.py --no-map` for entitytable and aiplanner: every function matches. No full link.
Evidence: `build/coord/second_rvl.json`.

| Verdict | Files |
|---|---|
| HOLDS | include/vehicle/crashdirector.h; include/ai: cargap.h, aigaps.h; src/camera/flyaroundcamera.cpp; src/track/championshipchallenge.cpp |
| FIXED | src/vehicle: collidingbody, localplayercar, rigidbody, propphysics, aicarphysics; src/ai: aiplanner, b3aidriver; include/ai: aiplanner.h, b3aidriver.h, b3aicar.h; include/camera/flyaroundcamera.h |
| OPEN | src/vehicle: crashdirector.cpp, entitytable.cpp (corrected, but wait for names) |

## What the OPEN files need

- **`CrashKindIsLow`** (0x10C550, crashdirector.cpp:143, declared in physics/carphyscallees.h:10) tests whether a slot is a racer's car; nothing in it is "low". Five uses in entitytable.cpp, with its copy `SlotKindIsLow` (:1537). Proposal: `IsRacerSlot`, `IsRacerSlotInl`.
- **`InitCrashRecord`** (0x120BA0, entitytable.cpp:1905) makes a pool car the copy of a traffic car; an SCrashRecord is something else. Proposal: `InitTrafficWreck`. Also named in trafficwreck.cpp:107, 127.

## Corrections and their proof

- **propphysics.cpp** a prop does not "live for 10 seconds": the only reader of `m_endTime` is DynamisePropBody (entitytable.cpp:1797), which reuses the object that ends first when all 16 are in use.
- **b3aidriver.cpp/.h** the planner is not at driver+0x1A00: it is the first part of the same object (`(CAIPlanner *)this`). The lowest speed is 0 in road rage; 50 mph holds before a *rolling* start (RACESTATE_ROLLING_START), not on the grid.
- **aiplanner.cpp** RoadLaneCheck asks ClearAhead for `to - from` nodes, so `to` itself may be blocked. Parameter `unk` is now `spline`. **aiplanner.h** `m_lane` only ever holds 0 or 0xFF.
- **b3aicar.h** StopCrashing is no restart and Release no reset (b3aicar.cpp:170-188); 0x18C66E is CB3PlayerCar::Update.
- **entitytable.cpp** a crashed traffic car that hits another has no record renewed (:1134): StartTrafficCrashing writes the next free mark and the racer's `holdTime` (crashdirector.cpp, 0x10E580). CrashTrafficBody only marks the car with g_trafficTimedSections. The blast's second kick turns some cars round, not over (kPartAxisX). `shareDamage` is UseCrashBattleScoring, more modes than a crash battle. Parameter `zero` is now `steerInto`.
- **crashdirector.cpp** FlowFastestEntry is in flowrecord.cpp; 17 s is for every split screen (IsSplitScreen, :880); the modes in which a racer keeps his own slot are named; the roll needs a slide after half a second on all wheels, not a slide of half a second.
- **collidingbody.cpp** StopImmediately sets the direction of travel. **rigidbody.cpp** a loose wheel is a sphere only against the world (:355), a box against bodies (InitBoxHull). **localplayercar.cpp** crash on purpose: one kick, at one corner. **aicarphysics.cpp** EnterFullPhysics: PutBackOnRoad looks backwards for a free node, not for another lane. **flyaroundcamera.h** nothing sets m_invertPitch or m_autoOrbit.

## Wishes (explained where they are used)

`CB3AIDriver::m_steerDist` holds seconds -> `m_steerTime`; `g_slotValue` -> the pause between revs; `krTeamCrashTime` -> split screen; `RoadNodeEnd` (aiplanner.cpp:319) gives a node's start.

## False statements left in other files

src/race/crashcamera.cpp:97 "(defined below)": FlowFastestEntry is in flowrecord.cpp (rvk's folder). src/ai/b3aicar.cpp:484: StopImmediately is in collidingbody.cpp. include/game/racers.h:212 `roadLane`: only 0 or 0xFF, no lane number. include/vehicle/looseobjects.h:81: m_endTime does not have to have come. The declarations of 0x111750 in offlinemodes.h:83 and trafficcars.cpp:298, and of AILaneLerp in airoad.h:162, still say `zero` and `unk`.

## New possible mistakes of the original

- 0x114910: no check that one of the 64 wreck places is free; a 65th crashed traffic car would write past the arrays (also `marks[64]` in 0x10E580). Not shown that it can happen.
- 0x115130 (DoCrashBreakerBlast): way 5 repeats way 3, and the ram at the rear (`default`) never comes with g_blastDirs = 6.
- 0x1785C0: the last node asked for is not tested for being blocked; it also reads lane 0xFF of the table before it refuses it (harmless).

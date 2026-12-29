# rvd: a check of 26 readability reviews (rv1)

Read whole, with callers, readers and writers. **9 HOLDS, 13 FIXED, 4 OPEN.** `commentcheck.py`: of my files only the two renamed parameters show as code (carbody.h, carview.h);
`progress.py --no-map` for wreckparts, trafficwreck and carcontrols: all match. No full link.

| Verdict | Files |
|---|---|
| HOLDS | raceposition.cpp, getposition.cpp, applyforce.cpp, vehicleflags.cpp, hulldebugdraw.cpp, trackdebugdraw.cpp, contactstore.h, vehicletuning.cpp, vehicledamage.cpp |
| FIXED | carcontrols.cpp, cartags.cpp, eventmarkers.cpp, b3playercar.cpp, partfit.cpp, impactbody.h, vehiclestats.h, vehicletuning.h, slottables.h, driverkind.h, gearbox.h, poolcar.h, carbody.h |
| OPEN | modelstats.cpp, cartables.h, trafficwreck.cpp, carview.h |

## Corrected, with the proof

| File | Was false or missing | Proof |
|---|---|---|
| poolcar.h | `m_racerSlot` "slot of the racer that hit it": it is the first player of the console that crashed it | entitytable.cpp 939, 1024, 1262 pass `racerPool[0]`'s slot; networkplayer.cpp 1367; reader entitytable.cpp 823 |
| slottables.h | the revs "stay" at their level; range ends at 0x478A30; only odd slots rev | StepRevEase, aicarphysics.cpp 125-149; 359 |
| driverkind.h | 0 "the slot is free": only during set-up, nothing tests it | propphysics.cpp 478/486, rigidbody.cpp 110/117 |
| gearbox.h | manual gears "chosen by the player": nothing found sets `m_manual` | game code has one access to +0x14B8, a read (0x11F084); ClearState leaves it out |
| gearbox.h, trafficwreck.cpp | `Select`: engine speed "in that gear": for the top gear it is that of the gear below | 0x121B80-0x121BA0 |
| trafficwreck.cpp | `pedal` is throttle less brake; only a change UP is faster with boost; a wreck on no loaded section is left alone, not put to rest | playercarphysics.cpp 2183-2188; trafficwreck.cpp `Step`, `PoolCarUpdate` |
| vehicletuning.h | AcquireTuning takes a record "by its slot"; 0x1AABD0 "the race's effect reset" | playercarphysics.cpp 554-580 (by car id); b3world.cpp 711 (DestructWorld) |
| vehiclestats.h | a rule about the callers of `SetDefaults`, which has none | search of src, include; trafficmodels.cpp 1256 |
| eventmarkers.cpp | no mode asks for the checkpoints' markers | GetCheckpointMarkerFlags: 3, 18, 0, 9; none has bit 4 |
| partfit.cpp | Prepare "binds" the object to a car | Reset clears def, model, damage, car (partdamage.cpp, end of 0x12FEE0) |
| b3playercar.cpp | who calls SetCar: only the menus' show cars | four calls, 0xC02C3-0xC0798 |
| impactbody.h | carview.h "has no include guard" | carview.h 4; CMat3 is in core/mat3.h |
| cartags.cpp | a local player's name "always" | case TAGSTYLE_HEALTH shows none |
| carbody.h, carview.h | parameters `value`, `a`, `b`; AddBodyPart "returns the car" | wreckparts.cpp 413, entitytable.cpp 659 (returns the loose object) |
| cartables.h | slot 7 "input applied" | networkcarphysics.cpp 352, localplayercar.cpp 1199: both only set m_collisionOff |

## What the OPEN files need

- **modelstats.cpp**: the correction of the medals is right (eventsummary.cpp 441). Still open: the file name (it holds CB3NetworkCar's steps; `networkracer.cpp`?) and
  `m_fullUpdate` / `m_shortUpdate` in `playercar.h` (rv1: `m_predictUpdate`, `m_timedUpdate`).
- **cartables.h**: `idle` -> `outsideStream`; `applyInput` and `CNetworkCarSlots::ApplyInput` -> `setUpCollisionBools` / `SetUpCollisionBools`, the name `playercar.h` has for slot 7.
- **trafficwreck.cpp, carview.h**: `CopySnapshot` -> `CopyCarDefinition`; in carview.h `m_force[4]` (the fifth) -> `m_pushOut`, as in `carfields.h`.

## New possible mistakes of the original

- 0x121B50: when only the top gear is left, `m_engineSpeed` gets the engine speed of the gear below, which is above the change-up speed.
- 0x18BF70: draws checkpoint markers for a flag that no game mode sets.

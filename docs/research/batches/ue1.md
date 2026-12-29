# ue1: second reading of the entity table

Comments only; `commentcheck.py`: 0 files with other code. Nothing was built. Evidence: `build/coord/second_ue1.json`.

| File | Verdict |
|---|---|
| `src/vehicle/entitytable.cpp` | FIXED, second whole reading after ud2 |

## Corrections and their proof

| Function | Was | Proof |
|---|---|---|
| `ResetEntityTable` | the section is loaded again at 0x1105E4 and 0x110662 | those lie in the loops over the wheel matrices; the loads are at 0x1109E4 and 0x110A51, the second used at 0x110A62 |
| `ResetEntityTable` | "clears the car records" | of the racers' cars only `m_wheelMounts` is cleared; the wrecks, props and parts are set up anew |
| `AddBodyPart` | the car counts the part taken over as gone | the switch has a wheel and a body part, not `LOOSEPART_PAYLOAD` |
| `VehicleTrafficResponse` | a racer's car starts its crash | `StartRaceCarCrashing` returns at once for one that is crashed (crashdirector.cpp:672) |
| `BodyBodyResponse` | the scripted traffic car forbids the crash | all four calls (0x111E4E, 0x1135CF, 0x11377D, 0x11394E) come after `CrashTrafficBody` or never have a driving traffic car, so the type is never `SLOTTYPE_TRAFFIC` |
| `BodyBodyResponse` | the 1.5 s rule for everybody | it is skipped when a rival hits a local player's wreck (the test of the two slot types round it) |
| `InitTrafficWreck` | the traffic car was hit by a racer | also by a loose object, a blast, or as the other half of a rig |
| `InitTrafficWreck`, `CrashTrafficBody` | `racerPoolSlot` not explained beside `racerSlot` | it goes to `CPoolCar::m_racerSlot`; networkplayer.cpp:1368 passes the network player's |
| `DoCrashBreakerBlast` | narrow: "a crashbreaker that the car picked up" | in a crash battle the other player's car blows up (crashpickups.cpp:197) |
| `CrashedHullTest` | a car and a prop | slot a can be a loose object |

Held: the collide tables' rows and columns, the shunt and slam rules, the sides (`m_steerAwaySide`), the blast's dead list of near cars, the sweep, the data that nothing reads (no pointer to it in the image).

## Wishes, for later

- `racerPoolSlot` -> `ownerSlot`, `racerSlot` -> `crashSlot` (`CrashTrafficBody`, `InitTrafficWreck`); ud2's wishes for `SlotIsCar`, `CrashedPairCall` and the like.

## Possible mistake of the original, read in the code only

- `SegmentSegmentDistance` 0x10FCE0 returns 1000 for two segments at right angles, so `VehicleTrafficResponse` lets a car that is not crashed pass for that step when it meets traffic at exactly 90 degrees. The limit is so small (1.5e-5) that it will hardly ever happen. Not in original-bugs.md.

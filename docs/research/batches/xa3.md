# xa3: round 10 in vehicle, ai, world, traffic, physics, fx, race

Of 158 flagged lines 21 are closed, 16 would go with eight proposed member names, 121 stay open. "Nothing touches it" below means: no
instruction of the game's code has that offset on such an object. "In every file" means: counted over the tracks' files of the disc.

## Closed

| Where | What | Proof |
|---|---|---|
| `fx/crashcount.cpp` CrashScoreScale (2) | `ECrashMultiplier` in `fx/fxtypes.h`; `score/score.cpp` and `gamemodes/onlinemode.cpp` use it too | the factors in the branches; SetCrashMultiplier sets the values |
| `race/playerflow.cpp` Tick (2) | `ECamKeyPause`: bits 10 and 11 of a camera key | 1 sets `g_cameraPausedByKey`, 2 clears it |
| `race/crashcamera.cpp` GetRigImpact (4) | `EImpactShot` in `race/flowrecord.h` | the four places in the car's frame, where +x is left (`vehicle/crashdirector.cpp`) |
| `world/trafficdraw.cpp` (2) | `ECarWheel` in `physics/cardamage.h` | `audio/playerengine.cpp`: wheel 0 is the right front one, 1 the left |
| `ai/aiplanner.cpp` StepNode | the parameter is `count`: a number of nodes, not a state | the code |
| `ai/ailane.cpp` GetFwdFrac | A to D are `leftHere`, `rightHere`, `leftNext`, `rightNext` | the lane links: `m_a` is the left edge. a to d stay, they mean something else in each arm |
| `world/texanim.h` CTexAnimOwner | `m_loaded`, `m_relocated` | the same object as CB3StaticTrack |
| Pads (8 lines): `vehicle/carfields.h` wheel +0xA3; `fx/effectsmanager.h` SFxList +0x08; `world/worldstream.h` CStreamPool +0xF4 | `pad` | nothing touches them |
| .. `world/environment.h` +0x18, +0x24 to +0x2C; `world/eventmarkers.h` +0x3E8; `world/eventdata.cpp` CEventIndex +0x00; `ai/b3aidriver.cpp` +0x94 | `pad` | data of the files that nothing reads: 0, 0, 0, 1; 5; 9 and 0x320178; -2, -1, 1 or 2 |

Comment only: the node kinds that the tracks have (`ai/airoad.h`).

## Proposed member names

8 rows in `build/coord/xa3_members.csv`, 16 flagged lines.

| Member | Name | Proof |
|---|---|---|
| `CBoxHull::m_10`, `m_store10` | `m_weights`, `m_weightStore` | the struct is the head of a `CHull`, whose `weights` are there |
| `SHullBlock::m_14` | `flags` | `CHull::flags` |
| `SCornerEntry::m_09` | `m_tightness` | 255 - radius / 20 in all but one corner of the files |
| `CLightTiming::m_00` | `firstRedTime` | loaded as the phase's length together with `LIGHTPHASE_RED` |
| `CB3PlayerCameraStateInGame::m_step` | `m_numPictures` | counts the two pictures |
| `CRigidBodyFields::m_1FC` | `m_friction` (likely) | -0.75 behind the restitution; the game writes friction negative |
| `CVehicle::m_4AC0` | `m_hornHeld` (likely) | cleared while the horn button is up; nothing sets it |

## Open: members

Nothing reads these, unless it is said. Only names from a reader could be right.

| Member | What is known |
|---|---|
| `vehicle/carfields.h` `m_68` 53, `m_BC` 92, `m_20F` 189, `m_1170` 257, `m_1418` 323, `m_1428` 327, `m_1434` 330 | cleared. `m_1170` is two objects of 0x20 bytes; `m_1428` is cleared with the last throttle, brake and steering; `m_1434` is negated at a wall in reverse gear |
| `vehicle/vehiclesim.h` `m_3A70` 32, `m_3A7C` 35, `m_4AC8` 45 | 1.0, 0, 0 |
| `vehicle/hullcollision.cpp` `m_1360`, `m_1364` 319, `m_1380`, `m_1384` 327 | 0, 0, 0, -1 at the start of a test |
| `vehicle/gearbox.h` `m_74` 36, `vehicle/crashdirector.h` `m_0e` 123 | cleared |
| `physics/cardamage.h` `m_188`, `m_18c` 306 | 0 at each hit; 0 at the reset |
| `ai/aiplanner.h` `m_1f2` 105, `m_293` to `m_295` 132 | set to 1, 1, 0, 0. The first two stand like the "allowed" and "soft" flags of the other two kinds of node |
| `ai/aiplanner.h` `m_73c` 149 = `ai/aiavoidance.h` `m_48c` 132; `m_480` 129 | `m_48c` is read: always 20, compared with 50. What it measures is not known. `m_480` is 0 |
| `ai/b3aidriver.h` `m_a16` 42, `ai/aibehaviour.h` `m_28` 62 | false; -1 |
| `fx/fxtypes.h` `m_160` 198, `m_1F0` 220, `m_1F4` 224; `fx/breakerstate.h` `m_08` 26, `m_460` 33 | cleared |
| `fx/effectsmanager.cpp` 459, 467 (`CParticleRing::m_10`) | 1.0; the header is `render/trails.h` |
| `traffic/trafficcar.h` `m_12c` 120, `m_13c` 124; `world/trafficsystem.h` `m_37400`, `m_37404` 181 | 0 at the reset |
| `world/trafficlight.h` `m_08` 148 | a third array with a number per lane: the loader relocates it, and it is 0 in every file |
| `world/eventmarkers.h` `m_588` 233, `race/flowrecord.h` `m_80` 98 | cleared; only copied |
| `race/playerflow.cpp` `m_25` 233, `g_cameraEditor.m_04`, `m_34` 185, 402, 414 | cleared; 1, cleared (`camera/cameratuning.h`) |

## Open: numbers and globals

| Line | What is known |
|---|---|
| `race/playerflow.cpp` 481, `race/editorcamerastate.cpp` 35 | the camera editor's modes 2 and 3, which nothing sets |
| `vehicle/entitytable.cpp` 2319 to 2344 | six kicks taken in turn, two of them the same |
| `vehicle/aicarphysics.cpp` 372 to 384 | five random patterns of revving at the start |
| `world/trafficsystem.cpp` 157, 159 | an index; two `if`s in place of the `switch` differ in the bytes |
| `vehicle/vehiclemodel.cpp` 1183 | a node of kind 7; no track has one |
| `g_3EBDC4`, `g_3EBE58` (`vehicle/entitytable.cpp`), `g_unread416160`, `g_unread416170` (`fx/effectsmanager.cpp`), `g_unread416340`, `g_unread416350` (`world/eventdata.cpp`) | no reader. 416170 and 416350 are 2^23 four times, probably the usual constant for rounding a float; no name proposed |
| `g_45D124` (`world/entitymgr.cpp`) | only cleared, beside `g_skyDomeIndexCount` |

No new mistakes of the original were found.

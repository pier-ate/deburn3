# va4: round 8 in vehicle, fx, world, physics, race, ai, traffic, track

Names for bare numbers and one-letter locals. 32 source files and 20 headers changed; evidence per file in `build/coord/second_va4.json`.

## Enums and their proof

| Enum | Where | Proof |
|---|---|---|
| `ESurfaceType` | `include/vehicle/surfacetypes.h` (new) | the game's own names, `g_surfaceNames` ("eCS_RoadTarmac" ..) |
| `ETrackFilter` | `vehicle/debugdisplay.h` | the game's own names, `g_collisionFilterNames`, and what each mode leaves out |
| `EContactKind`, `EHullKind` | `vehicle/carfields.h` | every place that sets or tests the two members |
| `EDebugCrash` | `vehicle/crashdirector.h` | the switch in `DebugCrashEffect` |
| `EDamageCause` | `physics/cardamage.h` | all callers of `ImpactVehicleDeform` 0x12FA40, and the reset |
| `EParticle`, `EBits`, `IMPACT_CAR_PART` | `fx/effectsmanager.h` | the function that asks for each kind |
| `EJoltType` | `fx/fxtypes.h` | the game's text "jolt type (0=samll,1=large)" |
| `ESkidKind`, `EScrapeFace` | `effectsmanager.cpp` | the grounds that choose the mark; the face each case tests |
| `EPutBack` | `ai/airoad.h` | `RepositionCarInLane` 0x18E3E0, `FindFreeRoadNode` |
| `EHitSteer` | `ai/b3aidriver.h` | `CPlayerCar::GetRacingDrivingControls` |
| `EHornChance` | `ai/aibehaviour.h` | `StartHornSignal` 0x16A830 and its two callers |
| `EPropState` | `world/entitymgr.h` | `ActivateProp` 0x114730 sets 1 and 2, the drawing skips 2 |
| `EGarageLists` | `world/staticworld.h` | `DrawTrackMeshLists` and `RenderFrontEndWorld` |
| `ERivalSet` | `world/eventmarkers.h` | the switch over `EVehicleClass` in `eventdata.cpp` |
| `ENodeSpecial`, `ENodeVehicle` | `world/roadnet.h` | `StartDueCars` 0x1A5910 turns each bit into a traffic type |
| `ELaneSpanKind` | `trafficsystem.cpp` | the test against `m_movingForward` |
| `JUNCTIONKIND_SECOND_ENTRY`, `POOLSTEP_OPEN`, `CAMEVENT_ORBIT`, `CAMEVENT_TALLY` | their classes' headers | the one test or state of each |

Locals and parameters: `AIBehaviour_Steer`, `FlowSegDist`, `CFlowRay::Reach`, `UpdateCrashingTraffic`, `RetireFinishedSlots`, `BodiesTouch`,
`SetInertia`, `DrawModel`, `StartDueCars`. Helpers in `entitytable.cpp` (wish of ud2): `SlotIsCar`, `SlotIsPlain` -> `SlotIsBody`, `SlotIsCar`;
`CrashedHullTest`, `CrashedPairHulls`, `CrashedPairCall` -> `CarPropHullTest`, `CarPropHullsTouch`, `CarPropResponseCall`.

Learned: in 0x17FB10, `(state != DRIVERKIND_LOCAL) + 0x12` must keep the number. With the enum value the function no longer matches.

## What stays a number

- Taken in turn or at random, so there is no meaning: `m_impactShot`, `g_revPattern`, the six kicks of `DoCrashBreakerBlast`.
- Amounts, counts and indices: the 4, 2 and -2 of `CrashScoreScale`, `m_step` in `incamerastate.cpp`, `step` in `aiplanner.cpp`.
- Meaning not known: traffic types 0, 6 and 10, node kind 7, how `LANESPAN_BACKWARD_1` and `_2` differ, particle kind 9.
- `g_cameraEditorMode` 2 and 3: nothing sets them.
- Functions that are only maths or say that their locals must stay (`BoxVsBox`, `GetFwdFrac`, `FillLink`, `SampleLight`, `DoCrashBreakerBlast`,
  `StartExplosionFire`, `RenderTraffic` ..) keep their short names. Others with short names were not worked through for want of time:
  the large functions of `partdamage.cpp` and `effectsmanager.cpp`, `UpdateOutOfRange`, `UpdateHingedPart`, `playercarphysics.cpp`.

## For the rename at the end

| Old | New | Proof |
|---|---|---|
| racer kind 3 | `RACERKIND_GHOST` in `game/racers.h` | `b3world.cpp` calls it "Ghost car"; also `entitytable.cpp`, `case 3` of the slot types |
| `SCarPartFx::hitKind` | `damageCause` | holds an `EDamageCause` |
| `SFxContactRec::m_stamp`, `CB3ChildBody::m_contactStamp` | `m_impulse`, `m_contactImpulse` | ud1 |
| `CStaticWorld::data10`, `pad0E` | `movingInstances`, `numMovingInstances` | ud1 |
| `CCarObject::target`, `wreckOnWall` | `ownerCar`, `wreckOnWorld` | ud2 |
| `racerPoolSlot`, `racerSlot` in `InitTrafficWreck`, `CrashTrafficBody` | `ownerSlot`, `crashSlot` | ue1 |
| `CEnvHeader::f18`, `v30` .. | names by use | ta4; not looked at again |

Numbers in other areas that have a name now: `HORNCHANCE_HALF` in `score/score.cpp` (two calls), `CAMEVENT_TALLY` in `frontend/screens/resulttally.cpp`,
`DAMAGECAUSE_VIEWER` in `app/carviewer.cpp`, `EGarageLists` in `render/viewrender.cpp`, `ESurfaceType` in `camera/cameratuning.cpp` and `audio/`.
Better places, for whoever may edit those headers: `EJoltType` beside `CInput::Jolt` (`menuinput.cpp` has names of its own for it), `ESkidKind` in `render/skids.h`.

## Possible mistake of the original

`FlowKindCallback` (`crashcamera.cpp`): the rays of the crash camera pass through the surface "camera collision only", which by its name
should stop them. Not in `original-bugs.md`. Read in the code only.

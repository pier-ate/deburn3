# rf4: raw offsets of vehicle, physics, traffic, ai, world, track and assets

| `src/` + `include/`, these folders | before | after |
|---|---|---|
| raw offsets (lines, `qualitymap.py`) | 508 | 72 |
| members with an offset for a name | 1252 | 1274 (padding became `m_...` members) |
| names | 349 | 346 |

The accessor macros `CarAt`, `FAT`, `TW_AT`, `TF`, `EnvField` are not in these numbers; most of their uses went too.
Full progress run: 4252 of 4254 game and 433 of 433 EA functions. The two others (0x1E3D0, 0x1CC700, "symbol ambiguous") are the
same at the base commit. `datacheck.py`: no row lost or changed; the new rows are statics of files the first run had not built.

**Views merged**
- `vehicle/carfields.h` is the one layout of a car for `CVehicle` and `CPlayerCar`; `CRaceProgress` has about 40 more fields.
- `CTrafficData` replaces `CTrafficDataEx`; `CTrafficLoadView`, `CJunctionLaneSetFull`, the AI's target-speed and avoid-progress views are gone.
- `CB3TrafficSystem` and `CEnvironment` are complete; the event file (`CEventIndex`, `CEventShared`, `CEventHeader`, `CEnvData`) has types.
- A traffic driver holds an `SCarDefinition` at +0x70, and `CB3TrafficSystem::m_drawPose` is an `SCarDamage`.

**Left**
- partdamage (29): two or more matrices share one computed offset; members change the registers. corona (15): `SFx*` views of the car.
- `CLoadWorld`, `CTrafficWorldView` (= `CB3TrafficSystem`), `CTrackScene`, `CLoadSectionTable`, `CTrafficSections` (= `CTrafficData`): the names are in
  mangled annotations. Also the six `CAIDriver*View` (b3aicar), `CSpeedMatch*`/`CAIDrift*` (b3aidriver), `CAIPathState` and its three twins, `CBind*` (rigidbody).
- `RenderTraffic` needs the macro `DRAW_POSE`: a pointer to the pose is kept in a register. `CAR_AT` in playercarrumble is the same case.
- Other folders still use raw offsets of the racer, the environment and the car that now have members (score, combo, scoreshadow, water, trackmesh, b3world).
- Three copies of `SpawnDebrisPieceInl` and `SuspensionStep`.

**Wrong or doubtful names seen** (fixed unless marked *)
- `CTrafficRacer`: `dir` was the car's velocity and `velocity` a position (now `rangePos`); `CWorldStream::m_light` was the flags of the near blocks.
- `CTrafficBody::boxMin/boxMax`* are swapped. `SCarPartModel::bodyRest`* and `SCarDamage::body`* are the wheels' matrices.
- `partWeight` was the hinge limit, `looseParts` the payload, `m_poolArg` the effects' time, `g_currentTask`* a second name of `g_session`.
- `kBurntOut`* (corona, 1.8) is a height limit; `UpdateBrakeDistance`* sets a speed; `CAIProfileEntry::m_speed`* is a time or a length by its use.
- `CB3TrafficVehicle::m_leader`* is an int that holds a pointer. `CGlowModelRef`* is the traffic system, `CGlowModel`* its `CTrafficData`.
- `AddStreamUnitToCache`* takes a stream block, not a traffic driver. `g_graphicsManager`+0xC* turns the steering round (mirror mode?).

**Possible bugs of the game**: `CollideHingedPartWithWorld` takes hinge kind 0 as the z axis, `UpdateHingedPart` as x. `UpdateTrafficSystem` leaves the
leader's progress unset when no racer's +0x1358 is above 0.

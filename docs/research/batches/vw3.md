# vw3: one class for the car, the racer and the event data in vehicle, audio, world, traffic, race, camera, render

## Merged
- **Car**: `CBodyFieldsAfter` (what a driven car and a traffic wreck share) -> `CCarFieldsAfter` -> `CCarEntity` ->
  `CVehicle`, `CPlayerCar`; `CPoolCar` is the wreck. The second `CPlayerCar` and the variants of `CCarMgr` are gone.
- **Entity bank**: one `CVehicleBank` in `entitytable.cpp` in place of 13 partial descriptions.
- **Event data**: `CEventMarkers` (world/eventmarkers.h) holds every member, `CB3GameData` derives from it and adds only
  functions. Both names stay: they are in the functions' symbols. 9 partial descriptions went.
- **Racer**: `SCarSlotView`, `CAimRacer`, `CResultRacer` and others are `CRacer`; the network cars' slot is `CNetRacerSlot`.
- **Collision**: `CHitCar`, `CHitBoxCar`, `CHitMassCar` are a `CCarEntity` and a `CB3TrafficVehicle`; in `rigidbody.cpp`
  the car that a loose part came from is a `CCarEntity` with its `SCarDamage` and `SCarPartModel`.

## Stays private
- `CSlotCar` (no members), `CHudCar`, `CVehicleBaseView`, `CCrashCar`, `CRoadSegView`, `SFxBurstReq`: in symbols of matched functions.
- Loose car parts and props (`CMgrObj`, `CBindObj`, `CBoxCar`, `CLooseBodyPart`, `CCrashObj`, `CCrashObjView`, `CLooseProp`,
  `CDragView`, `SBlastObj*`): they share only the first 0x220 bytes with a car. Next step: cut `CBodyFieldsAfter` there.
- `CRacerPosSource`: the racer's virtual functions, which `CRacer` does not declare.
- Not looked at: `CAIVoiceView`, `CModelInputView`, `CBoxView`, `SWorldTrackView`, `CLinkRingView`, `CRouteView`,
  `CTrafficWorldView`, `CTrafficBoundsView`, `CCarDamageView`, `CCarView`, `CBodyView`, and render's and race's own views
  (`SSnapView`, `SFlowView`, `SRenderView`, `SBlurView`, `SBlurEffectsView`, `SWaterView`, `SCubeView`, `SEnvFogView`, `CStreak*View`).

## What the bytes ask for
- `world/eventmarkers.h` must not include `core/matrix.h`: 0x5F0A0, 0x5F4A0 and 0x5FD30 (eventrecords.cpp) swap two loads.
  So `CStartPlace` holds four rows, cast to a `CMatrix` in 0x112E70's file: through an accessor 0x112E70 changes.
- `hud/racestate.h` must not be included by `hudwidget.h` (0x5C380).
- `Velocity()` cannot be used in 0x146FA0 and 0x1020A0; `Matrix()` must be used in 0x115130.

## Names that were wrong
- `CCarEntity::m_world` and `m_velocity` were members of the racer (`CarGapAhead`, `CarGapOther` take racers); the "velocity" is the road's direction.
- "m_engineOff" is the gear change flag; "m_hitKerb" is `CWheelRec::m_bump`; `CHitCar::m_directionY` is the traffic car's speed.
- `SetTrafficMassAndSuspension`'s "m_model" is the mass; `CCarLayers`' wheel array began two records early, its "m_swap" is the wheel count.
- Crash director: "m_dirty" = `SCarDamage::pointMask`, "m_mode" = `level`, "m_follow" = `m_crashSteering`; "m_up" in 0x10D490 is the direction of travel.
- The crash camera's "attractors" and the spark effect's `SFxBurstReq` are the crash pickups. The cameras' "+0x11AC boost" is the boost bar's ramp.
- `CMgrObj::m_score` is how long the part has been loose (not renamed).

## Likely mistakes of the original
- 0x115130: the sort compares with entry k itself; its count of near cars stays 0, because the list holds only traffic wrecks.
- Start markers are never drawn: `m_isFinish` is 0 for them, so they get no texture.

# vw4: loose parts and props on a common base, and the views vw3 left

## Merged
- **Rigid bodies**: `CRigidBodyFields` (vehicle/carfields.h) is the first 0x220 bytes of a car, a loose part and a prop. On it stand
  `CLooseBodyPart`, `CCrashObj` and `CCollidingBody` (vehicle/looseobjects.h). About 25 private descriptions went (`CMgrObj`, `CBindObj`,
  `CBoxCar`, `CCrashObjView`, `CLooseProp`, `CDragView`, `SBlastObj*`, `CBoxView`, ...).
- **Render**: `SWaterView` and `SBlurEffectsView` are `CGraphicsManager`; `SCubeView` is that plus the cube probe behind it; the
  `CStreak*View`s are `CStreak`; `SEnvFogView` is `SEnvFog`, a member of `CEnvEntry` and `CEnvironment`.
- **Camera**: `SSnapView` is `CB3ClusterRig`; `SFlowView` is `CB3PlayerCameraManager`, `CFlowSink` its sub-state 15.
- **Traffic**: `CTrafficBoundsView`, `CTrafficBody` are `SCarPartModel`; `CRouteView` is `CTrafficCar`; `CTrafficWorldView` derives from
  `CB3TrafficSystem`; `CSpawnWeights` is `CSpawnEntry`; `CCarSnapshot` is `SCarDefinition`; `CBodyView` is `CInertiaView`.
- **World, vehicle**: `CLinkRingView`, `SWorldTrackView`, `CAIVoiceView`, `CModelInputView` are gone; `SStreamCopy` is `SCrashPropTable`,
  `SStreamIndexView` is `SStreamIndex`.

## Stays private
- `CCarView`, `CCarDamageView`: in the symbols of matched functions (0x112170, 0x12FA40).
- `SRenderView`, `SBlurView`: not copies, but the types of members of `CGraphicsManager`.
- `CTrafficRoute` repeats `CTrafficCar`; its name is in the symbol of `Place`.
- `CB3TrafficSystem` holds its nodes and records as bytes: two classes are called `CRoadNode` (ai/airoad.h, world/roadnet.h).
- Not looked at: corona.cpp's views of `CB3EffectsManager` (`SFxLayer`, `SFxInitView`, ...), `CAILaneView`, `CRoadSegView`.
- Members still named by offset in these folders are mostly only written, so nothing shows what they mean.

## What the bytes ask for
- 0x38D10 needs a reference to the fog member, not to its `CEnvEntry`; 0x2C140 a `CRacer` pointer, not an `SCarDefinition`.
- 0x18C2C0 reads and writes the network buttons through a byte pointer. 0x2EF90 needs two pointers to the same manager.
- 0x15B170 and 0x120EC0 copy some floats as integers.
- 0x110AF0: `CBodySlots` must be reached by a plain cast, without a helper function.
- 0x112E70 is a known tie (config/ties.csv): it depends on the number of symbols before it.

## Names that were wrong
- `m_rsDefault93` is `m_cullMode`; `CMgrObj::m_score` was the time since the part came loose; `CSpawnEntry`'s "eight bytes" are colour percentages.
- Not renamed: `CDistanceTable`, the type of `CRoadNode::NextTable`, is a lane's gap limits (`CLaneLimits`); `SCarPartModel::anchorA` and
  `anchorB` are the greatest and the smallest corner of the car's box; `CTrailState` is no state of a trail.

Checked in the harness only; the final link has not been run.

# ud1: second readings of the effects and the car's damage, and ten changed files

Comments only. Evidence: `build/coord/second_ud1.json`.

| File | Verdict |
|---|---|
| `include/fx/effectsmanager.h`, `src/fx/effectsmanager.cpp`, `include/fx/fxtypes.h` | FIXED |
| `include/physics/partfx.h`, `src/physics/partdamage.cpp` | FIXED |
| `include/world/staticworld.h`, `include/world/texanim.h` | FIXED |
| `src/physics/partfit.cpp`, `include/vehicle/entitycontacts.h`, `include/audio/trackaudio.h`, `include/audio/carscrape.h`, `src/audio/dspfilter.cpp`, `src/audio/vehiclesoundset.cpp`, `include/world/envlight.h`, `include/rw/rwcore.h`, `src/renderware/audio/xbox/rwawmasource.c` | HOLDS |

No file is OPEN.

## Corrected, with the proof

- **The contact table** (`fxtypes.h`): `SFxContactRec::m_stamp` is no stamp but how hard the hit was, a float. The records begin at 0x731FA0 (`g_fxCollidingPairs`, effectsmanager.cpp), the view 0x20 further on, at `CCollidingPair::m_impulse`. The same idea corrected in `include/race/flowrecord.h` and `src/race/flowrecord.cpp` (ApplyContacts).
- `effectsmanager.cpp`: the flag at `g_graphicsManager`+0x64 is `m_coronaPassOn` (graphicsmgr.h:107); `EPickupKind` is in eventmarkers.h:43; the exhausts follow two bones, not two parts; what the first four vectors of the data are.
- `effectsmanager.h`: `vel` is no colour any more; Update sets `m_time`; a local player's three places share one byte of `m_smokeCarry`.
- `partdamage.cpp`: `krPartWearHigh`, `krPartWearLow`, `krPartWornShare` are limits of the whole car's wear by weight class (AddWear, UpdateWearLevel), not of undamaged and damaged parts.
- `partfx.h`: the old name nearestPartA/B; the bytes per vertex are `CSkinWeight` (assets/skin.h).
- `staticworld.h`: `data10` is known: `CTexAnimSet::active`, its count in `pad0E` (statictrack.cpp, `LOADSTEP_READY`; texanim.cpp:48). `kindOfProp` is no index in `propKinds` but, by the type of prop, what it is made of: CopyWorldStreamIndex (vehiclemodel.cpp:462) copies it to `g_propKinds`, which PropKind (effectsmanager.cpp) reads as an `EPropSound`.
- `texanim.h`: `CTexAnimOwner::m_00` is `m_loaded` and `m_relocated` of `CB3StaticTrack`.

## Name wishes

- `SFxContactRec::m_stamp`, `CB3ChildBody::m_contactStamp` -> `m_impulse`, `m_contactImpulse`.
- `CStaticWorld::data10`, `pad0E` -> `movingInstances`, `numMovingInstances`.
- `krPartWearHigh/Low`, `krPartWornHigh/Low/Share`: `krCarWear..`; two of them say in the file that their names decide their addresses.
- `effectsmanager.cpp` Render: `g_graphicsManager.m_coronaPassOn` for the +0x64.

## Possible mistakes of the original, not in original-bugs.md (read in the code only)

- 0x17FB10 FxWreckedCarSmoke and 0x18AF90 UpdateSparks give SpawnSmokeAlongLine the present place as the start and the last frame's as the end, so the puffs' birth times run against their places. FxLoosePartSmoke, FxWheelEffect and FxBurntCarSmoke have the right order.
- 0x1820D0 FxSpawnSteam and 0x182920 FxSpawnImpact test `n > n0` after `n--`: one particle too few goes to the second ring. FxSpawnGlass (0x1824C0) has `n >= n0`.
- 0x17FB10: the three puffs of a local player's car share one carried fraction.
- 0x12ACC0 BendRear3 passes the strength, not the loudness, to the sound (0x12ACEC); its siblings pass the loudness. BendPartsAtHit's copies of it do the same.
- 0x130C80 GetHullPoints tests the upper point of the -x side once with the direction of the +x edge.

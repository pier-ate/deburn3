# wa2: round 9 in the car physics

Names for one-letter locals and parameters, and a comment before the blocks that had none, in six files. `qualitymap.py --show` lists no function with
short names in them any more. Checked: the code of each file differs from the last commit in identifiers only (compared token by token), and
`progress.py` says 4254 of 4254, EA 433 of 433. No full link. Evidence: `build/coord/second_wa2.json`.

## Done

| File | Functions |
|---|---|
| `src/physics/partdamage.cpp` | `ClampToBounds`, `AddScaled`, `EdgeDots`, `HitEdgeDots`, `MeshClosest` |
| `src/physics/partdebugdraw.cpp` | `DrawSideMark`, `DrawOverlay` |
| `src/vehicle/playercarphysics.cpp` | `CollideWheels`, `SuspensionStep`, `DoDrivingWorldCollision`, `GetDrivingControls`, `CPlayerCar_TyreBicycle`, `ApplyDrivingForces`; `c` -> `car` and `D` -> `fx` in the whole file |
| `src/vehicle/aicarphysics.cpp` | `GetRacingDrivingControls`, `BackOutOfTrouble`, `NearestRacer`, `FollowNearest`; `c` -> `car` |
| `src/vehicle/rigidbody.cpp` | `IsSeparatingAxis`, `BoxVsBox`, `SatTest`, `IntegrateStep`, `InitBoxHull` |
| `src/vehicle/localplayercar.cpp` | `PackQuat`, `GetCrashingDrivingControls` |

`CPlayerCar_TyreBicycle`, `ApplyDrivingForces` and `CarGatherContacts` have the car twice, as the parameter and as a local. Which of the two a line uses is
kept as it was: the parameter is `carArg` now, the local `car`.

## Left, and why

- Usual letters and those of a formula: `t u v` of the triangle test, `r` and `rt` (a rotation and its transpose), `k` in `PackQuat` (the ring that its
  comment explains), `n` for a normal.
- Functions with fewer than five short names, such as `BodyContactStep` and `CrashStep`, got only the new name for the car.
- `lat` in `ApplyDrivingForces` is first the sideways slip and then the force; a comment says so.

## For the rename at the end

Declarations in headers whose parameters still have letters (no effect on the code): `include/physics/partfx.h` `EdgeDots`, `MeshClosest`;
`include/vehicle/vehiclesim.h` `IsSeparatingAxis`, `BoxVsBox`, `BodiesTouch`. The definitions have the names.

## Possible mistakes of the original

None that is new. The ones met again are all in `original-bugs.md`: 0x109560, 0x11D460, 0x122D00, 0x130C80.

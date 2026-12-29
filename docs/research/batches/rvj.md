# rvj: second reading of rv4's 11 files (2026-12-29)

| file | verdict | |
|---|---|---|
| playercarphysics.cpp, looseobjects.h | HOLDS | |
| carbody.cpp, wreckparts.cpp, carstate.h | FIXED | |
| localplayercar.cpp | OPEN | `ResetNetState` (0x117730) -> `SetUpLocalCar` |
| rigidbody.cpp | OPEN | `ResetTarget` (0x106EF0) frees a loose part: `FreePart`; `SetFlagAndReset` (slot 3) does not say what for: it skips the next step |
| propphysics.cpp | OPEN | `ClearTarget` (0x11A470) frees a prop: `FreeProp`; there is no target |
| vtcar.cpp | OPEN | only the file name: `collidingbody` |
| crashprops.cpp, crashprops.h | OPEN | only the file name: `crashdirector` |

The seven .cpp files that I changed match in the harness (15, 13, 23, 15, 6, 8, 21 functions). No full link was made.

## Corrected (the comment said something else than the code)
- carbody.cpp:750 the lever is above the wheel's contact point only for the sideways force, else above the car's origin (wreckparts.cpp, UpdateCrashSteering). Line 581: a lost space.
- wreckparts.cpp:292 ApplyRamp's ramp has not the shape of the car that was hit: its height, but its whole width as half width and length (crashprops.cpp:621-631, 790-804).
- carstate.h:78 +0x1014 is `level` .. `payloadDropped`, not "mode, flags, dirty"; line 4: some members do have names.
- rigidbody.cpp:273 a wheel does not "roll on" and the spin is 2.5 times a sum; 944: gravity acts at m_comHeight, nothing "hangs".
- vtcar.cpp:42 two of the six constants have a known reader; 219: a full list stays shut until the next gathering, not for the frame (cleared at vtcar.cpp, BeginSurfaceProbe, and playercarphysics.cpp:506).
- crashprops.h:1 (what the header holds) and :78, crashprops.cpp:913: holdTime lengthens a crash only up to two seconds and not in the crash modes (UpdateCrashDirector). crashprops.cpp:459: in its last step the traffic car steers away.
- localplayercar.cpp:605 the resistance of 0.5 was missing; propphysics.cpp:2 LookAt was missing.
- Repeated elsewhere: carfields.h:316 slide blend, all four wheels (playercarphysics.cpp, ApplyDrivingForces); vehiclesim.h:70 pitch of the sounds, not "music"; world/eventdata.h:32 ApplyCrashRamp is in wreckparts.cpp.

## Removed code: confirmed
At HEAD the helpers (SinSeries, WheelSinPoly, SteerSin, ImpactVehicleDeformInl, g_dentScaleA/B) were used only by each file's SuspensionStep, and that by nothing in its file. MvpSet4, MvpSinPoly, MvpTransformFull and CZero4 had no user. The three SuspensionStep bodies, comments left out, are 226 equal lines; the one that is left (playercarphysics.cpp:1502) only has PART_ names for 2 and 3. No comment still speaks of a copy.

## rv4's claims
| claim | | proof |
|---|---|---|
| 0x109560 | CONFIRMED | 0x1098F8 normalises, 0x109903-0x109923 then multiplies by 1/sqrt(old len2)*100; the momentum only by 0.95 |
| 0x11A490 | CONFIRMED | 0x11A5C7 sets +0x200 to 0x5A3AA0; no store puts it back before the return |
| 0x10CD10 | CONFIRMED | 0x10CE8E takes the root of the sideways speed, 0x10D08F compares it with 15: 225 m/s |
| 0x117870 | WRONG as worded | the kerb jolt is type 0 and only passes its time (0.15, 0x117ABD). The jolt of a boost start swaps: amount 0x3C841C (0.6, "time"), time 0x3C8418 (0.8, "amount") at 0x117BA5. The comments in localplayercar.cpp are right |
| g_netClockTick | CONFIRMED | one reader, entitytable.cpp:1046, as `stamp` in (1 + e) of ContactImpulseBox (vtcar.cpp:212); value 0, nothing in the source writes it |
| ResetNetState | CONFIRMED | 0x117730-0x1177A6 sets up the body, wheels, driver kind, walls and aftertouch; its one caller is ResetVehicleBank (0x110295) |

## New possible mistakes of the original (kept, both in 0x106F20)
- A wheel that comes off gets speed / inertia as a torque instead of as momentum: 1/60 of it is left, so it hardly spins.
- A piece of load takes the swing of the hinged part with the same number; from the seventh piece on it reads behind m_partBodies[6]. Whether a load has that many pieces is not checked.

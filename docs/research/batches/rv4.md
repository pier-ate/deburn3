# rv4: readability review of vehicle, physics, traffic (2026-12-29)

11 files recorded (`build/coord/reviews_rv4.json`): playercarphysics, localplayercar, crashprops, rigidbody, vtcar, propphysics,
carbody, wreckparts (.cpp); crashprops, looseobjects, carstate (.h). Every function of these files still matches in the harness.

**To prove by the next full link:** a second copy of the suspension step that nothing called is gone from localplayercar.cpp and
propphysics.cpp (about 380 lines each), smaller unused helpers and duplicate declarations from playercarphysics, carbody, wreckparts,
entitytable and vtcar. In entitytable.cpp `CCrashPairType6` became `CBodySlots`.

## Read, not recorded
- entitytable.cpp (36/36): corrected, but waits for the names of `g_netClockTick` and `CSlotPair`. `gamemodes/carparts.h` must not be
  included there: 0x112E70 changes.
- aicarphysics.cpp (19/19): corrected, waits for `SetSpeedAlongRoad`.
- entitytable.h, entitycontacts.h, vehiclebank.h, playercar.h, vtcar.h, snapshotbuffer.h/.cpp, modelbase, networkcar: read once, not checked.
- Not read: corona, partdamage, vehiclemodel, trafficvehicle, hullcollision, debugdisplay, networkcarphysics and the rest of rv1's list.

## Wishes for names
| address | old | new | why |
|---|---|---|---|
| 0x4A1D9C | g_netClockTick | g_looseTrafficRestitution | float 0 passed as the restitution of 0x10A490 |
| 0x4D4FFC / 0x4D5070 | g_modeA / g_modeB | g_onlineCoOpCrash / g_onlineCompCrash | what they are |
| 0x64AF64 | CSlotPair m_racer, m_5, m_6 | target, thrown, bA | SCrashedTrafficMark seen from +4 on |
| 0x105AA0 | SetSpeedAlongRoad | SetSpeedAlongVelocity | it follows the velocity |
| 0x117730 | ResetNetState | SetUpLocalCar | nothing of the network in it |
| - | m_slideBlend, m_hullReady | m_driftPushShare, m_hullKind | values 0..1, and 0/1/2 |
| - | CRaceProgress::m8EE | mayStopCrashing | its readers |
| files | vtcar, crashprops | collidingbody, crashdirector | what is in them |

## False claims corrected
Spin limited to 100 rad/s; prop list of 8 triangles; "which car crashed it" (it is the car the traffic steers into); the ramp at the
other car's front; `CPartState` in crashprops.h (does not exist); hitKind without 2; carstate.h's guesses; m_slideBlend's ends; ramKick
as a place; "music" slowed (all sounds); starting grid (it is a rolling start). Not mine: `world/eventdata.h` line 32 puts
ApplyCrashRamp in carbody.cpp, it is in wreckparts.cpp.

## Possible mistakes of the original (kept)
- 0x109560 Integrate: above 100 rad/s the spin is divided by its length twice, the body all but stops turning for that step.
- 0x11A490 loose props: m_contacts stays on the shared list, so kept triangles are those of the last other body.
- 0x10A490: a traffic car's inertia is made from the other body's box and matrix. 0x10DAC0/0x10DD20: ramp at half a width, not length.
- 0x10CD10: the roll needs 225 m/s sideways (limit on a square root), never comes.
- 0x122D00: room for ramps tested once, up to 0x63 triangles in 0x60; 0x123FD0: landing impulses of six wheels given to four.
- 0x11D460: yaw limit jumps above 110 mph; 0x125490: ramp normals from the first triangle; 0x107950: first corner left out.
- 0x104E20: pause between revs has no effect; 0x105FC0: first compare reads an unset value; 0x115130: near list never filled.
- 0x117F90: last corner-crash button never works; 0x117870: kerb jolt swaps time and strength; 0x184BE0: kick read as a place.

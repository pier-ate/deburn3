# rvc: a check of 18 recorded readability reviews (rv1, rv2, rv3)

Read whole, with the callers and readers that the evidence names; no source changed, nothing built. **11 HOLDS, 4 SMALL, 3 FAILS.**

| File | Verdict | Checked against |
|---|---|---|
| src/vehicle/contactimpulse.cpp | HOLDS | formula and signs, rigidbody.cpp 0x106720, the three call sites |
| src/vehicle/vehicleflags.cpp | **FAILS** | every access to +0x1352 in the game |
| src/vehicle/modelstats.cpp | **FAILS** | eventsummary.cpp, playercar.h, vehicleaudiomgr.h |
| include/vehicle/contactstore.h | SMALL | vtcar.cpp, carbody.cpp, playercarphysics.cpp, propphysics.cpp |
| include/vehicle/raceposition.h; include/vehicle/carcontrols.h | both HOLDS | raceposition.cpp, DrawTagSprite, DrawRacePositions; carcontrols.cpp, localplayercar.cpp 916 and 1077 |
| src/race/keytrackstate.cpp | SMALL | both accesses to 0x47A100 only read; playerflow.cpp |
| src/gamemodes/eliminator.cpp; src/score/scoregate.cpp | both HOLDS | ClearCrashingBodies, FireAirRamWithDirection, scorestate.h; the three callers in score.cpp |
| src/race/rollingstartcamerastate.cpp | **FAILS** | camera/carviewcamera.cpp 105-150 |
| src/race/replaycamerastate.cpp; src/race/waitcamerastate.cpp | both HOLDS | shot length recomputed: 3 s up to 25 m/s, 50 / v + 1 above; order of Prepare, StartReplay, PrepareWorld, PreparePlayerCamera |
| include/hud/crashbreakerwidget.h | SMALL | crashstyle.cpp, crashcount.cpp, hudmanager.cpp |
| src/hud/timer.cpp | HOLDS | both Init calls, hudwidget.h anchors |
| include/ai/aituning.h | HOLDS | all 73 members, offsets, groups and keys compared by script with aituning.cpp |
| src/camera/camerashake.cpp | SMALL | wave table read from the game, all callers of Start |
| src/camera/placedcamera.cpp; include/hud/lapwidget.h | both HOLDS | placement.h/.cpp, placedcamera.h; laptimer.cpp |

## FAILS

- **vehicleflags.cpp:19** "also true if the wheels found no ground" is false. The flag +0x1352 has three writers in the game, 0x122672 (constructor), 0x123FA0 and
  0x123FB3 (the two ends of CollideWheels), and all store 1, whether or not a wheel touched the ground (that is `m_onGround` of each wheel). I found no store of 0, so the second
  test seems never to matter. Right text: "also true before the car's wheels have been collided with the world; the flag is set from the constructor on". The
  evidence offers this line as an addition. The same words are in entitymgr.h:22.
- **modelstats.cpp**: the file's name misleads: it holds nothing about models or statistics, but the medal money and CB3NetworkCar's Prepare, Update, Release and PrepareSound.
  Line 76 calls the three amounts `a, b, c`, and line 74 says only "reverse order"; which is gold is never said (eventsummary.cpp 115 and 441: a = bronze, b = silver,
  c = gold). Line 88 uses `m_fullUpdate` / `m_shortUpdate`, which rv1 itself lists as misleading and for which it left playercar.h unrecorded. The evidence for the order is true.
- **rollingstartcamerastate.cpp:147-148** "picks a random place on the car (0-11) for the three start cameras (the same for all three)" is false. Only the number of the
  set is the same: the cameras read `g_camEyePts[m_point][0]`, `[1]` and `[2]`, for set 0 (-2,1,4), (2,1,3), (-2,2,3), so each has its own place, metres away from the car. At one
  place there would be nothing to glide between. Right text: "picks one of 12 sets of places round the car; each of the three cameras has its own place in the
  set". Line 44 "12 places" should be "12 sets"; playerflow.h:227 has the same slip.

## SMALL

- **contactstore.h:1 and 9**: not only cars and not only the track. Loose props and parts use the list too (propphysics.cpp 480 and 621, rigidbody.cpp 113 and 346), and
  CarGatherContacts adds ramp faces (0x26) and walls (0x21). Right: "every body's m_contacts"; "the triangles of the track, ramps and walls near the body being moved".
- **keytrackstate.cpp:24** "nothing leads out of it": no event does, but playerflow.cpp 574 puts any state to CAMSTATE_INACTIVE when the cameras are released. Also worth
  saying: no sender of CAMEVENT_EDITOR was found, so the state seems never to be entered.
- **crashbreakerwidget.h:41-42** `m_size` and `m_centre` are the number's only while it counts. At 0, crashstyle.cpp 132-133 stores the root's size and position there,
  and that position is not a centre. Right: "at 0 the whole widget's size and position".
- **camerashake.cpp:1** "most of which die away": four of the eight waves do (0, 1, 6, 7). Waves 3 to 5 have no duration, and wave 2 has decay power 0, so it keeps its strength
  and stops. Line 63 "its longest wave": a picture has only this one wave.

## The four claims about the original

| Claim | Result | Proof |
|---|---|---|
| 0x2BE90, the first player fills the list | **CONFIRMED** | after `mov [eax], edi` (0x2BEAB) the loop goes on, so the first id goes into all 8 places and no later id finds a -1. The owner (onlineturncrash.cpp 263-295) then never finds another player who is still there. "Confirms" is the delivery receipt of the message (sessionslots.cpp 90), not a button. Not seen in play |
| 0x2426C, counts[14] not reset | **CONFIRMED** | 0x24270-0x242C0 clear 0x44D634 to 0x44D668, 14 values; counts[14] is 0x44D66C, whose only direct references are 0x1B96E (count) and 0x1D40C (compare). The function is 0x241E0; 0x2426C is inside an instruction |
| 0x121B50, wheel radius as engine speed | **CONFIRMED** | with m_count <= 1, 0x121BA9 loads [esp+8] after one push, the same argument that 0x121B63 divides by, and stores it at +0x54. It is stored, not returned: the function returns the gear, 1 |
| 0x5A920, final 0 one behind | **CONFIRMED** | the test at 0x5A9F9 allows a code at size-2, which fills size-2 and size-1; the next test (0x5AA2C) leaves the loop and 0x5AA48 writes the 0 at [size] |

## What kind of mistake the reviewers make

They follow a value to its reader but not its writers (the wheel flag), stop one step early (the table's second index, the waves' decay power), compare a header with the
usual case only (not the count at 0, not the props), and let known bad names and a file's own name pass. The code they cite was there; the errors are in the sentences drawn from it.

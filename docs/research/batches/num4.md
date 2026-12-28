# num4: names for numbers and locals in the cars, the traffic, the AI, the world, the effects and the race cameras

**Files:** 53 `.cpp` files in `src/{physics,vehicle,traffic,ai,world,track,fx,race}` and their headers. `qualitymap.py --show` finds 94
bare numbers in them now; about 530 before, counted with a similar search. Its "short names" rows are down to 85 functions.
The two files graded worst, `partdamage.cpp` and `aiavoidance.cpp`, came first: new locals and steps nearly throughout, as in
`aiplanner.cpp`. New locals also in `roadnode`, `trafficcars`, `trafficjunction`, `entitytable`, `raceposition`, `wreckparts`.

**New shared lists** (only added):
- `vehicle/entitytable.h` `SLOTTYPE_`; `vehicle/raceposition.h` `TAGSTYLE_`; `vehicle/carfields.h` `POWERSLIDE_`; `carentity.h` `PLAYERPLACE_`;
- `ai/airoad.h` `NODEKIND_`; `game/racers.h` `DRIVESTAGE_`, AI modes; `traffic/trafficcar.h` `TRAFFICFLAG_`, `HORN_`, `BLINK_`;
- `race/playerflow.h` `CAMEVENT_`, `CAMVIEW_`, `CAMTRACK_`; `world/trafficlight.h` `TRAFFICCAR_`; `world/eventmarkers.h` `RAMP_`;
- `fx/fxtypes.h` `CRASHREC_`, `CRASHNAME_` (after the game's texts), `LIES_`, `TURN_`; members of `CFxRecord` have names.

**Stays a number, because nothing proves the name or the bytes need it:**
- surface numbers (`corona`, `playercarphysics`, `debugdisplay`), spark kinds, wheel mode 5, the pad's rumble types 0 and 1,
  `DebugCrashEffect` 1 to 6, crash prop state 2, `g_cameraEditorMode` 2 and 3, series kind 2, box faces 0 to 5;
- `(bool) + 4` in aiarbitrator's `UpdateAttack`: with the enumerator the function no longer matches. `(bool) + 1` in worldstream alike;
- maths names (a, b, p, q) in `BoxVsBox`, `ContactImpulse`, `PackQuat`, `SuspensionStep` (macros), spline and segment functions.

**Not finished:** short names in most of `corona.cpp` (21 functions; only its numbers are done), `entitymgr.cpp`, `trafficvehicle.cpp`,
`playercarphysics.cpp`; no new steps in their long functions. About 50 changed lines are longer than 132 characters.

**What I would do, but not in this round:** one type for the car in `corona.cpp` (`SCarBody`, `CCollidingBody`, `CPlayerCar` are the same object).

**Checks:** `progress.py --no-map --jobs 2`: 4253 of 4253 attempted match, EA 433 of 433, no ERROR or DRIFT. The one function missing of
4254 is `0x6FDA0` (`CB3AutoSavePage::Update`, `src/frontend/screens/autosave.cpp`, changed by num2): the harness does not find its
symbol; I did not look for the cause. Four files got small edits after that run and match alone. No full link, no `datacheck.py`.

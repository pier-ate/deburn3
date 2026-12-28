# tp1: wrong types, raw offsets and names left in vehicle, physics, world, debug, render, fx, audio, ai, race

Lines flagged by `tools/qualitymap.py` in my folders of `src/` and `include/`:

| | lines | file name | names | members | raw offsets | work notes |
| --- | --- | --- | --- | --- | --- | --- |
| before | 637 | 8 | 166 | 333 | 110 | 24 |
| after | 531 | 8 | 157 | 310 | 36 | 22 |

**Done**
- physics/partdamage.cpp: no raw offsets; about 19 view structs of partfx.h are gone (cardamage.h's types instead).
- debug/entitymgr.cpp: `SBlurView::bloom` / `blur` / `fogEnd`, one `SBlurTune` and one `SBlurParams` (render/radialblur.h), `SStreamBlock::bounds`.
- propphysics, rigidbody: a prop's contact list and hull have their arrays as members. `CBoxCar`'s "mass" at +0x10 is the inverse inertia about x.
- CSfxPlayer's banks and `Play`'s first parameter are `void *` (they were int, "channel"); the harness stand-ins too.
- `Func_1A98D0` = `IsCarOutsideStream`, `CGlowModelRef::Streak` = `CB3TrafficSystem::Streak`, `SpawnDamageSteam` = `SpawnExhaustSmoke` (it uses the exhaust
  points). Members: `m_ringsLoaded`, `m_flows`, `m_matchedRacer`, `CB3EffectsManager::m_time`, `m_ambient`, `m_listTextures`, `m_loadTime`, `lastTimeLeft`,
  `CRoadNode::m_slice`, `m_crossingSide` (which side 1 stands for is not certain).
- pickups.cpp: the event file's parts have the sizes that are read. playerflow.cpp: the two `CReplaySlot`s of the camera block. trafficmodels.cpp:487.
- CoronaFxDraw keeps its local copy of `fx`, now typed. SLoadCounter and `m_1540` were already done.

**Left, and why**
- Only set or cleared, never read: most of trackaudio, vehiclemodel, aiplanner (`m_29c`, `m_2a4`, `m_2a6`), `CPartDyn::m_188`, `SHullBlock::m_18c`.
- `CAR_AT` (playercarrumble), `OUTER_PIECE` (partdamage), streaks.cpp, crashrecorder.cpp:676 and entitymgr's second store to `cullCCW`: ONLY-MATCHING.
- Globals with an address in their name (aiavoidance, trackaudio): not to be renamed here. `g_47A100` and its like are macros of camera/cameratuning.h.
- `CVehicle` (vehicledb.h) is an event, as `CSeriesInfo`: `SetForwardSpeed` is called through it and its mangled name stands in a FUNCTION line.
- `DrawScreenBlur` / `DrawScreenBlur2` take `const float *`, not `SBlurParams *`: port/ defines them so.

**To do outside my files:** config/symbols.csv has the old names at 0x1A98D0, 0x1A55D0 and 0x180EE0 (rows 2226, 3272, 4488).

**Likely mistakes seen, not changed**
- `LatchBrokenPoints` never steps to the next steam point (the game's own bug, matched). `Streak`'s racer parameter is really the camera.
- `CMusicPlayer` +0x00 is a float declared `char[4]`; `g_eaTraxDisplay`'s artist and album may be exchanged.

**Checks:** full `progress.py` 4254/4254 and 433/433, no DRIFT or ERROR line. `datacheck.py --report`: 170 WRONG and 5 ORDER rows, as in wave-i's
report of 2026-12-28 12:51; the rows that differ are all in frontend/ (renamed globals). No whole-program link and no port build was made.

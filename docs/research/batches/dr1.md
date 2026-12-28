# dr1: reading the tree as a newcomer

Comments and documents only; no code. `commentcheck.py`: 0 files with other code. `progress.py` on 20 of the touched files: all match.

## Fixed

- **Entry documents** (docs/README, CONTRIBUTING, DECOMP_WORKFLOW, PLAN, PLAYING, final-link): set-up, what looks odd in the code, a sorted index, today's status. `harness.py` as documented fails without the extra drivers; `tryfn.py` is the command to use.
- **game-architecture.md**: from power-on to a race, today's memory map and objects; pc-port*.md with today's names.
- **About 140 source files and headers**, some 25 of them read from the top, the others by searching for old names and jargon. Old names of files, classes, members; `CB3Game::state/mode`; the 16 game modes by vtable address and their slots (gamemode.h); the language numbers (options.h); the car viewer is not a boot stage; steps named in PrepareWorld, CB3GameData::Prepare, UpdateRaceMusic, the crash mode, the car controls, the satnav intro, the save screen, the unlock rules.
- **docrefs NAME rows** 474 -> 462. What is left is history: matching-notes, ltcg-matching, dated sections of final-link, PROGRESS, examples in RULES; the one in pc-port.md pairs an address with the wrong name of its line.

Not done: about 35 of the 60 files to read from the top; most of the 90 functions over 120 lines have few steps named, the online screens least; some 400 classes have no line on their role.

## Hindering, worst first (not changed)

1. (Done in gm1.) The game mode was declared twice with different names: CTaskMode (app/racetask.h) and CB3StageLogic (gamemodes/gamemode.h): WantsExit/HasStageFinished, IsFinished/StartReplay, ReplayType/GetOnlineGameModeType. About 12 .cpp files held further private copies of its vtable.
2. Names that say the opposite: `g_paused` / `CAppState::paused` true = running; `CB3Game::IsRunning` returns 0 while running; `g_raceOver` = a replay runs.
3. "Vehicle" for crash junctions: `g_vehicleDb`, `CVehicleGroup/Class/Info`, `VehicleSlot`, `FindVehicleIdByKey` are the database of events.
4. `racer` parameters of the mode's crash and hit slots are cars (CCarEntity) behind a CRacer pointer.
5. World code under src/debug (b3world.cpp, entitymgr.cpp); CB3World is a char array in racetask.h, its layout is SEntityLayout in debug/entitylayout.h.
6. (First half done in gm1.) CLink (raceobj.h) = CTaskLink = CStageBase. CB3Game's members are also reached by raw offsets (RaceField).
7. Wrong place: main() in src/assets; app/boottask.cpp is the car viewer; app/worldtime.cpp the one-player stage; race/racingstate.cpp the crash camera's state; fx/crashrecorder.cpp has the score message texts; CGearbox is in traffic/trafficwreck.cpp; camera/ holds car and track tables; online_r273.cpp, eaonline_21c3e0/21c5c0.cpp.
8. Names without meaning: ConstructRaceObj, raceobj.h, CModeRaceSlots, padSwitch, CAudioGame1150/1A90, CScreenView0D78 (= CB3ConfirmPage), CLightVolume (scenery meshes), CB3HUDLap (a button prompt), NameEntryKey (an event of the save system), modeNoGoalsB, onlineRules0/1; ShutdownRace ends the program.
9. Twins: the `...PageStorage` classes in screenmgr.h; CB3FrontEnd split over feloader.h and SFeLoaderData; the respawn code of RacerOf/CB3PlayerCar.
10. `g_language` declared in 8+ headers; `g_breakerRandScale` twice in trafficcars.cpp; an `#if 0` second Update in frontend/screens/worldmap.cpp.
11. Phases 2, 6 and 8 of the satnav intro are never reached.
12. symbols.csv lacks a number of today's function starts.

## Outdated in CLAUDE.md

- "Everything not yet matched stays as extracted code", EA SDK "keeps the b3ea.lib blob", RenderWare "is being decompiled": all are matched.
- The goal "D3D12": the port uses Vulkan. The parts of ltcg-matching.md lack -4.
- Most commands listed look for NONMATCHING functions, of which there are none; `tryfn.py`, `commentcheck.py` and `qualitymap.py` are what a newcomer needs.
- `xbedis.py orig/default.xbe` fails in a worktree, which has no orig/.

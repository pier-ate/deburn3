# sg1: one class for the stage, and the racer's private views

Checks: full progress.py 4254/4254 and 433/433; datacheck.py the same rows as wave-i.
**No final link and no port build were made.** `struct/class ...View` definitions in src/ and include/: 160 before, 125 after.
qualitymap: names 55, members 736, raw offsets 57; nothing found in 981 of 1271 files (gm1: 55, 762, 55; 980 of 1270).
Three of the raw offsets are false alarms: the check takes CRacer::At() in proximityaudio.cpp for a macro.

## Step 1: the stage (33e21f273)

- g_session is a `CStageBase *`. CSnapSession, CRaceSetup, CLinkSetup, CSessionSnapView, SessionView, SRaceNetView, SStageTrackView, CTaskView, CSessionRec, CSessionModeObj are gone, and the macros that cast it (g_activeScreen, g_currentTask, ...).
- New include/game/racesetup.h: SCarId and SRaceSetupData, the set-up inside the stage (`g_session->setup`).

## Step 2: views of the racer, its car and its driver

- vehiclemodel.cpp 21 views, b3aicar.cpp 11, audiogame 2, vehicleaudio 4 local ones, trafficcars 3, and one each in raceresults, surfaces, blursetup, proximityaudio, vehicleaudioai.
- What only they knew is now in CRaceProgress (game/racers.h: start place, voice, loading, speed samples, checkpoint times, stuck time, ...), CLocalSlot, CCarEntity, CVehicleAudio and the new CStartPlace (vehicle/vehiclemodelset.h).
- CRacer has Driver(), CrashRecorder(), DriveDir(); RacerOf(car) is in game/racers.h.

## Left

- Must stay: hudscore.cpp's `(CStageBase *)&g_game.crashSetup2P` (0x57040 does not match with &g_special); onlinemode.cpp 0x2AF10 reads the set-up through a local stage pointer. SStreamArena, SStreamCopy, SStreamIndexView and CProgressCopy (vehiclemodel.cpp) are not racers.
- Not tried, the racer again, most useful first: aicarphysics.cpp (CAiCar, CAiRacer, CAiProgress, CDriver*View, CNear*View, CFollow*, CReset*, CRacerLink); aibehaviour.cpp (CAIUpdOwner, CAIUpdTarget) with ai/aigaps.h's CAIRacerView and CAIRacerBack; ai/aiavoidance.h CAIAvoidRacer; ai/aicar.h CAIDriver; ai/aibehaviour.h CAIOwner; b3aidriver.cpp CAISpeed*View; networkplayer.cpp SLocalSlotView; aiplanner.cpp and aiarbitrator.cpp edge and steer views. These functions hold many ONLY-MATCHING forms: one at a time.
- Not tried, other objects: SFeLoaderData for CB3FrontEnd (feloadtask, satnav, gameobj); the `...PageStorage` twins (frontend/screenmgr.h); CB3Game's members through RaceField; CB3GameData / CVehicleModelSet; CPlayerCar declared in hud/racestate.h and vehicle/playercar.h; CCarMgr's variants; CSlotCar (audio/sound3d.h) and CPoolCar beside CCarEntity; CPromptTextView (4), CNetPlayerNameView (3), the font, streak, pause menu, choice and corona views; SCarSlotView (gameobj); CRaceObjMainView (assets/main.cpp).

## To check, and likely mistakes

- config/symbols.csv: 0x0005EA00 is now CStageBase::ApplyCars (was CRaceSetup::ApplyCars); the note of 0x004D4798 names CRaceSetup.
- CB3TwoPlayerSplitScreenStage m_1c8 / m_1cc (app/racetask.h) look like the two numbers of gamemodes/teamcrashtally.h.
- UpdateSpeedSpread takes the length of the position, not of the velocity; perhaps the original's mistake.
- Poor names: CRaceProgress `out` means "the AI drives the car", `snapA` / `snapB` are the car's id, `slamsTaken.flag` is a shunt.
- Two FUNCTION lines in a row lose the second one without a message (seen in musicplayer.cpp).

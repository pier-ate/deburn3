# gm1: one class for the game mode

Checks: full progress.py 4254/4254 and 433/433; datacheck.py the same rows as wave-i. **No final link and no port build were made.**
tools/qualitymap.py does not count duplicate classes: names 55, members 762, raw offsets 55 as before; nothing found in 980 of 1270 files (979 of 1269).

## The classes now

- **CB3StageLogic** (include/gamemodes/stagelogic.h): the rules of a game mode, one declaration with all 65 slots, each with a line saying what it does. CTaskMode and CModeQuery's slots are gone; CModeQuery itself is CB3FinishedScore.
- **CStageBase** (include/app/stagebase.h): the stage that runs (g_game.current = g_session), was CLink. CTaskLink is CRaceStage. `mode` / `m_mode` at +0x1B8 points to the CB3StageLogic.
- Contradictory names, settled from the bodies, the callers and the PS2 symbols. Of the stage: Reset > Construct, Start > Prepare, Stop > Release, IsFinished > StartReplay, GetLapCount > GetNumLaps, StartReplay > Destruct. Of the mode: WantsExit > HasStageFinished, IsFinished > StartReplay, ReplayType > GetOnlineGameModeType, and the V.. slots.
- Slots 18 to 25 take CCarEntity pointers, not racers. The last parameter of slot 25 (OnRaceCarCollision), of ConfirmSlam, ConfirmTradePaint, SlamImpl and of the two RegisterNetwork functions is a **float** `strength` (it was int); slot 49's is an unsigned short.

## Private copies replaced by the full class

- Vehicle: surfaces (5: CPeerView, CTrafficHitRules, CRaceHost, CSessionRules, CSessionView), vehiclemodel (3), crashprops (2), aicarphysics, modellights, playercarrumble.
- Fx and world: crashcount, crashpickups, pickups. AI: b3aicar, b3aidriver. Race: racingstate.
- Audio: audiogame, listener, musicplayer, trackaudio. Net: sessionslots, joinhandlers, netsession, networkplayer.
- Screens: afterrace, menuflow.h, pausemenu, resulttally, choicescreen, crasheventtitle, resulttitle. Online modes: onlinemode, onlinecrashtour, onlineroadrage, onlineturncrash.

## Left, and why

- pausemenu.cpp calls through an inline SessionMode(): 0x85F70 does not match with g_session->m_mode written out.
- scoreboard.cpp and onlineturncrash.cpp read the function table by hand (ONLY-MATCHING, noted there).
- SMeetArg (score/scoreprogress.h) holds the strength's bits as an int, and SlamImpl reads its parameter through a pointer: as plain floats 0x1976D0, 0x197D20 and 0x1989A0 do not match.
- Dummy tables in harness drivers (sfxplayer.listener, boostbar.drv, replay.standins.h): test code, not touched.
- CAIDriverSlotView, CRacerVtView, SEnvCar, IMvpCrashCar, SLobbySlot19View are tables of cars, racers and the lobby, not of the mode.
- CSnapSession (vehicle/netsnapshot.h) is still a second view of CStageBase, the type of g_session. With g_session as CStageBase * about all `(CStageBase *)g_session` casts would go. Many files; a step of its own.

## To check, and likely mistakes

- port/render/interp.cpp:1871 got the new name from the tool: check at the next port build.
- The MODE_STATE_ names and the letters of CModeC... classes (dr2) are as before; so is StartRaceCarCrashing's zeroA / zeroB (the crash, the contact pair).
- b3aidriver.cpp counted "lanes" that are laps; corrected.
- playercarrumble.cpp 0x11AEF0 passes kind 2 (grinding) with the other racer's car as attacker.

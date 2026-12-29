# rv2: readability reviews of race, score, gamemodes, game, fx

25 of the 97 files are recorded in `build/coord/reviews_rv2.json`. A full harness run after the edits: 4254 of 4254 and EA 433 of 433. No full link.

**Read and corrected, not recorded:**

| File | What it needs |
|---|---|
| gamemodes/ gamemode.cpp, raceslots.cpp, roadrage.cpp, burninglap.cpp, takedownslots.cpp, crashmode.cpp, onlinemode.cpp, carparts.h, offlinemodes.h, modec.h; race/ flowcamera.cpp, incamerastate.cpp; fx/crashtags.cpp, crashtags.h | the renames below |
| gamemodes/onlinecrash.cpp, gamemode.h | flags of the co-operative mode whose names mean something else there (`m_guestsReady`, `m_restartOrdered`); better class names than CModeCRun, CModeCRacing, CModeCStated, CModeCStates |
| gamemodes/stagelogic.h | not every slot's comment was compared with its overrides |
| race/playerflow.cpp, playerflow.h | the `CMvp..` views; a name for event 0x19 |
| score/boostfx.cpp, scoreshadow.cpp, scoregate.h; fx/roadboxes.cpp | read once, behaviour not followed; bare flag bits; "score" is a placeholder in scoreshadow |

Not read, or only in part: the rest, among them score.cpp, gameobj.cpp, combo.cpp, crashcamera.cpp, flowrecord.cpp, savegame.cpp.

**Rename wishes**

| Address | Now | Wish | Reason |
|---|---|---|---|
| 0x3C84A8 | g_lapMedalPercent | g_lapMedalTimes | seconds |
| 0x60EA24 | g_timeScaleMode | g_raceClockNewRate | frames per tick (5 = a fifth of the speed) |
| 0x4CFAF0, 0x4CFB14 | g_raceViewReset, g_raceViewFlag | g_player1Active, g_player2Active | b3game.h slot0Active, slot1Active |
| 0x4AE724, 0x4AED45 | g_onlinePlayers, g_onlineActivePlayer | g_pads, g_padOfPlayer | CInput's members, offline too |
| 0x4D53BD, 0x4D53BE | g_camFlag1, g_camFlag2 | g_stopWorldRequest, g_runWorldRequest | CB3Game's names |
| 0x17E150 | BreakerAddHit | BreakerShowWreck | the camera comes to a wreck, nothing is hit |
| 0x2B100, 0x2B190, 0x2B220 | MarkPlayersPending, ..2, ..4 | SendLeaveCountdown, SendLeaveNow, SendLeaveCancelled | the status they send |
| slot 11 | GetRacePositionType, positionType | GetRivalTagStyle, tagStyle | ETagStyle |
| offlinemodes.h | SModeSlot, Check, Activate; m_finished51; m_slamCount (bool) | STakedownShow, MayStart, Start; m_stageFinished; a char | what they are |
| carparts.h | IsStructuralPart, CarPartsLocked | IsFrontPart, IsCarCrashed | front bumper and bonnet only; returns m_crashed |
| crashmode.cpp | SetMusicMode6, krFirstStartTimer | SetCrashMusic, krTimeLimit | MUSICMODE_CRASH; the 30 s limit |
| onlinemode.cpp and others | kFrontEndReturnState2, 3, 4, kFrontEndState030 | the kMenuState names of menustates.h | numbers |

**False claims corrected:** nothing sends camera event 0x19 (resulttally.cpp does); slot 11 says how racers are ranked (it is the look of the tags); the ring in CB3CrashScore holds the last cars hit (it holds the wrecks the camera has come to); the online start waits for films (for the camera's intro); OnCrashStart 0x27250 belongs to three modes (five); the lap medals are percentages (seconds); the scripted-vehicle test in OnNonFatalCollision was "not a trailer".

**Possible mistakes of the original game**

- 0x2BE90, online Crash Party: the first player who confirms the next round fills the whole list. With more than one other player the owner waits until the ones not noted have dropped out. From the code, not seen in play.
- 0x2426C: the reset of the race statistics leaves counts[14], so revenge takedowns seem to carry over into the next race.
- 0x29F30: OnRaceCarCollision returns an unset value for a plain touch.
- 0x23DE0: UpdateCarDamage would loop for ever if a model had the same front part twice.

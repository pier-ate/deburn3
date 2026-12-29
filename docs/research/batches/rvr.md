# rvr: second reading of rv11's 17 files (2026-12-29)

Comments only. `commentcheck.py` shows no code row for these files. Evidence: `build/coord/second_rvr.json`.

| Verdict | Files |
|---|---|
| HOLDS (10) | `gamemodes/saveflow.h`, `modetext.h`, `game/racesetup.h`, `game/snapshotin.h`, `score/scoregate.h`, `scoreprogress.h`, `score/boostfx.h`, `gamemodes/normaliselength.cpp`, both `headerconstants.cpp` |
| FIXED (6) | `gamemodes/saveflow.cpp`, `savestate.h`, `stagelogic.h`, `game/gamemodes.h`, `ai/aispline.h`, `score/boostfx.cpp` |
| OPEN (1) | `gamemodes/task.h`: the comments hold, the name misleads. `CB3Game::nextTask` and `StartTask` are about stages, not about a `CTask`. Wish: `CTask` -> `CChallenge`, `challenge.h` (both free; `EChallengeType` and the functions already say so) |

## Corrections and their proof
- `saveflow.cpp:7`: the slave does not always go back to looking for the device. No `SetState` after SAVED, SAVE_FAILED, formatted, DEVICE_ERROR, nor before a save after CHECK_FAILED and LOAD_FAILED.
- `savestate.h:104`: the saving state serves every save, not only the autosave (`autosave.cpp:164`, `newprofile.cpp:296`, `saveprofile.cpp:663`).
- `stagelogic.h` slot 17: the text goes to the help bar at the bottom (`crashboard.cpp:92`, `choicescreen.cpp:302`, `helpbar.cpp:61`), not over the results. The same in `gamemode.h:296` and `onlineturncrash.cpp:389`.
- `stagelogic.h` slot 33: false also in `eliminator.cpp:162` and `roadrage.cpp:572`. Slot 49: a refusal counts too (`sessionslots.cpp:72`). `RecordGoals`: `event` is the victim's racer (`takedownslots.cpp:186`).
- `gamemodes.h:2`: `b3game.h` does not include it itself. `aispline.h:1,42`: a B-spline passes near its points (`aiplanner.cpp:2306`).
- `boostfx.cpp:77`: `m_blurStrength` has one reader, the bloom (line 253).

## Possible mistakes of the original
- **0x287F0: CONFIRMED, possibly game breaking.** With no network car the pointer is 0 and 0x2882C reads [0+0x218] all the same (the own car likewise, 0x2880E). It runs whenever a crash ends in Double Impact or
  Team Crush (0x114D10). The first round always has another player. A later round has none if he has left the lobby's list without a "leave" message: `RebuildPlayerList` 0xFD6B0 drops him, `SetWorldCarNumbers` 0x1AACB0
  counts 0 cars, and I found no check for being alone. Read, not tried; earlier code may fail first. The PC version has the same source.
- **0x284E0: CONFIRMED, small.** 0x28840 only sets the flag; stamp and player are not looked at. Normally the order is the only message. If the owner started or cancelled the leaving countdown before, the flag is already set and the
  wait ends at once; only if the order's packet is then lost does the other player stay on the results page.
- No new ones.

## The rename wishes of rv11
| Wish | Judgement |
|---|---|
| `g_firstNetworkCar`, `g_numNetworkCars`, `g_numPlayerCars` | AGREE; the type `CLocalSlot` has the same fault |
| `g_firstPlayerCar` | better one name with `g_playerCars` (`hud/racestate.h`), the same address; 0x731F90 is there too, as `g_numPlayers` |
| `g_twoPlayerWins`, `g_splitScreenStage`, `g_onePlayerStage`, `g_firstSeriesStage`, `m_players` | AGREE (`loadscreen.cpp:418,942,961`: Team Crush is left out) |
| `g_carViewer` | better `g_carViewerStage`, like the other two |
| `rumbleHeld` | AGREE, with `SetRumbleEnabled` -> `SetRumbleHeld`: its `true` stops the motors |
| `RestartSave`, `PeekBlock` | AGREE; the base's slot 5 `QueryBlock` should get the same name as `PeekBlock` |
| `CMemoryBlock`, `memoryblock.h`, `memorymanager.*`, `memorymanagerxbox` | AGREE. With them `value` -> address, `owner` -> the mode, `kStatusDone`, `TryAcquireInline`'s `lock`, `InitLockEntry`. `SwitchSaveFlow` and `NotifyMenuFlow` belong in `saveflow.h`, not here. Needs the full link |
| `MEMBLOCK_PROP_TABLE`, `MEMBLOCK_EVENT_DATA` | AGREE (`CopyWorldStreamIndex` 0x18CBC0 fills it with props) |
| `saveformatstate.cpp`, `movielengths.cpp`, `crashmessage.h` | AGREE; `CScoreMessage` should follow |
| `onlinemode.h` | better `onlinemodeglobals.h`: the classes are in `gamemode.h` |
| `m_otherCrashEnded`; offset name for `m_retry` | AGREE, with `m_clearUpRequested` -> `m_ownCrashEnded` |
| new: `CBoostBar::m_blurStrength` | `m_bloomTrail`; `boostbar.h:38` calls it a blur too |

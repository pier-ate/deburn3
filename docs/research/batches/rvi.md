# rvi: a check of 23 readability reviews (rv5)

Read whole, with callers, readers and writers. **15 HOLDS, 5 FIXED, 3 OPEN.** Evidence: `build/coord/second_rvi.json`. `commentcheck.py`: the CODE rows in these files are rv5's
renamed locals and one parameter of mine (onlinemode.cpp), for which `progress.py --no-map` says that all match. No full link.

| Verdict | Files |
|---|---|
| HOLDS | race/ flowrecord.cpp, incamerastate.cpp, flowcamera.cpp, playerflow.cpp; gamemodes/ gamemode.cpp, raceslots.cpp, roadrage.cpp, burninglap.cpp, takedownslots.cpp, crashmode.cpp, bothplayers.cpp, carparts.h; fx/ crashtags.cpp, crashtags.h; score/ scorenet.h |
| FIXED | race/playerflow.h, game/ savegame.cpp, savegame.h, gamemodes/ onlinemode.cpp, offlinemodes.h |
| OPEN | race/ crashcamera.cpp, flowrecord.h; game/gameobj.cpp |

## Corrected, with the proof

| File | Was false or missing | Proof |
|---|---|---|
| crashcamera.cpp, flowrecord.h | `UpdateReplay`, `m_replay`: "the replay of a crash event". It is the still view behind the tally | `Start` 0x1654C0 has one call (0x1680C1), for event 0x19, sent only by resulttally.cpp 213/215 |
| crashcamera.cpp | FlowScanEntries counts "one in the near half, else the one furthest from the path" | the loop: a far car after a near one can replace it; the order of the entries decides |
| flowrecord.h | a shot is built "by UpdateReplay" | five functions build one |
| playerflow.h | the signature takedown is "the same" circle; event 5 not mentioned | incamerastate.cpp 131, 176: from behind, then from the side; no sender of 5 |
| savegame.h | `playAtRandom`: "custom soundtrack on" | soundtrack.cpp 91, 276 |
| savegame.h | `m_time`: seconds since the start | gameobj.cpp, `CB3Game::Update`: one tick per picture |
| savegame.cpp | `Save` copies the career progress only with `resetAll` | savegame.cpp 96-100 |
| offlinemodes.h | RACEMODE_START "the countdown"; 4.8 s always; "probably" Crash Party | raceslots.cpp; takedownslots.cpp 260; SetupCrashParty, title 15 |
| onlinemode.cpp | parameter `score` of PlaceByFinishTime is a time | its callers pass g_localFinishTime |
| fx/fxtypes.h (not in the list) | the ring of "hits" | BreakerAddWreck: wrecks the camera comes to |

## What the OPEN files need

- crashcamera.cpp, flowrecord.h: `UpdateReplay` -> `UpdateTally`, `m_replay` -> `m_tallyView`, `Start(bool b)` -> `tallyView`.
- gameobj.cpp: `IsTeamCrashTwoPlayer` 0x17390 -> `IsSplitScreen`: true for every event on g_special (users: crashtally.cpp 569, crashmode.cpp 148, crashprops.cpp 879).

## rv5's claims

| Claim | Verdict | Proof |
|---|---|---|
| RACESTATE_GRID, _ROLLING the wrong way round | CONFIRMED | Prepare stores `!CanRestart()`; 0x1935F0: state 0 sets the car's speed and lets the AI drive (0x193784), state 1 only waits (0x19370C) |
| slot 46 asks for a rolling start | CONFIRMED | all readers (oneplayerstage, raceintro, raceslots, roadrage, onlinemode, burninglap, score) choose start, message or info screen by it; none restarts |
| first number is the track, second the event | CONFIRMED | Data/stagehed.bin: +0x390 `US_C1_V1`, +0x398 `020006USC1V1`; 0x5EBE0 compares them with key +0 and +8 |
| 0x25850 does nothing | CONFIRMED | 0x1728D3 stores 2 for AI mode 1, which both offline road rages have; no other writer but the reset just before it |
| 0x195CE0 pays the wrong racer | CONFIRMED that message and points part | message to `[edi+5EC]` (0x195D7A), both sums to `edi` (0x195D71, 0x195DAC). Whether it was meant is open |
| 0x1994D0 sixth quick takedown | CONFIRMED | index min(n-2, 4) into 4 entries: 300 and award 0xA7. Needs six, each within 1 s of the last |

New possible mistake of the original: 0x165F0 adds one tick per picture to the play time, so a profile's time played is too short wherever the game draws fewer than 60 a second.

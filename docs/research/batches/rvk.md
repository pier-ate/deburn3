# rvk: a check of 17 files that waited for their names (rv5, rvg, rn2)

Read whole, with callers, readers and writers. **6 HOLDS, 11 FIXED, 0 OPEN.** Evidence: `build/coord/second_rvk.json`.

| Verdict | Files |
|---|---|
| HOLDS | game/gameobj.cpp; gamemodes/ raceslots.cpp, roadrage.cpp, crashpartystart.cpp; score/combo.h; fx/crashramps.cpp |
| FIXED | race/ flowrecord.h, crashcamera.cpp; gamemodes/ onlinecompcrash.cpp, onlineturncrash.cpp, onlinemode.cpp; score/ score.cpp, combo.cpp, scorestate.h; game/racers.h; render/ carshadow.cpp, carshadow.h |

## Corrected, with the proof

| File | Was false or missing | Proof |
|---|---|---|
| flowrecord.h | what CFlowLeaf points at; m_slot | flowrecord.cpp: a car's CB3ChildBody, a group's weight; m_racerIndex |
| crashcamera.cpp | GetBestFitRigRotate always chooses at random; parameters a, b, ctl | only without `keep`; now ownFov, countCars, keep, out |
| onlinecompcrash.cpp, stagelogic.h | AllowRestartButton: "or a new game" | afterrace.cpp 655, 685: back to the lobby |
| onlineturncrash.cpp, stagelogic.h | HasStageFinished: "on to the replay" | onlinestage.cpp 176: online it leaves for the front end |
| onlineturncrash.cpp | Continue "does not count" while a replay loads; only the order is noted as delivered | the flags stay set; 0x2BE90 does not look at the message |
| onlinemode.cpp | UpdateSendResults: "both totals", "crash damage" to the profile | IncrementTotalScore twice on one total; AddCrashDamage gets the crash score |
| onlinemode.cpp | UpdateLaunch(request, finish) | now waitForAccept, showInfo |
| score.cpp | the last hit is one the racer took (UpdateTakeDownStats, the Denied awards) | SlamImpl and TradingPaintImpl set contactRacer on both |
| score.cpp | trading paint: award for one racer only; the horn | ScoreComboStep pays the victim too; StartHornSignal(1) sounds half of the time |
| score.cpp | takedowns: when paid, when lost | CalculateScoreForTakedowns: after g_carClearWaitTime, not while crashing |
| scorestate.h | FINISH_OUT, playerFinished, tracker kind 7, m_numAftertouch, readers of CAwardTracker | all Retire calls; SetFinished; HandleCrashReset; crashrecorder.cpp 355, profile.cpp 267 |
| racers.h | LapFraction "/ lap length"; wantsBoost "in every frame"; pointToPoint "probably" | RaceLength(numLaps); takedownslots.cpp 289; b3world.cpp 798 |
| carshadow.h, .cpp | "HUD cars"; DrawCarShadow's use; `strength` | g_flowCarTags are the crashed traffic; entitymgr.cpp 1527 (garage); SCarDefinition::light[1] |

Outside the list only two comments in gamemodes/stagelogic.h (the same false statements).

## Possible mistakes of the original, new

- 0x199AB0: CRASH ESCAPE! (25 points, over 15 m) can never come; only distances under 8 m are noted (0x1965F0).
- 0x19A580: on a split screen the other player's car also loses its shadow while this view's camera is on its own bumper; it asks
  this view's IsPlayerVisible for every player's car.
- 0x197430: a racer who slams a rival and crashes within a second gives that rival a takedown. Perhaps meant so.
- Status 0x20 of the crash modes (all results are in) is handled, but nothing sends it. Harmless.

None was tried in the running game.

## Checks

`progress.py --no-map` on onlinemode, score, combo, carshadow, crashcamera, camerarig, flowrecord: 4254 of 4254, EA 433 of 433. `commentcheck.py`: CODE rows in
flowrecord.h, crashcamera.cpp, onlinemode.cpp are the renamed parameters. No full link. Flags that stay (m_80, SComboSlot, m_48, multipliers) are explained beside them.

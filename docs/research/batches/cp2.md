# cp2: the missing network car at 0x287F0: a real bug, but a player who drops out between rounds does not trigger it

**Result:** the claim in rvr.md does not hold for a drop-out between two rounds. The owner goes on alone, the lost player still counts as a
network car, and 0x287F0 runs without harm. With the car count forced to 0 the PC version does crash there. Nothing was fixed;
`src/`, `include/` and `port/` are unchanged.

"Killed" = the second copy's process was ended, so no "leave" message. Build: `build/port/deburn3_online.exe`. One run each, A is the owner.

| Run (`build/onlinetest/cp2_*`) | Mode | Second copy | What A did | Network cars, round 2 |
|---|---|---|---|---|
| `di_ctl` | Double Impact | stays | round 2 and its results, both players | 1 |
| `di_before` | | killed about 10 s before the order | round 2 alone, its crash ends, results | 1 |
| `di_long` | | killed about 80 s before the order | the same | 1 |
| `di_after` | | killed just after the order | the same | 1 |
| `di_round1` | | killed 2 s into round 1 | waits about 35 s for the lost result, then the same | 1 |
| `tc_ctl` | Team Crush | stays | round 2 and its results, both players | 1 |
| `tc_before`, `tc_after` | | killed before / just after the order | round 2 alone, its crash ends, results | 1 |
| **FORCED** `di_forced` | Double Impact | killed; `m_numPlayers` set to 1 before the order | **crash at the end of round 2's crash** | 0 |
| **FORCED** `di_lobby_forced` | | `m_numPlayers` held at 1 while the race starts, killed in round 1 | **the same crash, in round 1** | not reached |
| **FORCED** `tc_forced` | Team Crush | as `di_forced` | **crash earlier, while round 2 loads** | not reached |

- Double Impact crash: exe address 0x115824, reading 0x218, in `COnlineJointCrashMode::ClearUpCrash` (0x287F0).
- Team Crush crash: 0x10AEB1, reading 0x18FA, in `CrashBreakerVehiclesRemaining` (0x17E030): `racers[1]` is 0. It fails before 0x287F0.
- When A is alone, round 2 starts about 45 s later than with two players (the owner waits for the other's hello). It neither hangs
  nor goes back to the menus. In every unforced run `m_clearUpRequested` was set after round 2's crash, so 0x287F0 did run.
- Why the car stays: `m_players` and `m_numPlayers` change only through the lobby (`RebuildPlayerList` 0xFD6B0). The game itself closes its lobby connection when the
  event starts (0x6DAC0, `LobbyApiDisconnect`), so during the rounds I found nothing that takes a player off the list.

## How likely is it?
- Between rounds: I found no way to it, in the runs or in the code.
- One narrow way is left, read in the code only: the other player's lobby connection breaks after the owner's last check for two players
  (0x9EE60, STATE_LOCKING) and before the server has started the game. The event would then start alone. That is about one message to the
  server, a fraction of a second, once per game. `di_lobby_forced` shows only what would follow, not that it can happen.

## Not tested
A real drop-out in that moment; a cut cable (a killed process on one PC may look different to the network code); the owner dropping out and
the guest taking over; Team Crush with a kill in round 1; a third round; EA's original server or a real Xbox.

The test: `onlinetest.py --double-impact` / `--team-crush`, `--kill-b`, `--force` (port-testing.md); `porttest.run_port` got `on_start`.

# cp1: the online Crash Party bug 0x2BE90 does not stop the game; no fix in the PC version

**Result:** the slip is real, but the owner of the game does not get stuck, with two or with three players. By the user's decision only
game-breaking bugs are fixed in the PC version, so the fix is left out, and so is the one for the online catch-up (0x1B58E0; nothing was
written for it). `src/`, `include/` and `port/` are unchanged. The new test scenario stays.

## Why the owner does not get stuck

- SetGameModeStatusMessageDelivered (0x2BE90) goes on after it has written the id, so the first player fills all 8 entries of
  `m_deliveredIds` (0x4D51D8). Checked in the disassembly.
- The owner's STATE_WAIT_ORDER_SENT (12) waits only for players whose `m_dropped` is 0. In a Crash Party it is 1 for every other player:
  CNetPlayer::ResetForGame (0x100440) sets it at each start, and only UpdateReceive (0x101C90) clears it, for a player who has a car
  (`m_car`). In this mode nobody has a car for the others (0x1A930, src/app/onlinestage.cpp, gives no racer either).
- So the wait ends in the next frame, before anybody is noted. The other players do get the order.

| Unfixed build, on one PC | Players | What happened |
|---|---|---|
| `cp1_u2` | 2 | all in round 2 |
| `cp1_u3b` | 3 | all in round 2. Owner's `m_state` frame by frame: 12, 13, 15; then all 8 entries hold player 3, player 2 is in none. `m_dropped` = 1, `m_car` = 0 for both, though both are connected |
| `cp1_u3w`: `m_dropped` pinned to 0 | 3 | **forced, not normal play:** the owner stays in state 12 for over 100 s, until the test gave up. The results page is closed; A, Start and B do nothing, so there is no restart button to press |

With a trial fix (one entry per player, since removed) two runs with three players noted 2 and 3 and reached round 2 as before.

## The test

`python tools/onlinetest.py --crash-party --players 3` (port-testing.md): chooses Party Crash in CREATE GAME, plays round 1, the winner's
replay, Next Round, up to the start of round 2. `--owner-waits` is the forced run above and must fail.

## Final build (neither fix), at `build/port/deburn3_online.exe` in the main folder

| Test | Result |
|---|---|
| `porttest.py run --full --against xemu` | 13 of 13 runs pass; 59 CLOSE, 3 KNOWN, 0 FAIL |
| `onlinetest.py --races 2` | PASS |
| `onlinetest.py --crash-party --players 3` | PASS (as in `cp1_u3b`: only player 3 noted, all three in round 2) |

Not tested: more than three players, a slow or lossy connection, a player who leaves during the wait, a real Xbox.

## Seen on the way, not fixed

- Crash Party, read in the code only: because the owner does not wait, he empties the send buffer (ResetNetworkTime 0xFE410) about two frames
  after sending the order. If that one datagram is lost, it probably is not sent again, and that player stays on the results page.
- Double Impact (onlinecompcrash.cpp) and Team Crush (onlinecrash.cpp) do not have this slip: they allow two players only and keep one flag.
  In Double Impact the flag may already be set by the earlier "results are in" message (the source says so), so the owner may not wait.

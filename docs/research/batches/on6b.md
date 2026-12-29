# on6b: the online test with several races in a row (2026-12-29)

(The job was called on6; `on6.md` is the NAT report of 2026-11-29, so this one has another name.)

**Cause: the test's script was out of date (a). The game does get back and races again.** `tools/onlinetest.py` waited
for SELECT GAMERTAG (g_screenMgr+0x684C) after the results. The game no longer goes there: it signs in again, enters the
last room (Room 1) by itself and stays signed in. The script kept pressing A there, so each instance created a game of
its own (lobby.log: "Alpha created game 2", "Bravo created game 3") and sat in its lobby (+0x3810) until the time limit.

**Since when: 2026-12-25, commit 022216b9c.** It corrected an error of the decompilation:
- CB3OnlineLoginToLobbyState::OnMessage 0x6E4C0 gave the result of the "results sent" screen (sub-state 4) to the
  handler of the link error 0x6E370, which tears the session down and leads to SELECT GAMERTAG.
- The game's jump table at 0x6E660 has 0x6E566 for sub-state 4, which calls 0x6E410 (on to the lobby). The current
  source agrees with all eight entries of the table.
- The script was written on 2026-11-29 (on5) against the wrong behaviour, and pc-port-online.md described it as the
  original's.

Checked with the corrected script and `--races 2`, one build on each side of that commit:

| Build | After the results | Result |
|---|---|---|
| deburn3_dec04.exe | SELECT GAMERTAG | FAIL, as expected: the old error |
| deburn3_dec25_1913.exe | Room 1 | PASS |

**Changed**
- `tools/onlinetest.py`: after RESULTS it waits for LOBBY SELECT (+0x7D70), which enters the room by itself, then goes
  through BURNOUT POINTS to the room. New mark `room<k>`; `signin<k>` is gone for races after the first.
- `docs/research/pc-port-online.md` "Online races in a row (on5)" and `docs/research/port-testing.md`: the real way back.
- `port/lobbyserver/lobbyserver.cpp`: two comments that repeated the wrong way back. No code, so nothing was rebuilt and
  `porttest.py` was not run.

**Tests** with the newest build (sha1 2b4dfb9c974a), logs in build/on6/, runs in build/onlinetest/on6_*:

| Run | Result |
|---|---|
| `--races 3`, first | PASS, 29 s of race clock in each race on both |
| `--races 3`, second | PASS, the same |
| one race | PASS |

deburn3_online.exe is the newest build again; no process is left running.

**Open**
- 0x6E410 can also lead straight back into the game's own lobby page, if the server gives the player its game back with
  the "started" flag cleared. Our server takes the player out of the game, so the host has to create it again. The switch
  for the other way (`--resume-games 1`) crashed a joiner on 2026-11-29, before the correction; not tried again.

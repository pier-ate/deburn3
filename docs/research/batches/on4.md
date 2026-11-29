# on4: the joiner launches; the lost link list's cause (2026-11-29)

Goal: on3's open joiner launch, the root cause of its lost player list, and tools/onlinetest.py passing all six
milestones three runs in a row.

**Result: reached.** Both instances race. tools/onlinetest.py passes all six milestones (A and B 29.0 s of race clock
each) in three runs in a row (build/on4/run1..run3). The offline suite gives 12/12 PASS, 99 EXACT. Nothing is
committed. src/ and include/ are untouched.

## Findings

- **How a joiner launches.** CB3OnlineLobbyPage::UpdateLaunchGame 0xA1560 has two halves:
  - The first half is for the host: START, then state 0x11 (lock).
  - The second half runs on every page. When the game record's **SYSFLAGS has bit 19 (0x80000)**, it calls
    Func_FD6B0, loads the game info and goes to **state 0xB**.
  - Slot0 case 0xB then launches. It waits for the links to be confirmed (+0x13A4), the session to be active again
    (+5) and the request to be done.
  - The game never sets bit 19 itself: StartGame 0x1BB920 sends only the NAME. EA's server must have set it on
    'gsta'. Ours did not, so B waited on its lobby page.
  - The fault was in our server, not in src/.
- **The bit means "started".** It appears as game-list flag 1 (ListGames 0x1BB370). CLobbyClient slot 26 0x1BB970
  tests it and slot 27 0x1BB980 clears it. The ranked flag is bit 16 (LobbyOnlineInfoCallback 0x1BBD90).
- **What resets the lost link list.** A hardware write watch on the type 9 header gave this stack:
  CNetMsgHeader::Reset < CNetPlayer::ResetMessages 0xFBED0 < CNetSession::ResetMessages 0xFBF50 < Func_FD6B0 0xFD6B0
  < callback A (Func_FD710) < CLobbyClient::NotifyPlayersChanged 0x1BA0E0 < UpdateState.
  - PlayersChanged 0x1B98A0 compares each player's **OPPARAM** (player +0x40 = LobbyApiOppT::aParam, the car pick),
    not the name. It also compares the player count.
  - B's car pick ('gset' USERPARAMS on its lobby page's first frame) comes back as '+agm' one frame after B posted its
    list. Func_FD6B0 then resets every message header.
  - Func_1B7D80 0x1B7D80 takes the old player records back unchanged: link state 3, posted copy kept. The table no
    longer changes, so SendPlayerList never posts the list again.
- **This is the original's own behaviour.** Every function in the chain matches. 0xFBF50 differs from the game only
  in store scheduling.
  - On Xbox Live a joiner's links came up after its car pick (XNet lookup, then key exchange), so its first post
    came after the reset.
  - On the PC the links are up within frames of 'gjoi', so the post comes before the reset and is lost.
  - Because the cause is the original's, the port keeps a minimal fix.
- B's "leaves after ~1000 polls" no longer happens: B launches with A. It was not investigated further.

## Changes (not committed)

| File | What |
|---|---|
| port/lobbyserver/lobbyserver.cpp | `sysflag::kStarted` 0x80000, set on 'gsta' (pushed in '+agm' / '+ses'), cleared when the host's unlock reopens the game; `kRanked` 0x10000 named |
| port/online/xonline.cpp | ReArmLostPlayerLists: the cause in its comment; fires once per reset (posted ids >= 0; on3's fired every frame of the race, ~2000 times on B); log text "reset before it was sent". New `$B3_ONLINE_WATCHPOINT=1` diagnostic (Windows): a DR0 write watch through a vectored exception handler that logs the EIP and the stack's code addresses |
| tools/onlinetest.py | Default exe build/port/deburn3_online.exe (one fixed name: each new exe name asks for a Windows Firewall approval); `--env K=V` for both instances |
| tools/lobbytest.py | The '+ses' SYSFLAGS check: started, not locked |
| docs/research/pc-port-online.md | Status update; "The lost player list (on3, cause found by on4)"; "How a joiner launches (on4)" (replaces "Open: the joiner does not launch"); 'gsta' sets the started bit; `B3_ONLINE_WATCHPOINT` |
| docs/research/port-testing.md | onlinetest: the fixed exe name, `--env`, on4's result |
| port/README.md | The online row (both race, the original-game bug fix, `B3_ONLINE_WATCHPOINT`); the server row (the started flag) |
| PROGRESS.md | Dated line |

Scratch (not tracked): build/on4/ holds ot1-ot3 (ot2 ran without the watch variable), run1-run3, the build logs,
maplookup.py (resolves addresses against a link map), run3.sh and porttest_full.log. Two exes were built:
build/port/deburn3_on4.exe, which was deleted after the coordinator's message, and build/port/deburn3_online.exe.
build/port/deburn3.exe was not touched.

## Matching-side merge items (src/ not edited)

- CLobbyClient slot 26 0x1BB970 should be renamed IsGameStarted, and slot 27 0x1BB980 ClearGameStarted
  (include/cg1/lobbyclient.h, src/cg1/online/C_vt_003AC6F8.cpp). UpdateLaunchGame's comment in
  src/frontend/online/C_vt_003ABF34.cpp ("a ranked game being set up (flags bit 19)") should say "the game has
  started".
- PlayersChanged 0x1B98A0's comment says "players' names". The compared string is each player's OPPARAM (+0x40).
- From on1, still open: SocketLookupNew 0x2147A0 ignores its argument.

## Results

- **tools/onlinetest.py**, three runs in a row: PASS, PASS, PASS.
  - Both instances logged 29.0 s of race clock in every run.
  - Repair lines: A logged 1 per run (B's car pick); B logged 2 per run (its own car pick, then the launch's
    Func_FD6B0).
- **Offline suite:** `python tools/porttest.py run --full --against baseline --exe build/port/deburn3_online.exe`
  gives 12/12 PASS, 99 EXACT (88 s).
- **Lobby server:** `python port/lobbyserver/build.py --test` gives 56/56; `python tools/test_lobbytest.py` gives
  8/8 OK.

## Not done / next

- After the race: back to the lobby. The host should unlock or clear the started bit, and the players should
  reconnect.
- Three or more instances on one PC; internet play (NAT, libjuice).

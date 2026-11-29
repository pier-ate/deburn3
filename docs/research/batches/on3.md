# on3: two deburn3 instances on one PC, one online game (2026-11-29)

Goal: two instances on this PC, both signed in to a local deburn3-lobby, in one online game, and a race both play
for 30 s or more on the game's own UDP protocol over loopback.

**Result: partly reached.**
- **Works:** both sign in (separate names, run folders, HDDs and UDP ports); A creates a game and B finds and joins
  it; both sessions count two players; the peer links come up and race messages flow both ways; A's START appears
  and is taken; the server starts the game; **A races for 30 s with both cars on the grid**, its race clock
  advancing.
- **Does not work yet:** B does not launch. It stays in its lobby while A races. About 1000 lobby polls after
  joining it fades out, leaves the game and returns to the sign-in screen.
- **The repeatable test:** `tools/onlinetest.py` reports server / signin / peers / players OK, and race / clean FAIL
  for that reason.
- **Offline suite:** `porttest.py run --full --against baseline --exe build/port/deburn3_on3.exe` gives 12/12 PASS,
  99 EXACT.

Details are in pc-port-online.md, "Two instances on one PC (on3)". Nothing is committed. src/ and include/ are
untouched.

## Changes (not committed)

| File | What |
|---|---|
| port/online/xonline.cpp | Peer port map (PortNetSetPeer / PortNetLocalPort): sends to `<addr>:1000` go to the peer's own wire port, and its datagrams are reported as coming from 1000; UDP send / receive counters; send-failure log; ReArmLostPlayerLists (the lost type 9 list, every Swap); `$B3_ONLINE_NETLOG` diagnostics (type histograms, session / out-queue dumps, per-Swap watch) |
| port/include/port/online.h | `PORT_LOBBY_UDPFIELD` ("DBUDP"), `PORT_GAME_UDP_PORT`, the two new functions |
| port/src/eaonline/lobbyapi.cpp | VERS gets `DBUDP=<wire port>`; every incoming game record registers the other players' (ADDRn, DBUDPn) |
| port/online/offline.cpp | Voip* stub (VoipStartup was a trap at the lobby): no headset, connections carry nothing |
| port/online/eagaps.cpp | Logs the peer lookups and the message 6 link confirmations |
| port/gamegaps/widgetnops.cpp | CB3ChatDisplayComponent::Slot0 = the empty `ret 4` 0x249B0 (a trap at the room screen); traps 57 -> 48 |
| port/platform/testscript.cpp | Calls PortOnlineFrame() every Swap (the lost-list repair and the diagnostics' watch) |
| port/lobbyserver/lobbyserver.cpp | DBUDP from 'auth' -> `DBUDPn` in game records; 'gsta' clears the lock bit (pushes '+agm' first) and joins to a started game are refused until the host unlocks; a player whose connection closes while its game is started stays in the game (away, from a copy of its record) and in its room's list; the game is deleted when only away players are left |
| tools/onlinetest.py (new) | The two-instance scenario with milestones, exit 0 / 1 |
| docs/research/pc-port-online.md | "Two instances on one PC (on3)" (port scheme, screens, START, the lost list, the server's start, the open joiner launch, diagnostics, internet notes); the on1 note on per-peer offsets updated |
| docs/research/port-testing.md | "Online race test: tools/onlinetest.py" |
| port/README.md | The online row: per-instance port offset, two copies on one PC, `B3_ONLINE_NETLOG` |
| PROGRESS.md | Dated line |

Scratch (not tracked): build/on3/ (runone.py, e1-e3 exploration scripts, ot1..ot25 runs, builds' logs);
build/port/deburn3_on3.exe. build/port/deburn3.exe was not touched. The port build used the shared build/port/obj
and build/port/data, as every portbuild does.

## Findings

- **Two instances need a port per peer, carried by the lobby.** The game addresses every peer on port 1000 and
  identifies senders by address alone.
  - Fix: `DBUDP` in VERS (client to server) and `DBUDPn` beside `ADDRn` (server to clients), mapped below CXNetLink.
  - Limit: two instances per address (pc-port-online.md "Peer UDP ports").
- **A joiner's link list was lost.** On the PC a joiner's links are up before it picks its car. Its first type 9
  message (the link table, posted on the lobby page's first frame) has its header reset one frame later, before the
  transmit pass. The posted copy stays, so the game never re-posts, and the host's START never appears.
  - What resets it was not found. It is not Func_FE410, by its marks.
  - Port fix: re-arm the list (ReArmLostPlayerLists).
- **The server must clear the lock bit on 'gsta'.** Otherwise the host's lobby page, in state 0xB with a locked
  record and its request done, unlocks the game and goes to state 0xC (the original's 0x9F115 branch), and the race
  never launches.
- **The game closes its lobby connection when the race starts.** The host's closes 1 s after 'gsta'. The server must
  keep that player in the started game and in the room, or the other sessions drop it.
- **Open:** the joiner does not launch, and leaves after ~1000 polls (fits CheckHostPresent 0x1B9FE0). How a guest
  launches was not traced. Next steps are in pc-port-online.md "Open: the joiner does not launch".
- **Compared with the decompiled session code:**
  - the START conditions: UpdateLaunchGame 0xA1560, UpdateNATData 0xA05B0, AllPeersReady 0x102730;
  - the link set-up: NetPollLobbyPeer 0xFD9A0 state 0 -> 1 -> 2, message 6 -> 3;
  - the receive path: Func_1B7EF0 / Func_1B7040, the reliable queue Func_1B80C0 / NetPeerStampStale;
  - the original's branch at 0x9F115, checked in the disassembly.

## Matching-side merge item (from on1; src/ not edited)

- **SocketLookupNew 0x2147A0** (src/eaonline/dirtynetxbox.cpp, NONMATCHING) ignores its argument and parses 0. The
  game's version parses its first argument, the peer's entry text (0x214806). The port's Crt_2147A0
  (port/online/eagaps.cpp) does it right. on3's peer lookups go through it, and the entry is `$000000017f000001`
  (the user record's A / R as BuddyHexFormat).

## Results

- **tools/onlinetest.py** (build/on3/ot25):
  - server OK: both sign-ins, created, B's 'gjoi', 'gsta';
  - signin OK; peers OK (UDP 41000 <-> 41010, about 1000 datagrams each way); players OK (both count 2);
  - race FAIL: A 29.0 s of race clock, 1800 steps; B none;
  - clean FAIL: B's script times out. There are no TRAP or CRASH lines.
- **Lobby server:** `python port/lobbyserver/build.py --test` gives 56/56 checks; `python tools/test_lobbytest.py`
  gives 8/8 OK.
- **Offline suite:** `python tools/porttest.py run --full --against baseline --exe build/port/deburn3_on3.exe` (log
  build/on3/porttest_full.log): **12/12 PASS, 99 EXACT** (87 s).

## Not done / next

- The joiner's launch (above), then a 30 s race on both sides. tools/onlinetest.py's `race` milestone checks it.
- After the race: rejoining the lobby. The game reconnects; the server sees a new session with the same name, and
  the old one has its away member.
- Three or more instances on one PC (per-instance bind addresses); internet play (public ports, NAT, libjuice):
  pc-port-online.md "Not yet for play across the internet".

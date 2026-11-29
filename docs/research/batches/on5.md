# on5: the profile's name online, races in a row, three players on one PC (2026-11-29)

Goal: the three items of the brief.
1. The online name is the profile's name, and the server's rule for a name in use is "append a number".
2. After a race, back to the lobby and race again: `tools/onlinetest.py --races 2`.
3. Up to 8 players on one address: `tools/onlinetest.py --players 3`.

**Result: all three reached.** Nothing is committed. src/ and include/ are untouched. Details are in pc-port-online.md
"The online name (on5)", "Online races in a row (on5)" and "Any number of players on one address (on5)".

## Findings

- **The gamertag shown and sent.**
  - The SDK takes the server's name from the 'auth' reply's NAME (LobbySessionOnReply 0x21B2A0) for 'pers' and every
    later record.
  - The game's CLobbyClient keeps the name it asked for: Login 0x1BA7E0 copies it to m_userName +0x3A8 and to
    m_gameName + 0x40. IsGameOwner and the player lists compare against m_userName.
  - So a renamed player needs the port to copy the server's name into CLobbyClient (at 0x57BCFC = g_netSession.m_lobby).
  - The SDK's own answer for a name in use is an 'auth' reply typed 'dupl' (session state 5, Xbox Live's "signed in
    elsewhere"). It is not used.
- **What the game does after an online race. It does not go back to the game lobby.**
  - RESULTS ("A Continue To Lobby").
  - The sign-in flow (C_vt_003AC170 at 0x5677A0, m_81 / m_82 set by CB3OnlineStage::Start 0x1A930) reconnects and signs
    in to EA again.
  - The stats screen (+0xBCD0) sends 'rank'.
  - Then FlowState170_Mode4 0x6E370 tears the session down (CNetSession::Func_FC9F0) and goes through kState_610 back
    to the sign-in state. That state is not logged in and its state0 is 0x18, so it shows **SELECT GAMERTAG** and
    waits.
  - Traced with the flow state peeked every second (build/on5/x4). "Lobby" here is the EA lobby.
  - The players sign in again, the host creates the game again, and the others join it.
  - Entering a room first shows the race's BURNOUT POINTS screens (g_screenMgr+0x37E0, flow_003.cpp).
- **Giving the game back on sign-in ('+who' G) breaks the game.**
  - The host's frontend leaves it ('gdel' FORCE=1).
  - A joiner crashes in NetPeerAssign 0x1B6BF0 on the torn-down session, through the lobby's player listener
    (NotifyPlayersChanged → Func_FD6B0 → LobbyPlayerCallback → Func_1B7D80; build/on5/x2/b).
  - So the server lets a returning player out of its old game instead. `--resume-games 1` keeps the other behaviour for
    experiments.
- **Every player closes its lobby connection at the start.** With on3's away rule, the game record was deleted as soon
  as everyone was racing ("everyone left during the race"). It now waits for them (`--away-timeout`, 900 s).
- **Three instances on one address.** The game keys peers by IPv4 alone (Func_1B7EF0). The server now gives each player
  a virtual address 127.219.x.y (from its user ident) in every record the game reads, with the real address and port
  in DBADDR(n) / DBUDP(n). The port layer maps one to the other both ways. This also covers two players behind one NAT
  later.

## Changes (not committed)

| File | What |
|---|---|
| port/online/xonline.cpp | PortOnlineName: the gamertag = g_playerNames[0] (0x4CFAD4) in the gamertag character set (letters, digits, spaces; Latin-1 accents folded), unless `[online] name` / `B3_ONLINE_NAME` overrides it; XOnlineGetUsers lists it. PortOnlineLobbyName / SetLobbyName. Peer map: virtual address → (real address, port), FindPeerByWire for received datagrams |
| port/include/port/online.h | PortOnlineName, PortOnlineLobbyName, PortOnlineSetLobbyName; `name` documented as an override; PORT_LOBBY_ADDRFIELD "DBADDR"; PortNetSetPeer(virtual, real, port, name) |
| port/src/eaonline/lobbyapi.cpp | PortLobbySignedIn: the 'auth' reply's NAME into CLobbyClient m_userName and m_gameName + 0x40 (log `the server signed us in as`); PortLobbyPeers: DBADDRn and the '+usr' rows (DBADDR / DBUDP); the player's own entries are skipped by the lobby name |
| port/lobbyserver/lobbyserver.cpp | Names: free_name (BURNOUT, BURNOUT2, ... within 15 characters; 'logn' only with no free number up to 99), name_taken (live sessions + players away in a started game, except the player's own instance), remembered_name (an instance keeps its last name), a new sign-in of the same instance replaces its old connection. After the race: a game whose members are all away waits `--away-timeout`; a returning instance is taken out of its old game (drop_away_member; HOST moves on, the last one deletes the game); 'gcre' replaces a stale started game of the same name; `--resume-games 1` = give the game back instead. Virtual addresses: game_addr, DBADDR(n) beside A / ADDRn, `--virtual-addrs 0` = on3's real addresses |
| tools/onlinetest.py | `--players N` (2-8 instances, NAMES, offsets 40000 + 10 i), `--races N` (forced finishes, RESULTS → SELECT GAMERTAG → sign in → Room 1 through BURNOUT POINTS → the host creates again, the joiners join 30 s later; the next race awaited by g_worldTime going back), `--profile-names` (milestone `names`), `--server-arg`; scripts split into BOOT / SIGNIN_ROOM / CREATE / JOIN; FLOWPEEKS (the sign-in flow's fields) |
| tools/lobbytest.py | The duplicate-name step: 'alpha' → alpha2; ADDR0 is the host's virtual address, DBADDR0 its real one |
| docs/research/pc-port-online.md | Plan item 5 done; the three on5 sections; corrections: the `name` setting, the server's name rule and flags, SYSFLAGS 0x10000 = ranked / 0x80000 = started, the on3 limit and the internet note (virtual addresses done) |
| docs/research/port-testing.md | onlinetest's on5 options |
| port/README.md | The online row (profile name, BURNOUT2, up to 8 on one PC, races in a row) and the server row (names, virtual addresses, the new flags) |
| PROGRESS.md | Dated line |

Scratch (not tracked): build/on5/ holds build1-3.log (portbuild), x1-x9 (onlinetest runs: x1-x4 exploration, x2 the
'+who' G crash, x3 was spoiled by an overlapping run, x5 the BURNOUT POINTS stop) and porttest_full.log. The only exe
built was build/port/deburn3_online.exe (plus build/lobbyserver/deburn3-lobby.exe). build/port/deburn3.exe was not
touched.

## Results

- `python tools/onlinetest.py --races 2 --profile-names` (build/on5/x7): **PASS**, every milestone.
  - Both signed in as BURNOUT / BURNOUT2, three times each (first sign-in, stats sign-in, sign-in for race 2), with the
    same names.
  - Both raced 29.0 s twice.
- `python tools/onlinetest.py --players 3` (build/on5/x8): **PASS**. Alpha, Bravo and Charlie (127.219.0.1-3 → UDP
  41000 / 41010 / 41020) each raced 29.0 s.
- `python tools/onlinetest.py` (2 players, 1 race; build/on5/x9): **PASS**, all six milestones. Alpha and Bravo
  raced 29.0 s each.
- Offline suite `python tools/porttest.py run --full --against baseline --exe build/port/deburn3_online.exe`
  (build/on5/porttest_full.log): **12/12 PASS, 99 EXACT** (91 s).
- Each scenario passed once. They were not repeated three times in a row, as on4's was.
- Lobby server: `python port/lobbyserver/build.py --test` gives 56/56; `python tools/test_lobbytest.py` gives 8/8 OK.

## Matching-side merge items (src/ not edited)

- **CLobbyClient slots 26 / 27** (0x1BB970 / 0x1BB980, include/cg1/lobbyclient.h, src/cg1/online/C_vt_003AC6F8.cpp):
  rename IsGameRanked / ClearGameRanked to **IsGameStarted / ClearGameStarted**. SYSFLAGS bit 19 (0x80000) is
  "started"; ranked is bit 16, per LobbyOnlineInfoCallback 0x1BBD90 (on4).
- **UpdateLaunchGame 0xA1560's comment** in src/frontend/online/C_vt_003ABF34.cpp ("a ranked game being set up
  (flags bit 19)") should say "the game has started".
- **PlayersChanged 0x1B98A0's comment** says "players' names". The compared string is each player's OPPARAM (+0x40,
  the car pick).
- **SocketLookupNew 0x2147A0** (src/eaonline/dirtynetxbox.cpp, NONMATCHING) ignores its argument and parses 0. The
  game's version parses its first argument, the peer's entry text (0x214806). The port's Crt_2147A0
  (port/online/eagaps.cpp) does it right. This is a behaviour bug (from on1).
- New: **FlowState170_Mode4 0x6E370's** comment could say what it does after the stats screen. Result 1 with no Live
  event tears the session down (Func_FC9F0) and returns to the sign-in state, which is SELECT GAMERTAG after a race.
  Its g_game +0x2E1D8 store is `g_game.quit` (0x4D5378, assets_001.cpp), for Live events 3 / 4 / 5.

## Open questions for the user

1. **After an online race on the Xbox, did you come back to SELECT GAMERTAG?** The port follows the original's code:
   RESULTS, "Continue To Lobby", signing in to EA, then SELECT GAMERTAG, then the XBOX LIVE menu, and the host creates
   the game again. Or did the game take you back to the game's lobby page with the same players?
2. On the Xbox, where did your own gamertag appear in the online screens?
3. A renamed player is "BURNOUT2" in the lobby's lists and the results, but SELECT GAMERTAG lists the profile's name
   (BURNOUT). Is that fine, or should the server's name appear there too?

## Not done / next

- Internet play: NAT traversal (libjuice), whose per-peer public ports fit the virtual-address map.
- The menu merge (plan item 6).
- Racing again **without** going back to SELECT GAMERTAG would need a change to the game's own flow (a whole-file
  override of C_vt_003AC170.cpp). It was not done: the port follows the original.

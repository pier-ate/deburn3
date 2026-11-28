# on1: the client side of online play in the PC port (2026-11-29)

Goal: from XBOX LIVE, the game opens TCP to a configurable lobby server and speaks Aries through the real
decompiled EA client. **Done:** XBOX LIVE > SELECT GAMERTAG lists the configured user. A signs in, the screen shows
CONNECTING TO EA, and a local listener logs the client's Aries requests. Details are in pc-port-online.md
"Client side (on1)" and in the answers to its open questions.

## Changes (not committed)

| File | What |
|---|---|
| tools/portbuild.py | src/eaonline/ is compiled into the port. port/lobbyserver/ is left out of the exe (on2's separate program) |
| port/online/offline.cpp | Reduced to the voice stub, LobbyRequestGetId, and forwarders for game-side names (LobbyApiGetInfo, LobbyApiDestroySession, XlUserGetLanguage, SessionHelper_210CC0) |
| port/online/xonline.cpp (new) | Online settings; XNet / XOnline functions under every name src/ uses; Xnet* socket wrappers (Winsock, BSD-shaped); PortNet* (the UDP port offset) |
| port/online/eagaps.cpp (new) | SDK functions not decompiled yet (BuddySockControl, socket idle callback, BuddyLookupResolve, NetConnPlugStatus, a simplified LobbyTrackerOnColumn); CRT, thread and kernel imports (`__imp_` aliases); the 9 net-session trap bodies; linker aliases for doubly named functions |
| port/include/port/online.h (new) | The config struct, the version tag, the PortNet* functions |
| port/src/cg1/online/C_vt_003AC7CC.cpp (new, partial override) | CXNetLink's bind / sendto / recvfrom go through PortNet* |
| port/src/eaonline/lobbyapi.cpp (new, partial override) | Version tag: LobbyApiCreate appends `DEBURN=1`; an '@dir' reply without it is refused |
| port/platform/settings.cpp | PortSettingsSave keeps sections it does not own (`[online]`) |
| port/README.md | A row for the online lobby server feature |
| docs/research/pc-port-online.md | Open questions answered, plus "Client side (on1)" (settings, design, version tag, first packets) |
| docs/research/pc-port.md | A note under "Traps left" |
| PROGRESS.md | Dated line |

Test helpers are in build/on1/ (not tracked): ariesdump.py (a logging listener that answers just enough of the
handshake), runport.py (one muted scripted run with porttest's environment in build/on1/runs/<name>), and the
xl1.txt / xl2.txt scripts.

## Results

- **With a server** (B3_LOBBY=127.0.0.1:21900, run xl2 / xl2f): sign-in, then CONNECTING TO EA. The listener log
  is build/on1/aries1.log:
  - conn 1 sends `@tic "RC4+MD5-V2"`, then `@dir "VERS=FLM/A1 SKU=FLAME SLUS=SLUS-FLAME LANG=en FROM= MID=$02db7f000001 DEBURN=1"`.
  - After the @dir reply, conn 2 sends `addr`, `skey`, `news "NAME=7"` and `sele "MYGAME=1 GAMES=1 ROOMS=1 USERS=1 MESGS=1 STATS=1 RANKS=0"`.
- **Server without the tag** (xl2n): the client refuses it and the game shows DISCONNECTED "This game cannot be
  played online at this time".
- **No server** (xl0 / xl0f): SELECT GAMERTAG shows only CREATE NEW ACCOUNT, as before. The game's UDP socket,
  which CXNetLink opens at boot, binds a free port.
- **Offline game:** `porttest.py run --full --against baseline --exe build/port/deburn3_on1.exe` gives 12/12 PASS,
  99 EXACT.
- The exe is build/port/deburn3_on1.exe (57 traps left, none on the lobby path). build/port/deburn3.exe was not
  touched. The build did use the shared build/port/obj and build/port/data, as every portbuild does.

## Findings

- **System Link does not exist in the game.** There is no broadcast and no LAN key, and the only transport is
  CXNetLink. LAN play is therefore ours to build, as a lobby server on the LAN.
- **UDP ports:** the game uses 1000 for races and 6000 for voice (not ported). 3074 belongs to XNet, not the game.
- **Host leaving mid-race:** the remaining players pick a new host in rank order (CNetSession 0xFCE80 / 0xFCD60)
  and the race continues.
- **No DNS needed:** NetConn's secure sign-in points the SDK's 'xmap' rule at XOnlineGetServiceInfo's address. The
  port returns the configured server there, and every lobby connect goes to it.
- **Behaviour bug in src:** SocketLookupNew 0x2147A0 (src/eaonline/dirtynetxbox.cpp, NONMATCHING) takes no argument
  and parses 0. The game's version parses its first argument, the peer's entry text (0x214806). The port's
  Crt_2147A0 does it right; the src fix is a matching-side merge item.
- **Version tag mismatch with on2:** on2's server defaults to `--tag DBPROTO=1` as a placeholder. The client sends,
  and requires back, **`DEBURN=1`** (PORT_LOBBY_TAG / PORT_LOBBY_PROTOCOL in port/include/port/online.h). The
  server must use DEBURN=1 and put it in its '@dir' reply.

## Not done / next

- The lobby conversation past 'sele' (login, rooms, games) is for on2's server; the client side is the real SDK.
- Two instances on one PC need per-peer port offsets. The offset is in each XUID, but PortNetSendTo adds only its
  own offset.
- Traps still left in the online code: buddy friends hook 0x21E590, RankQueryViewDone, ProtoHttpGet, Voip*,
  SslCertVerify (a '*' secure host only), LobbyAddDone, CBuddyClient::GetMessageA. The closed-socket free chain
  (0x41CFE8, a file static) is not freed.
- NAT traversal (libjuice) is a later stage.

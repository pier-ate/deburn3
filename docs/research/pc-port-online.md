# PC port: online play without EA's servers (plan, 2026-11-28)

Status: plan only, nothing built. Decision (user, 2026-11-28): **no cross-play with takedawn**. Its code base is a
different port of the same game, and mixed races could desync. Our builds must never join takedawn lobbies or
peers, and takedawn's must never join ours.

## What the game has

- **Race transport: plain UDP sockets.** `CXNetLink` (`src/cg1/online/C_vt_003AC7CC.cpp`, vtable 0x3AC7CC) calls
  `sendto` / `recvfrom` / `select` on a non-blocking UDP socket, port 1000 (`OpenSocket(1000)` in Connect state 4).
  Packets start with a parity byte (CheckPacketParity 0x1B5D90).
  - On the Xbox, the IPv4 addresses are XNet secure addresses. On a PC they can be real addresses.
  - Reliability, clock sync and the host are handled by the game's own session layer: `CNetSession`
    (0xFA4E0-0x1049A0, g_netSession 0x572980) and `CNetComms`. Both are already decompiled in `src/net/` and
    `src/cg1/online/`.
- **Lobby: EA's prebuilt "Aries" lobby library** (DirtySock family, non-LTCG region 0x210000-0x221000; never
  decompiled).
  - `CLobbyClient::OpenSession` 0x1BA970 connects to `xblburnout05.ea.com`, port 0x5532
    (`src/frontend/online/xblserver.cpp`).
  - Requests and answers are tagged text records: `NAME=`, `PORT=`, `TIME=`, `USER`, `SEED`, `OPPART%d`, ...
  - `CNetSession::ParseLobbyAddress` 0xFD760 turns the host's dotted address from the lobby into `g_lobbyAddr`.
- **Features tied to EA's services:**
  - friends: `Buddy*`, 49 traps;
  - leaderboards: `RankQuery*`, 11;
  - news: `ProtoHttp*`, 6;
  - voice: `Voip*`, 8.

  These stay offline.
- **What the port does today:** `port/online/offline.cpp` stubs the lobby and XNet calls as "not connected".
  XBOX LIVE ends at SELECT GAMERTAG with only CREATE NEW ACCOUNT, as the original does with no network. The
  session set-up and tear-down functions are still traps (`pc-port.md`, "Traps left": 9 net session rows).

## Approach

The game's own netcode is kept; rollback netcode (GGPO-style) is not planned.
- The simulation is not built to replay identically on every machine, which rollback needs: the port and the
  original already drift apart after about 10 s.
- Rollback would rewrite the game rather than preserve it.

1. **XNet / XOnline shim** (`port/online/`):
   - XNet calls map to host sockets.
   - A fake signed-in local user, with a name from settings (no accounts).
   - `XNetGetTitleXnAddr` returns a real address.
   - The game's ports (1000 and so on) move by a fixed offset, configurable, chosen apart from takedawn's +30000.
   - Fill in the 9 net-session traps.
2. **Lobby client:** the EA library functions the game calls, decompiled without byte matching (port code, so
   matching is not required) into `port/online/`.
   - This keeps the records, callbacks and error codes the game's screens expect.
   - Start with LobbyApi / LobbySession / LobbyList / LobbyTracker / TagField* / NetConn* / XlUser*, which
     `offline.cpp` stubs today.
3. **Lobby server:** our own small server that speaks the Aries requests the game sends.
   - takedawn's MIT `tools/lobby/aries_server.c` is a reference for the request set (`addr`, `sele`, `gcre`,
     `gsea`, `gjoi`, `gset`, `gsta`, `gdel`, `glea`, `mesg`; pushes `+gam` / `+usr` / `+ses` / ...).
   - Credit it if any of its code is reused.
   - Every client record must carry a version tag (build / protocol id). The server rejects any client without
     it, and the client refuses any server without it. This rules out takedawn clients and servers both ways.
   - Default server: none built in. The address comes from settings, plus a local / LAN mode.
4. **NAT traversal: [libjuice](https://github.com/paullouisageneau/libjuice)**.
   - LGPL-2.1 C library: ICE with STUN, plus TURN relay through an open TURN server (coturn, BSD).
   - The lobby carries the ICE candidates between peers.
   - Once connected, the game's UDP datagrams travel over the libjuice connection. `CXNetLink`'s socket calls go
     through the shim, so `src/` is not changed.
   - Link it dynamically, as LGPL requires.
5. **Testing:**
   - A local lobby server, two port instances on one PC, then two machines.
   - porttest scenes for an online race start (both instances' state must agree), muted as usual.
   - No connection to any public server during automated runs.

## Open questions

- How System Link finds other consoles on the original: a LAN mode of the EA library, or the game's own code?
  pc-port.md notes System Link is not reachable with one pad on either side. This decides whether LAN play
  is the game's own path or ours.
- Which of the original's UDP ports (1000, 3074 VDP, 6000) the game itself uses. takedawn lists all three.
- If the host leaves mid-race, does the original pass the host role to another player, or end the race?

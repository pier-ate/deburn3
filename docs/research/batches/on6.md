# on6: NAT traversal with libjuice (2026-11-29)

Goal: two players behind home routers can race. The game's UDP race datagrams travel over one libjuice ICE
connection per remote player; signalling, STUN and an optional TURN relay go through our lobby server.

**Result: done and tested on this PC** (loopback; two real machines are for the user, pc-port-online.md "Testing across
two machines and routers"). Nothing is committed. src/ and include/ are untouched; the EA client (src/eaonline/) is
not touched either. Design and results: pc-port-online.md "NAT traversal (on6)" and "Running the server on Linux".

## Findings

- **libjuice is MPL 2.0, not LGPL-2.1** (the plan and brief said LGPL). The pinned v1.7.5 LICENSE and every source
  header say MPL 2.0 (it changed licence at v1.0). File-level copyleft: our code is unaffected; ship the MPL text and
  point to the unmodified source. It is still linked into the port as its own DLL (juice.dll), as asked; the server
  compiles the same files in statically. Notices: pc-port.md "libjuice (on6, MPL 2.0)", LICENSE.libjuice.txt copied
  beside the exe.
- **CXNetLink::RecvFrom 0x1B6310 polls with `select()`** before `recvfrom`, so datagrams arriving over ICE need a
  `select` hook too (port/src/cg1/online/C_vt_003AC7CC.cpp maps it to PortNetSelect).
- **Signalling channel: a second TCP connection written by port code**, to the lobby's own host and port. It leaves
  the EA client's connection (and its strict reply pairing) alone and survives the game closing its lobby connection
  at race start. The server hands a token in the 'auth' reply (DBNAT); the SDK ignores the field.
- **Forced relay on one PC needs distinct local addresses.** TURN permissions are per IP address, so with every
  instance on the same address the first `--nat relay` run still picked a direct srflx/prflx pair. onlinetest now binds
  each instance's agents to its own loopback address (`B3_ONLINE_NAT_BIND=127.0.0.11`, .12, ...); then relay/relay.
- On this machine ICE picked the LAN IPv6 host addresses for two instances on one PC (libjuice never uses loopback
  host candidates): the direct path wins as intended.

## Changes (not committed)

| File | What |
|---|---|
| port/online/nat.cpp (new) | The NAT layer: signalling thread (TCP to the lobby server, 'dbnh' hello, 'dbsg' offer / answer / cand / done, 'dbpg' keep-alive), one libjuice agent per peer (lower virtual address offers; re-offer with a new SID after 8 s, 30 s after 5 tries), received-datagram queue, relay-only filtering, logs; juice.dll checked with LoadLibrary (missing = plain sockets) |
| port/online/xonline.cpp | `nat` setting (`B3_ONLINE_NAT`), PortNetSetPeer registers / forgets ICE peers, PortNetSendTo goes over ICE when connected (relay: drops until then), PortNetRecvFrom hands ICE datagrams out first, PortNetSelect, the race socket remembered at bind |
| port/include/port/online.h | `nat` in PortOnlineConfig, PortNetSelect, PortNat* API, PORT_LOBBY_NATFIELD "DBNAT" |
| port/src/cg1/online/C_vt_003AC7CC.cpp | `#define select PortNetSelect` in the partial override |
| port/src/eaonline/lobbyapi.cpp | PortLobbySignedIn passes the 'auth' reply's DBNAT to PortNatSignedIn |
| port/lobbyserver/lobbyserver.cpp | DBNAT token per sign-in; ConnKind::Signal ('dbnh' → ADDR / STUN / TURN / temporary TURN credentials; 'dbsg' forwarded by virtual address, 'nopr' if absent; 'dbpg'); juice_server STUN (+ TURN with `--turn 1`) on `--stun-port` (default the TCP port's number); `--turn-ports`, `--turn-quota`; version string "deburn3-lobby 1 (on6)" |
| port/lobbyserver/build.py | Compiles libjuice's C sources into the server (cl on Windows; $CC / cc + $CXX elsewhere, -pthread), fetching the pin if missing; `--no-juice` |
| tools/portdeps.py, tools/portdeps.lock | libjuice v1.7.5 pin (sha256 de03feb...), `ensure(names=...)`, `build_juice()` → build/port/deps/juice/juice.dll + .lib + LICENSE.libjuice.txt; include path, lib, runtime copies |
| tools/portbuild.py | build_juice before the link (and in the no-asm link), `/DELAYLOAD:juice.dll` |
| tools/onlinetest.py | `--nat auto\|off\|relay` (default auto), milestone `nat`, `ice_peers` / `ice_rx` per instance, relay: server `--turn 1` + per-instance `B3_ONLINE_NAT_BIND`; `udp_rx` counts ICE datagrams too |
| tools/lobbytest.py, tools/test_lobbytest.py | `auth_rec` kept; new `test_nat_channel` (DBNAT, dbnh, dbsg forward, nopr, bad token, STUN binding answered) |
| docs/research/pc-port-online.md | Plan item 4 done (licence corrected); "NAT traversal (on6)" (design, settings, logs, results, testing across two machines), "Running the server on Linux" (build, dependencies, ports, systemd unit); internet notes updated |
| docs/research/pc-port.md | libjuice licence obligations |
| docs/research/port-testing.md | onlinetest `--nat` |
| port/README.md | online row (NAT traversal, `nat`, B3_ONLINE_NAT / NATLOG) and server row (signalling, STUN / TURN, Linux) |
| PROGRESS.md | Dated line |

Scratch (not tracked): build/on6/ (build1-2.log, onlinetest runs t1-t6 with *.out, porttest_full.log, wsl*.log, linux/
and linuxclean/ for the Linux builds, buildjuice.py). The only exe built was build/port/deburn3_online.exe (plus
build/lobbyserver/deburn3-lobby.exe and the Linux build/lobbyserver/deburn3-lobby). build/port/deburn3.exe was not
touched.

## Results

| Test | Result |
|---|---|
| `python tools/onlinetest.py --nat auto` (build/on6/t1) | PASS, 7/7 milestones; pairs host/prflx and host/host |
| `--nat auto --players 3` (t5) | PASS; all three pairs over ICE, >= 1000 datagrams received over ICE each |
| `--nat relay` (t3; t2 = the failed first try without per-instance addresses) | PASS; relay/relay on both sides through deburn3-lobby's TURN |
| `--nat off` (t4), `--nat off --players 3` (t6) | PASS; no agents, no NAT lines |
| `python tools/porttest.py run --full --against baseline --exe build/port/deburn3_online.exe` | 12/12 PASS, 99 EXACT (91 s) |
| `python port/lobbyserver/build.py --test` (Windows) | 56/56 |
| `python tools/test_lobbytest.py` (Windows) | 9/9 OK |
| WSL Ubuntu 24.04.2, g++ 13.3, in the tree: `python3 port/lobbyserver/build.py --test && python3 tools/test_lobbytest.py -v` | 56/56; 9/9 OK, none skipped (STUN + TURN on, the STUN binding answered) |
| WSL, clean copy (git archive HEAD of port/lobbyserver + the four tools, overlaid with the changed files, in build/on6/linuxclean) | 56/56; 9/9 OK; libjuice fetched from GitHub on Linux, sha256 checked, compiled with cc |

t1 ran on the first on6 build; the later change (per-instance bind address, no STUN server in relay mode) only
touches relay mode and the test variable. Each scenario was run once.

## Open / next

- Two real machines behind real routers (the user): pc-port-online.md "Testing across two machines and routers" says
  what to set and which log lines to read.
- A peer whose ICE path drops mid-race falls back to the plain socket in `auto` (useless across the internet) until a
  new offer connects; not tested.
- Optional later: a fixed local UDP port for the agents (libjuice's mux mode) for players who forward ports; IPv6 is
  used when present (seen on this PC) but not tested across machines.
- Matching-side merge items: none new.

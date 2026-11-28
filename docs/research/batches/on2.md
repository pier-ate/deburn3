# on2: our own lobby server for deburn3 (2026-11-29)

**Result.** `port/lobbyserver/` holds `deburn3-lobby`, a standalone C++17 server that speaks the EA Aries lobby
protocol the game's decompiled client uses.
- **Builds:** VS 2022 cl x64 with no warnings at /W4, and g++ in WSL Ubuntu with no warnings at -Wall -Wextra.
- **Tests:** the codec tests pass (56 checks), the Python unit tests pass, and the two-player scenario passes against
  both the Windows build and the Linux build.
- **Documentation:** the protocol is written up in pc-port-online.md, "Lobby protocol (on2)", and the server in
  "Lobby server (on2)".
- **Scope:** nothing in src/ or include/ changed, nor in on1's areas (port/online/, port/platform/,
  tools/portbuild.py). Nothing is committed.

## Files

| file | what |
|---|---|
| port/lobbyserver/lobbyserver.cpp | the server: sessions, rooms, games, chat, pings, limits, config, logging |
| port/lobbyserver/tagfield.h | the record codec, with TagFieldFind / GetString / GetNumber / GetFlags / GetAddress / SetString semantics |
| port/lobbyserver/aries.h | the 12-byte header framing |
| port/lobbyserver/codec_test.cpp | the C++ codec and framing unit tests (`build.py --test`) |
| port/lobbyserver/build.py | the build: vswhere → cl x64 + ws2_32 on Windows, or `$CXX` / c++ / g++ / clang++ elsewhere |
| tools/lobbytest.py | Python test client: emulates the client's connection sequence and its pending-request bookkeeping; runs the scenario |
| tools/test_lobbytest.py | Python codec unit tests, the scenario with and without the tag, and a ping / idle-timeout test |
| docs/research/pc-port-online.md | "Lobby protocol (on2)" and "Lobby server (on2)" |
| port/README.md | a row for the lobby server |

## Findings (details in pc-port-online.md)

**The connection needs no cryptography.**
- The lobby connection is plain TCP. ProtoSSL is used with `iSecure = 0` because the game's host name has no `*`.
- The EaSec RC4 + MD5 packet layer is switched on only by a 0x54-byte '@tic' ticket from the redirector. Our
  server sends none.
- PASS is "ciphered" with the redirector's MASK. The server ignores it.
- So no TLS work is needed.

**Login handshake.**
1. Redirector: '@tic' "RC4+MD5-V2", then '@dir' with the VERS record. The server answers ADDR / PORT / SESS / MASK.
2. The client reconnects by address and sends 'addr', 'skey' and 'news' NAME=7. It needs a 'skey' reply and a
   'news' reply **typed 'new7'**, which carries the conf record.
3. 'sele'.
4. 'auth' GTAG=… (the VERS fields are merged in). The reply carries NAME, ADDR and PERSONAS.
5. 'pers'. The reply carries PERS and LKEY.
6. '+who' with I != 0 and G = 0 ends the login.
7. 'sviw'.

**Rules the server must keep.**
- **Every request gets exactly one reply of its kind, in send order.** LobbyApiReqPop pairs a reply only with the
  OLDEST pending request. An unanswered head times the client out after 30 s, and that includes 'mesg' and 'rept',
  which have no callback.
- **The server must talk at least every 60 s**, or the client logs out with 'time'. Hence the '~png' REF pings.
- **A reply typed 'auth' always logs the client out.**

**Game data the client needs.**
- **Room list.** Only rooms with F bit 3 ('C') appear: CLobbyClient filters list slot 0 with LobbyEntryIsBuddy,
  `flags & 8`.
- **Own game.** The game must be in list slot 5 ('+agm': the games of our room, and our own) with our name among
  its OPPOn. '+who' G must be set within 200 polls, or the client leaves the game by itself.
- **Host address.** It reaches the joiners as the host player's ADDRn in the game record. '+who' A becomes
  g_lobbyAddrText, the game's own address.
- **Chat echo.** The game shows no local echo of its chat, so the server echoes each line with F bit 21 set, which
  also keeps the byte messages ('mesg' ATTR bit 27) from queueing on the sender.
- **Empty XBOX_REMAP.** The conf record carries an empty XBOX_REMAP; without the field the client would install
  EA's own address remap list.

## Assumptions and items left open

- **Version tag.** The tag is one configurable `NAME=VALUE` field of the VERS record, checked in '@dir' and
  'auth' / 'acct'. The default is on1's `DEBURN=1`, taken from "Client side (on1)" once it appeared.
  - A refused client gets a '@dir' with DOWN and no ADDR (the game's 'down' error), or an 'auth' reply typed 'auth'.
  - The server echoes the tag in '@dir', in 'auth' and in the conf record, so the client can refuse servers without it.
- **Name in use.** A taken name is refused with 'logn'. It has its own text (ErrorTextId -6 → 0x45B), but that
  text has not been read. 'dupl' would put the session into state 5, a path the screens may not handle.
- **Host leaving.** The host leaving or disconnecting hands HOST to the next member. on1 found that the game
  migrates the race host itself, and a deleted game would make every member leave. 'gdel', and the last player
  leaving, delete the game.
- **Stats and ranks.** 'cate' and 'sdta' are answered 'uviw' (unknown view). 'cate''s reply handler 0x219B40 is not
  decompiled, so an empty success there could not be shaped safely.
- **Not provided:** the buddy server, MADDR (XNet addresses), and answers to the client's EaCacheStart QoS ping of
  the server address (0x2268A0, on1's socket layer).
- **Port build.** tools/portbuild.py (on1's) already excludes port/lobbyserver/ from the exe. A hook that also runs
  `port/lobbyserver/build.py` with the port build is a merge item for on1 or the coordinator; this batch did not
  edit portbuild.py.
- **Not tested yet:** the real game against the server. That waits for on1's client side.

## Commands

```sh
python port/lobbyserver/build.py --test          # build + 56 codec checks
python tools/test_lobbytest.py                   # 8 tests, ~35 s, loopback only
python tools/lobbytest.py -v                     # the scenario with a packet trace
build/lobbyserver/deburn3-lobby --help
```

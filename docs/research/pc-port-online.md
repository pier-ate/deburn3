# PC port: online play without EA's servers (plan, 2026-11-28)

Status: built (sections on1 to on6 below): our own lobby server, races of up to 8 players and NAT traversal; the top-level README says what is tested.
Decision (user, 2026-11-28): **no cross-play with takedawn**. Its code base is a
different port of the same game, and mixed races could desync. Our builds must never join takedawn lobbies or
peers, and takedawn's must never join ours.

## What the game has

- **Race transport: plain UDP sockets.** `CXNetLink` (`src/cg1/online/xnetlink.cpp`, vtable 0x3AC7CC) calls
  `sendto` / `recvfrom` / `select` on a non-blocking UDP socket, port 1000 (`OpenSocket(1000)` in Connect state 4).
  Packets start with a parity byte (CheckPacketParity 0x1B5D90).
  - On the Xbox, the IPv4 addresses are XNet secure addresses. On a PC they can be real addresses.
  - Reliability, clock sync and the host are handled by the game's own session layer: `CNetSession`
    (0xFA4E0-0x1049A0, g_netSession 0x572980) and `CNetComms`. Both are already decompiled in `src/net/` and
    `src/cg1/online/`.
- **Lobby: EA's prebuilt "Aries" lobby library** (DirtySock family, non-LTCG region 0x210710-0x2276E9;
  decompiled since then, `src/eaonline/`).
  - `CLobbyClient::ConnectToServer` 0x1BA970 connects to `xblburnout05.ea.com`, port 0x5532
    (`src/frontend/online/connecting.cpp`).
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
4. **NAT traversal: [libjuice](https://github.com/paullouisageneau/libjuice)**. **Done (on6):** "NAT traversal
   (on6)" below. Correction: libjuice is **MPL 2.0** (since v1.0), not LGPL-2.1.
   - C library: ICE with STUN, plus TURN relay (on6: our own lobby server's built-in juice_server, not coturn).
   - The lobby carries the ICE candidates between peers.
   - Once connected, the game's UDP datagrams travel over the libjuice connection. `CXNetLink`'s socket calls go
     through the shim, so `src/` is not changed.
   - Link it dynamically, as LGPL requires.
5. **Next, the online name (user, 2026-11-29):** the signed-in account's gamertag should be the name of the
   profile the player started the game with, not a separate setting.
   - The name is g_playerNames[0] (0x4CFAD4, UTF-16; up to 8 characters, default "BURNOUT"; profile/records.cpp).
   - `[online] name` / `B3_ONLINE_NAME` become overrides only: tests use them, and so does a player whose name is
     taken on the server.
   - Two players who kept the default "BURNOUT" would collide, because the server refuses duplicate names. That
     needs a rule: a number suffix from the server, or a prompt.
   - **Done (on5):** "The online name (on5)" below. The server appends a number (BURNOUT, BURNOUT2, ...).
6. **Later, menus (user, 2026-11-29):** merge the main menu's MULTIPLAYER (split screen) and XBOX LIVE (online)
   into one MULTIPLAYER entry. It opens a LOCAL / ONLINE choice, and each leads into the game's existing flow for
   that mode. This is PC-only menu work, done after online play works.
   - **Done (mm1):** pc-port.md "MULTIPLAYER: LOCAL / ONLINE (the merged main menu)"; `[gameplay] classic_menu = 1`
     (B3_CLASSIC_MENU) brings the original XBOX LIVE row back.
7. **Testing:**
   - A local lobby server, two port instances on one PC, then two machines.
   - porttest scenes for an online race start (both instances' state must agree), muted as usual.
   - No connection to any public server during automated runs.

## Lobby protocol (on2)

(on2, 2026-11-29.) What the game's lobby client sends and expects, read from the decompiled client: the transport
`src/eaonline/protoaries.cpp`, the pump and requests `src/eaonline/lobbyapi.cpp` (LobbyApiUpdate 0x217360,
LobbyApiRequest 0x216500), the login `src/eaonline/lobbysession.cpp`, the lists `lobbylist.cpp`, the stats views
`lobbytracker.cpp`, the codec `tagfield.cpp`, and the game's own lobby object CLobbyClient
(`src/cg1/online/lobbyclient.cpp`, `rankresults.cpp`, `lobbyservices.cpp`), which builds every record the screens send.
takedawn's server was not consulted; nothing in it is reused. Our server implementing this is
`port/lobbyserver/` (see "Lobby server (on2)" below).

### Transport: plain TCP

- **Packets.** A 12-byte big-endian header {kind (4cc), type, size} and then a payload. The size counts the header.
  Text payloads are sent with their NUL. A packet under 12 or over 0x8000 bytes drops the connection.
- **Type field.** In requests it is 0. In replies it is 0 for success, or an error 4cc ('logn', 'ugam', ...). The
  error 4ccs are the keys of LobbyTranslateError 0x1BCA20, which maps them to the codes the screens show
  (CNetSession::ErrorTextId 0xFE7D0).
- **Pseudo-packets.** Kind -1 / type -1 means "connected", and kind -1 / type 0xFEFEFEFE means "connection lost".
  ProtoAries makes them up locally; they never travel on the wire.
- **No SSL.** The lobby connection is ProtoSSL with `iSecure = 0`, which is a plain socket (SslConnect 0x224240,
  SslReset). The secure path is taken only for a host name that starts with `*`. The game passes
  `"xblburnout05.ea.com"`, port 0x5532 = 21810 (CLobbyClient::ConnectToServer 0x1BA970 from
  COnlineScreen3ABE44::StartConnect 0x962C0), so it is never taken.
- **No packet cipher.** ProtoAries also has a packet cipher, EaSec: RC4 both ways plus an 8-byte MD5 trailer. It is
  switched on only when the redirector answers '@tic' with a 0x54-byte ticket (ProtoAriesSetKey 0x2215D0; the next
  ProtoAriesConnect then sends '?tic' and keys the cipher).
- **Our server.** It never answers '@tic', so the whole conversation is plain TCP with no cipher.
- **Password field.** `PASS` is still "encrypted" with TagFieldSetCrypt under the redirector's `MASK`, or with RC4
  under a 'skey' reply's SKEY. Our server sends no SKEY and ignores PASS.

### Records

- **Format.** Fields `NAME=value` (or `NAME:value`), separated by any character up to and including the space.
  The client writes '\n'. The 'sele' request is the one exception: the game writes it as a space-separated literal.
- **Names.** Field names compare case-insensitively. The name must start the record or follow a separator.
- **Values.**
  - A value that contains a space is written in double quotes.
  - The characters < 0x20, 0x7F, `= " : % ^` are written as `%xx`.
  - `^` starts 7-bit packed binary, and `$` starts hex (SKEY, XUID, PASS).
  - An unquoted value runs to the end of the line. In the 'sele' record `STATS` therefore reads "1 RANKS=0", but
    TagFieldGetNumber stops at the digits.
- **Numbers.** Decimal: SYSFLAGS 0x40140 is sent as `262464`.
- **Flags.** Letters: bit n is `"@ABCDEFGHIJKLMNOPQRSTUVWXYZ0123"[n]`.
- **Addresses.** Dotted decimal.
- **Times.** Decimal seconds since 1970; TagFieldGetTime also reads `yyyy.mm.dd hh:mm:ss`.

### Rules the server must keep

1. **Answer every request, in order.**
   - The client pairs a reply with its OLDEST pending request, and only when the kinds are equal
     (LobbyApiReqPop 0x215AC0).
   - An answer the client cannot pair leaves that request at the head of the queue. Once the head has waited
     30 s, the client logs out with 'time'.
   - So even 'mesg', 'rept' and requests the server does not know get a reply. Unknown requests get type 'bogu'.
   - Requests the client sends without a pending record: '@tic', '@dir', 'addr', 'skey' and the '~png' echo.
     Their replies (where there is one) are not paired.
2. **Send something at least every 60 s.** Every packet moves the client's deadline to now + 60 s. Past the
   deadline it logs out with 'time'. The server pings with `~png REF=<seconds>`. The client echoes the record with
   TIME = its own ping result added, and sets its server clock from REF.
3. **Never type a reply 'auth'** except to throw a client out: any reply typed 'auth' logs the client out
   (LobbyApiUpdate).

### Login handshake, in order

1. **Redirector.** OpenSession → LobbySessionSend state 1 → LobbyApiConnect(name, 21810, timeout 15000)
   ('init' → 'rdir').
   - On connect, the client sends `@tic "RC4+MD5-V2"` and then `@dir` with its VERS record:
     `VERS=FLM/A1 SKU=FLAME SLUS=SLUS-FLAME LANG=<en|fr|..> FROM= MID=<machine id>`. The record is built by
     CLobbyClient::Func_1B9480 0x1B9480, and the version tag goes here (see below).
   - The server answers `@dir`: ADDR (dotted) and PORT of the lobby server, SESS (a number, sent back as MASK) and
     MASK (the PASS cipher key).
   - The client disconnects and connects to ADDR:PORT by address. DIRECT is not usable: LobbyApiConnect clears the
     address, so without ADDR the client gives up.
   - A `@dir` without ADDR makes the client raise 'disc' 'down' with the DOWN text (a kind-3 event).
   - Our server is redirector and lobby on one port. ADDR is the address the client reached it at, or
     `--public-addr`.
2. **Lobby connection.** On connect the client sends, unanswered except for the last two:
   - `addr`: ADDR = its local address ('ladr' from the redirector connection), PORT = its local TCP port;
   - `skey`: `SKEY=$5075626c6963204b6579` ("Public Key" in hex);
   - `news NAME=7` (registered, with LobbyApiConfigCb as the callback).

   The state is now 'skey'. The server answers:
   - **'skey' type 0.** Any SKEY in it becomes the 16-byte PASS key; ours sends none. The state becomes 'idle'.
   - **'news' type 'new7'.** The reply's type is 'new0' + NAME, and LobbyApiConfigCb keeps the text only for
     'new7'. The payload is the **conf** record, which LobbyApiGetRecord('conf') returns:
     - BUDDY_SERVER / BUDDY_PORT: the buddy server (GetBuddyServer 0x1BA780);
     - TOSAC_URL and NEWS_URL: format strings with the language;
     - XBOX_REMAP: the address remap list, read by LobbyRemapInit 0x21AEB0. When the field is missing, EA's own list
       `10.40.0.0 255.255.0.0 45410000,159.153.224.0 255.255.240.0 45410000` is used. Ours sends an empty
       XBOX_REMAP, so no remap is installed.

   Then the client raises kind-3 'conn'.
3. **'sele'.** 'conn' moves the session to state 2. Its callback (LobbySessionCallback 0x1BA900) sends
   `sele MYGAME=1 GAMES=1 ROOMS=1 USERS=1 MESGS=1 STATS=1 RANKS=0`.
   - Reply: type 0 with MORE, SLOTS and STATS (STATS != 0 = server stats wanted).
   - Our server also pushes the room list (`+rom`) and `+sst` here.
4. **'auth'.** The player picks a gamertag: CLobbyClient::Login 0x1BA7E0 → LobbySessionSend state 2. The request
   is `auth`, and LobbyApiRequest merges the VERS record in front of the caller's fields. The fields are:
   - from the VERS record: VERS SKU SLUS LANG FROM MID, plus the tag;
   - `GTAG=<name>`;
   - from LobbySessionAddInfo: XUID MID (8 bytes in hex), PURCHBAN, XFLAGS and MAC;
   - PASS (`$` + the cipher of an empty password) and MASK.

   The replies:
   - **Success: type 0** with NAME (the user name, also used as GTAG by 'pers'), ADDR (the client's address as the
     server sees it), PERSONAS (up to four names, comma-separated) and an optional CPAT.
   - **Codes with their own meaning:**
     - 'tosa' / 'shar': the terms-of-service / sharing prompts (session states 3 / 4, answered with TOS / SPAM);
     - 'dupl': session state 5.
   - **Any other code fails the login**, with LobbyTranslateError's text. Ours uses 'logn' for a name in use and
     'inam' for a bad name.
5. **'pers'.** The client sends `pers GTAG=<NAME> [CDEV] XUID MID PURCHBAN XFLAGS MAC`. The reply, type 0, carries
   PERS (our persona), NAME and LKEY; LobbyLoginCallback copies LKEY to CLobbyClient +0x2C4 (`m_gameList`). The session reaches
   state 6, logged in.
6. **'+who'.** ProcessLoginState 0x1B9C80 waits for a `+who` record with I != 0 (our user id).
   - Its A field (our public address) is copied to CLobbyClient +0x3FC = g_lobbyAddrText 0x57C0F8, which
     CNetSession::ParseLobbyAddress 0xFD760 turns into g_lobbyAddr.
   - G = 0 finishes the login. With G != 0 (still in a game) the client sends `gget IDENT=G`, and then a 'move' into
     the game's ROOM.
7. **'sviw'.** The stats view: LobbyTrackerSetView "PS2" sends `sviw VIEW=PS2`.
   - Reply type 0 with N = the column count, plus NAMES / DESCS / PARAMS / WIDTHS. Ours sends N=0, an empty view.

### Requests after login

| request | sent by | fields | reply (type 0 unless noted) | pushes |
|---|---|---|---|---|
| `move` / `room` | SelectRoom 0x1BC150, MoveToLobby 0x1BD5F0 (empty), ProcessLoginState | IDENT (or NAME, looked up in the room list) | IDENT COUNT NAME FLAGS of the room entered, LIDENT LCOUNT of the room left; 'urom' unknown room | `+who`, then `+usr` rows of the new room, `+agm` games it sees |
| `gcre` | CreateIdentGame 0x1BAAF0 (online_002.cpp) | NAME PASS PARAMS ("9 ints,") MINSIZE=2 MAXSIZE SYSFLAGS=0x40140 ROOM | IDENT NAME (LobbyIdentCallback: IDENT = the game the client then waits for) | `+who` G, `+agm` |
| `gsea` | StartListGames 0x1BB1E0 | START COUNT [ROOM] [ASYNC] | COUNT (DispatchListDone 0x1B9C10 waits until list slot 4 holds COUNT games) | `+gam` × COUNT |
| `gjoi` | Join 0x1BAD70 (slot >= 0) | NAME PASS USERPARAMS ("a,b,c,") | NAME | `+who` G, `+agm` |
| `gset` | SetGameParams 0x1BC3A0, Join (slot < 0), CreateGame 0x1BC480, Lock/UnlockGame 0x1BD8F0/0x1BD870, ClearGameRanked, Func_1BC900 (KICK) | NAME + USERPARAMS (own params) / SYSFLAGS / PARAMS ROOM MAXSIZE MINSIZE PASS / KICK | empty | `+agm` |
| `gsta` | StartGame 0x1BB920 (reply ignored) | NAME | empty | `+ses` (kind-4 'play', decoded like a game into g_lobbyPlayInfo) |
| `glea` | SendGameLeave 0x1B9970, LeaveGame 0x1BD550, Func_1BAF70 | NAME FORCE / FORCE_LOCK | empty; LobbyGameCallback 0x1BAF10 also takes 'join' and 'ugam' as done | `+who` G=0, `+agm` |
| `gdel` | LeaveGame / Func_1BAF70 (the owner) | NAME FORCE | empty | `+agm` without NAME (removed) |
| `gget` | ProcessLoginState, LobbyOnlineCallback | IDENT | the game record (LobbyRoomCallback reads ROOM) | |
| `mesg` | SendChat 0x1BC820 (ATTR 0x40000008, +0x80 in a game), SendBytesChat 0x1BB9F0 (ATTR 0x8004080, TEXT "n,b0,b1,..,"), Func_1BC900 (PRIV, ATTR 0x20014008 = kicked notice) | TEXT ATTR [PRIV] | empty (registered with no callback: must still be answered) | `+msg` |
| `onln` | QueryOnline 0x1BBD20 | PERS | G (game, 0 = none; < 0 = error 'ugam') RI RM | |
| `lost` | FindUserByName / ByMail | NAME / MAIL | success or 'uusr' | |
| `rank` | SubmitRanking 0x1BD420 | WHEN REPT AUTH VENUE NAMEn TEAMn WEIGHTn + results | empty | |
| `rept` | ReportPlayer 0x1BD630 (no callback) | PERS TYPE | empty | |
| `news` | RequestNews 0x1BC250 | NAME=n | type 'new0'+n (anything else = failure) | |
| `acct` | RegisterAccount 0x1BA310 (EA account form) | NAME PASS MAIL BORN GEND ... + VERS fields | NAME; 'dupl' + OPTS = five suggested names | |
| `sviw` / `sdta` | LobbyTracker | VIEW / PERS SLOT | N=0 / 'uviw' | |
| `cate` / `snap` | RankQuery (leaderboards) | VIEW / CHAN SEQN ... | 'uviw' / CHAN SEQN RANGE=0 CC=0 FC=0 (an empty list) | (`+snp` rows) |

### Push records (LobbyApiUpdate, type 0)

- **`+who`: our own user record** (LobbyApiUserDecode 0x217070), the 'self' record.
  - User fields: I (id), N (name), F (flags), A (address), LA (LAN address), R, G (game, 0 = none), P (persona), and
    S X AT CL LV MD WT WI US HW RP MA.
  - Room fields: RI / RT / RM / RF = our room's id, count, name and flags. An RI other than the current room counts
    as a move (LobbyApiMoved 0x215F10: lists 1 and 5 are cleared).
  - CheckSelfPresent 0x1B9AD0 needs G != 0 within 200 polls of joining.
- **`+rom`: a room of list slot 0**, with I N H D F A T (users) L.
  - **F must have bit 3 ('C')**: CLobbyClient filters the room list with LobbyEntryIsBuddy 0x1BBB20 (`flags & 8`).
  - F bit 16 marks the room private ("No").
  - A row without N removes the room.
- **`+pop`: room populations**, Z = "room,count,room,count".
- **`+usr`: a user of our room** (list slot 1), with the user fields plus T (the room's count). F bit 21 ('U') marks
  our own row, which is then copied to 'self'. A row without N removes the user.
- **`+agm` and `+gam`: games.** `+agm` fills list slot 5: the games of our room and our own game. CheckJoined
  0x1B9EE0 and CheckSelfListed 0x1BA050 look for our game there. `+gam` fills list slot 4 with search results.
  - Decoded by LobbyApiGameDecode 0x216810: IDENT NAME HOST (the owner) PARAMS ROOM CUSTFLAGS SYSFLAGS COUNT MINSIZE
    MAXSIZE NUMPART SEED WHEN AUTH.
  - Per player i < COUNT: OPIDi, OPPOi (the name), ADDRi and LADDRi (the addresses), MADDRi, OPPARTi, OPPARAMi
    (USERPARAMS) and OPFLAGi.
  - Then PARTSIZEi / PARTPARAMSi, and SESS (else "<opp0>-<opp1>-<when>").
  - A row without NAME removes the game.
  - The **host's address reaches the joiners as ADDRi** of the HOST player. QueryPlayers 0x1BB6B0 hands
    `SocketInAddrGetText(ADDRi)` to the screens.
- **`+ses`: the start record**, decoded like a game (kind-4 'play').
- **`+msg`: chat**, with N (sender), T (text) and F (flags). The game reads F as follows (LobbyMsgCallback 0x1B9230):
  - bit 2 = broadcast, bit 16 = private;
  - bit 27 = a byte message ("n,b0,..,"), queued only when bit 21 is clear;
  - bit 29 = "you were kicked";
  - bit 30 = chat text, shown when its bit 7 (in-game) matches our state.

  The game prints no local echo of its own line, so our server echoes every non-private line to its sender, with
  bit 21 added.
- **`+sst`: server statistics**: UIL UIR UIG GIP GCR GCM.
- **Not sent by our server:** `+uss`, `+ust`, `+usm`, `+rnk`, `+snp`, `+mgm`, `+bud` and `$...`. The game's
  screens do not need them.

### Game flags and limits

- **SYSFLAGS bits:**
  - 0x1000: locked (LockGame). The host locks the game before `gsta` and unlocks it after the race; our server
    refuses joins to a locked game with 'lock'.
  - 0x10000: ranked (LobbyOnlineInfoCallback 0x1BBD90; ListGames flag 2). (on2 called it private; corrected by on4.)
  - 0x80000: started, set by the server on 'gsta' (on4: "How a joiner launches (on4)"; src's IsGameRanked 0x1BB970 /
    ClearGameRanked 0x1BB980 test and clear it).
  - The game creates with 0x40140.
- **Players:** at most 8 per game (LobbyApiGameT has 8 opponent slots; the net session 8 players).
- **Names:** user names are 0x10 bytes in the user record (15 characters), game names 0x24 bytes.
- **Comparison:** the game compares both with `_stricmp`, so names are unique without regard to case.

### The version tag

The user's decision: our server must refuse clients without our tag, and our client must refuse servers without
it. The tag is one `NAME=VALUE` field in the VERS record, the record the client sends in `@dir` and merges into
`auth` / `acct`.

**Our server:**
- It requires the tag in `@dir`. Without it the reply has DOWN and no ADDR, so the client shows its 'down' error,
  and the connection is closed.
- It checks the tag again in `auth` / `acct`: a reply typed 'auth' logs the client out, then the connection is
  closed.
- It echoes the tag in its `@dir` and `auth` replies and in the conf record, for the client's own check.

The tag is on1's `DEBURN=1` ("Client side (on1)", PORT_LOBBY_PROTOCOL in port/include/port/online.h), the
server's default. `--tag NAME=VALUE` changes it, and `--tag ""` switches the check off.

### Left for later

- **Ping before login.** The client's PingManagerPingServer ping of the lobby server's address (LobbyApiPingDone, every
  30 s) is an XNet / QoS probe in the socket layer (0x2268A0). It is on1's to map. The server does not answer it.
  Without an answer the client has no ping result for its '~png' echo; nothing else depends on it.
- **Buddies.** The buddy server (BUDDY_SERVER, the BuddyClient 'AUTH' protocol) is not provided.
- **MADDR, the XNet address.** Not sent: on the PC, ADDR / LADDR are real addresses. NAT traversal (on6) does not add
  fields to the game records: its candidates go over a signalling connection of its own ("NAT traversal (on6)").

## Lobby server (on2)

`port/lobbyserver/` is a standalone program, `deburn3-lobby`. It is portable C++17 that uses only the platform's
sockets: one thread with `select()`.

**Files:**
- `lobbyserver.cpp`: the server;
- `tagfield.h`: the record codec, with the client's TagField semantics;
- `aries.h`: the framing;
- `codec_test.cpp`: unit tests;
- `build.py`: the build.

**Build:** `python port/lobbyserver/build.py [--test]`. On Windows it uses VS 2022's x64 cl.exe and writes
`build/lobbyserver/deburn3-lobby.exe`. Elsewhere it uses `$CXX` / c++ / g++ / clang++ (built and tested with g++
in WSL Ubuntu). tools/portbuild.py already leaves `port/lobbyserver/` out of the game's link (on1).

**Run:** `deburn3-lobby [--config FILE] [--bind 0.0.0.0] [--port 21810] [--public-addr A.B.C.D] [--tag NAME=VALUE]`.
- on5: `[--virtual-addrs 1] [--away-timeout 900] [--resume-games 0]` ("Online races in a row (on5)", "Any number of
  players on one address (on5)").
- on6: `[--stun-port N] [--turn 0|1] [--turn-ports A-B] [--turn-quota 8]` ("NAT traversal (on6)", "Running the server
  on Linux").
- Limits: `[--max-sessions 64] [--max-games 32] [--max-players 8] [--idle-timeout 120] [--ping-interval 20]`.
- Rooms: `[--rooms "Room 1,Room 2,Room 3"] [--room-limit 100]`.
- Logging: `[--log-level error|warn|info|debug]`. Debug logs every packet both ways.
- The config file holds the same keys as `key = value` lines.

**What it does:**
- **Login without accounts.** Any name of 1 to 15 characters logs in. Names are unique per server, without regard to
  case. Since on5 a name in use gets a number appended ("The online name (on5)"); 'logn' is left for names with no
  free number. 'acct' and 'pass' always succeed.
- **Rooms** from the configuration.
- **Games.** Create, search, join (password, locked, full and already-in-a-game checks), set (own USERPARAMS;
  the owner also sets SYSFLAGS / PARAMS / sizes / PASS / KICK), start, leave and delete.
- **The host leaving, by 'glea' or by disconnecting, hands HOST to the next member.** The game itself migrates the
  race host (see the answered questions below). A vanished game would make every member leave by itself
  (CheckSelfListed → the leave callback). 'gdel', which a host who quits on purpose sends, and the last player
  leaving delete the game.
- **Chat** in the room, in the game, and private.
- **Rank and stats** get empty answers ('sviw' N=0, 'snap' an empty list, 'sdta' / 'cate' 'uviw'). 'rank' and 'rept'
  are logged and dropped.

**Tests:** `python tools/test_lobbytest.py`.
- Unit tests of the Python codec.
- `tools/lobbytest.py`'s scenario against the built server on 127.0.0.1, with and without the tag. Three simulated
  players go through login, a duplicate name, rooms, gcre, gsea, gjoi (the host's ADDR0 handed over), chat, lock and
  a refused join, gsta (`+ses`), glea, gdel and a disconnect. The test client checks the reply order rule above as
  it runs.
- A host-handoff test and a ping / idle-timeout test.
- on6: a NAT channel test (`test_nat_channel`): DBNAT in 'auth', 'dbnh' with the virtual address and TURN credentials
  (`--turn 1`), a 'dbsg' offer forwarded with FROM, 'nopr' for an unknown address, 'auth' for an unknown token, and a
  STUN binding request answered on the STUN port (9 tests in all).

The C++ codec tests are `python port/lobbyserver/build.py --test` (56 checks). Nothing in these tests leaves
loopback.

## Open questions (answered by on1, 2026-11-29, from the code)

- **System Link: the game has none.** No code broadcasts or searches a LAN: there is no `sendto` to 0xFFFFFFFF /
  INADDR_BROADCAST in src/ or Ghidra's build/decomp/, no XNetCreateKey / XNetRegisterKey call (CXNetLink's
  `m_keyRegistered` +0xC4 is only ever cleared), and XNET_STARTUP_BYPASS_SECURITY is set only for NetConnStartup's
  "-nosecure" / "-coop", which the game never passes (CXNetLink::UpInterface 0x1B5EE0 calls `NetConnStartup("")`).
  The only transport is CXNetLink (vtable 0x3AC7CC, the one CNetTransport subclass); session start-up
  (CNetSession::Func_FC5D0 0xFC5D0) goes to the Live link or to local play, with no LAN branch, and the main menu's
  networked entry is XBOX LIVE only. Peers come from the lobby: LobbyPlayerCallback 0xFD490 registers each player's
  lobby address on port 1000 (`Func_1B7D80(id, addr, 1000, 0)`). The EA SDK's SO_BROADCAST on every UDP socket
  (BuddySockCreate 0x220900) is generic DirtySock code, and BuddyClientBroadcast 0x21E4C0 is a 'BRDC' chat
  request. So **LAN play is ours to provide**: the port's "local / LAN mode" is a lobby server on the LAN (or on the
  same PC), not a game feature.
- **UDP ports the game uses:** 1000 (CXNetLink::OpenSocket, the race traffic; peers are addressed on 1000 too) and
  6000 (VoipConnect(.., 6000, 6000), src/net/voicepeers.cpp: voice, not ported). 3074 does not occur in the game's
  code: it is the XDK's own secure transport (VDP), under XNet. The lobby (and the buddy server) are TCP through
  the EA SDK; its pings are XNetQosLookup calls, not sockets of the game.
- **When the host leaves mid-race the race goes on: host migration.** CNetSession::Func_FCE80 0xFCE80 (each frame)
  times the host's tick message (type 0xF, sent every ~10-12 frames by Func_FCBF0); a client whose last host stamp
  is older than 72 frames (60 on PAL, ~1.2 s; Func_FCC90 0xFCC90), or a vote / grid message naming another host,
  picks the next live player after the old host in `m_rankOrder`, queues a type 0x10 "order" message to everyone and
  calls Func_FCD60 0xFCD60: new `m_hostPlayerId`, the clock-sync table re-registered (new host) or restarted
  (clients), and the race mode's HostChanged (slot 32: C_vt_003A9280::V32 0x283A0, CModeCStated::V32 0x298D0,
  C_vt_003A98A0::V32 0x2C020) swaps the mode between its owner / guest sync states. No "host left" message was
  found. On the lobby side a host who quits on purpose deletes the game ('gdel' FORCE=1, Func_1BAF70 0x1BAF70;
  others send 'glea'); a game whose OWNER stays empty is left by each client after 1000 polls
  (CLobbyClient::CheckHostPresent 0x1B9FE0, leave callback code 1 = NotifyLobbyEvent 0xFD720). Whether the lobby
  hands OWNER to someone else is the server's choice (on2).

## Client side (on1)

Status (2026-11-29): the port builds the decompiled EA SDK (src/eaonline/, all 23 TUs) instead of the old stubs and
reaches **CONNECTING TO EA** with a configured server: XBOX LIVE > SELECT GAMERTAG lists the configured user, A
signs in, and the SDK opens TCP to the server and speaks Aries. Proven with a local logging listener
(build/on1/ariesdump.py) and scripted, muted runs (build/on1/runport.py; shots build/on1/runs/xl2*/).

**Settings** (deburn3.ini `[online]`, environment overrides; port/include/port/online.h):

| Key | Env | Default | Meaning |
|---|---|---|---|
| `server = host:port` | `B3_LOBBY` | empty | the lobby server; empty = no network: XBOX LIVE lists only CREATE NEW ACCOUNT, as before (and as the original with no cable). The port defaults to 21810 (the game's 0x5532) |
| `name` | `B3_ONLINE_NAME` | (empty) | an override of the signed-in gamertag (no accounts, no passcode); empty since on5 = the profile's name ("The online name (on5)"); on1-on4's default was "Player" |
| `port_offset` | `B3_ONLINE_PORTOFS` | 40000 | added to the game's UDP ports: 1000 is 41000 on the wire (takedawn uses +30000) |
| | `B3_ONLINE_TRACE=1` | off | logs every TCP send |

PortSettingsSave keeps sections it does not own (the `[online]` section survives the PC SETTINGS screen).

**What the port supplies** (port/online/):
- xonline.cpp: XNet / XOnline on host sockets. XNetGetTitleXnAddr = the real local address (the interface that
  routes to the server: getsockname of a UDP "connect", 127.0.0.1 for a local server) with flags ETHERNET | STATIC |
  GATEWAY | DNS ('+isp'); without a server XNET_GET_XNADDR_NONE. XOnlineGetUsers = one account (the name),
  XOnlineLogon completes at once (XONLINE_S_LOGON_CONNECTION_ESTABLISHED), XOnlineGetLogonUsers / the user info
  give the name. XNetConnect / XNetGetConnectStatus / XNetRegisterKey / XNetQosListen succeed; XNetQosLookup and
  XNetQosServiceLookup answer a complete probe of 20 ms. Friends / presence tasks complete with no results.
- **How the lobby connection reaches the server (no DNS involved).** NetConn signs in "secure" (bHost = 1), so
  NetConnXblQuery 0x214E00 asks XOnlineGetServiceInfo for the service's address and installs it as the SDK's 'xmap'
  rule (match 0 / mask 0 = every address) and 'xdns' = 127.0.0.1 (BuddyLookupCreate then needs no lookup). The port's
  XOnlineGetServiceInfo returns the configured server, so every TCP connect of the SDK (redirector, then the lobby
  server address the '@dir' reply names) goes to it. XnetConnect maps the redirector port 21810 (21811 secure) to
  the configured port. XNetDnsLookup also answers the configured server for any name (it is not reached on this
  path). EA's host names are never resolved.
- The game's UDP socket: port/src/cg1/online/xnetlink.cpp (a partial override) routes CXNetLink's bind /
  sendto / recvfrom through PortNetBind / PortNetSendTo / PortNetRecvFrom, which add the offset to the port (and take
  it off received source ports). The link opens its socket at boot whenever NetConn reports any state (also '-ini');
  without a server it binds a free port. Peers on one PC need different offsets: since on3 each player's port goes
  through the lobby (`DBUDP`, "Two instances on one PC (on3)" below).
- **XUIDs carry the address:** the local XUID is 0xDB30 << 48 | offset << 32 | IPv4 (host order). XOnlineLookup /
  XOnlineGetUserSession (0x31AB16) fill the result's XNADDR from the XUID, so a peer's address needs no directory
  service, and XNetXnAddrToInAddr returns the XNADDR's own IPv4.
- eagaps.cpp: NetConnPlugStatus 0x20F9AE (port code; BuddySockControl 0x220DF0, the sockets' idle callback 0x220830,
  BuddyLookupResolve 0x220FC0 and LobbyTrackerOnColumn 0x21BA90 were here too until l4t matched them, 2026-12-24:
  they are src/'s now, on XnetGetSockName / XnetGetPeerName / XnetSelect / CrtWaitForSingleObject in xonline.cpp;
  SslCertVerify 0x223500 is real as well, so an SSL server without EA's certificate chain is refused),
  the CRT / kernel imports (Rtl*CriticalSection, KeWaitForSingleObject through `__imp_` aliases, thread calls,
  GetTickCount as 0x243210 / 0x1D2238), and linker aliases for the names src/ gives decompiled functions twice
  (LobbyApiSetPlayInfo = LobbyApiGameDecode 0x216810, NetConnControl = SocketControl, the session's lobby
  callbacks A/B = Func_FD710 / NotifyLobbyEvent, LobbyStateCallback = LobbyLoginCallback 0x1BA500, ...).
- The 9 net-session traps of pc-port.md "Traps left" have bodies: Crt_2147A0/214820/214840/214910 = SocketLookup*
  (0x2147A0 rewritten: src/eaonline/dirtynetxbox.cpp SocketLookupNew then parsed a 0 where the game's takes the
  peer's entry text as its argument; corrected in src/ and matching since k1s), Crt_2425D0 (voice shutdown: voice is never started),
  Crt_NullSub20CD0, KeWaitForSingleObject, HandleFD7D0 / HandleFE100 (messages 6 / 0x12; in src/ since k4s).
  Traps still left in the online code: Buddy friends hook 0x21E590, RankQueryViewDone, ProtoHttpRequest, Voip*,
  SslCertVerify (only for a '*' secure host), LobbyAddDone, CBuddyClient::GetMessageA, GetOnlineMemHooks.

**Version tag** (port/src/eaonline/lobbyapi.cpp, a partial override; src/ untouched): LobbyApiCreate appends
`DEBURN=1` to the title's VERS record. The SDK sends that record as the '@dir' request and inside every
'auth' / 'acct' / 'pass' request, so **the field is in the client's first tagged record**. The client refuses a
server whose '@dir' reply lacks `DEBURN=1`: the reply is replaced (as LobbyApiUpdate reads it) by one with no
address and a DOWN text, the SDK raises 'disc' 'down', and the game shows DISCONNECTED "This game cannot be played
online at this time" (shot build/on1/runs/xl2n/shot_s3.png). **A server must** reject records without `DEBURN=1`
and **put `DEBURN=1` in its '@dir' reply**. The protocol id is PORT_LOBBY_PROTOCOL in port/include/port/online.h.

**What the client sends first** (one TCP connection per stage; header = 4-char kind, 4-byte type, 4-byte size incl.
the 12-byte header, all big-endian; payload = tagged text, fields separated by `\n`, NUL-terminated; captured with
build/on1/ariesdump.py, build/on1/aries1.log):

```
conn 1 (redirector, the configured port)
  @tic type 0  "RC4+MD5-V2"
  @dir type 0  "VERS=FLM/A1\nSKU=FLAME\nSLUS=SLUS-FLAME\nLANG=en\nFROM=\nMID=$02db7f000001\nDEBURN=1\n"
  <- reply @dir type 0 "ADDR=127.0.0.1 PORT=<p> SESS=1234 MASK=0 DEBURN=1"; the client closes and connects to ADDR:PORT
conn 2 (lobby server)
  addr type 0  "ADDR=127.0.0.1\nPORT=56471\n"            (our address as the socket sees it, our TCP port)
  skey type 0  "SKEY=$5075626c6963204b6579\n"            ("Public Key" in hex)
  <- reply skey type 0 "SKEY=$<16 bytes hex>" (state 'idle')
  news type 0  "NAME=7"
  <- reply news type 0 (its text becomes the 'conf' record: BUDDY_SERVER / BUDDY_PORT ...)
  sele type 0  "MYGAME=1 GAMES=1 ROOMS=1 USERS=1 MESGS=1 STATS=1 RANKS=0"
```

- '@tic' needs no answer: without a 0x54-byte certificate reply the transport stays unencrypted (EaSec* with no
  key). Answering '@tic' with a certificate switches on RC4 + the MD5 packet check.
- MID is "$" + the made-up Ethernet address 02:DB:<IPv4> (LobbyGetMachineId 0x2157E0).
- The screen stays on CONNECTING TO EA waiting for the 'sele' reply and the next requests (the login, then
  CLobbyClient::Login's NAME / PASS / TOS and GTAG session records): on2's server.
- Timing: the SDK uses the wall clock (GetTickCount), the game the virtual clock in scripted runs, so a scripted run
  reaches the lobby in ~2 s real time; the SDK's timeouts are 60 s (packets) and 30 s (requests).

## Two instances on one PC (on3)

Status (2026-11-29, on3): two deburn3 instances on this PC, both signed in to a local deburn3-lobby, get into one
game: A creates it, B joins, both sessions count two players, the peer links come up over UDP on loopback, A's
START is offered and taken, the server starts the game, and **A races for 30 s with both cars on the grid**. **B does
not race yet**: it does not launch with A, and about 1000 lobby polls after joining it leaves the game and drops back
to the sign-in screen (on4 fixed it: "How a joiner launches (on4)" below). `python tools/onlinetest.py` runs the whole
scenario (port-testing.md "Online race test").

**Update (on4, 2026-11-29): both race.** The joiner launches once the server sets SYSFLAGS bit 19 (0x80000,
"started") on 'gsta' ("How a joiner launches (on4)" below), and the lost player list has its cause: the original's
own reset on every car pick, which Xbox Live's slower links hid ("The lost player list" below). `tools/onlinetest.py`
passes all six milestones (A and B race 29 s each).

### Peer UDP ports: the `DBUDP` field

The game addresses every peer on its race port 1000. LobbyPlayerCallback 0xFD490 calls
`Func_1B7D80(id, addr, 1000, 0)`, and the peer lookup's result port (NetPollLobbyPeer 0xFD9A0) is 1000 as well.
CXNetLink sends to `<address>:1000` and identifies a sender by its address alone (Func_1B7EF0 compares
`fromAddr` with the player's +0x24). Two instances on one address therefore need a port map below the game:

- **Each instance has its own wire port**, 1000 + `port_offset` (`[online] port_offset` / `$B3_ONLINE_PORTOFS`,
  default 40000; tools/onlinetest.py gives A 40000 and B 40010, so UDP 41000 and 41010).
- **The client tells the server**: LobbyApiCreate (port/src/eaonline/lobbyapi.cpp) appends `DBUDP=<wire port>` to
  the VERS record, next to `DEBURN=1`. The SDK merges that record into 'auth', so the server learns it at login.
- **The server hands it out**: every game record ('+agm', '+gam', '+ses', the 'gget' reply) carries `DBUDPn` beside
  `ADDRn` for each player that sent one (port/lobbyserver/lobbyserver.cpp game_record). The game's own decoder
  (LobbyApiGameDecode 0x216810) ignores the field.
- **The client maps it**: PortLobbyAriesPeek (the same override) reads every incoming game record and registers each
  other player's (ADDRn, DBUDPn) with PortNetSetPeer (port/online/xonline.cpp). PortNetSendTo then sends a
  datagram for `<address>:1000` to that player's port. PortNetRecvFrom reports a registered player's datagrams as
  coming from port 1000, as the game expects. Addresses with no entry keep on1's behaviour (the local offset).
- **Limit (on3):** the map was keyed by IPv4 alone, as the game keys its players. Two instances on one address
  worked: each saw one peer on 127.0.0.1. **on5 lifted it** with virtual addresses ("Any number of players on one
  address (on5)" below).

Logs: `deburn3: online: peer 'Bravo' at 127.0.0.1: its race port 1000 is UDP 41010`, and the peer link set-up
(`peer lookup of ...`, `peer lookup done`; the `player N linked (message 6)` line went when src/ got HandleFD7D0, k4s).

### What else the lobby path needed

- **Voice library stub** (port/online/offline.cpp). CNetComms::VoiceInit 0x104440 calls VoipStartup when the session
  starts, and that was a trap. Voip* is now an object with no headset (VoipLocal = 0x10, so GetVoiceIcon shows none)
  whose connections carry nothing. Port 6000 is never opened.
- **CB3ChatDisplayComponent::Slot0** (the room's chat box, vtable 0x3AB540 slot 0) is the shared empty `ret 4`
  0x249B0. It is now in port/gamegaps/widgetnops.cpp. The trap count is 57 -> 48.
- **The screens** (all offsets from g_screenMgr 0x559390, for scripts):
  - XBOX LIVE menu +0x4BC0: QUICK MATCH, OPTIMATCH, LOBBY SELECT, RECORDS, NEWS.
  - LOBBY SELECT +0x7D70; a room +0xB100: CREATE GAME, JOIN GAME, CHAT, VIEW PLAYERS.
  - CREATE GAME +0x4BFC: name, password, rank limit, player limit. Then +0xB570, +0x4CEC, SELECT CAR +0x2B8.
  - The game lobby +0x3810 (CB3OnlineLobbyPage, vtable 0x3ABF34): WAITING FOR PLAYERS.
  - JOIN GAME's list ACTIVE RACES is +0x4D20.
  - The host starts with the pad's **START**: COnlinePlayerInput +0x7C is menu repeat slot 9, g_menuButtons[9] =
    pad input 12 = START. UpdateLaunchGame 0xA1560 takes it.
- **What START needs** (UpdateLaunchGame / UpdateHints, page = 0x55CBA0):
  - +0x13A5: every player has a valid car;
  - +0x13A4: every link confirmed (UpdateNATData 0xA05B0: each player's link state +0x4F0 == 3, and AllPeersReady
    0x102730 on the link table each player reported in its type 9 message);
  - the host owns the game, there are two players or more, and the game is not ranked.

  The page then goes to state 0x11 and locks the game ('gset' SYSFLAGS | 0x1000). Once the lock shows in its game
  record it sends 'gsta' and goes to state 0xB, then launches (LobbyStartForward(1)).

### The lost player list (on3, cause found by on4)

A joiner's links (lookup, then message 6) come up within a few frames of 'gjoi' on the PC, before it has picked a car.
The joiner's lobby page then posts its link list on the page's first ready frame: SendPlayerList 0x102610 writes the
type 9 message at player +0xC80 and records the posted copy at +0x540. On the very next frame the message header is
back in its reset state (type -1), before the transmit pass took it, while the posted copy stays. SendPlayerList only
posts when the table differs from the posted copy, so the list was never sent again. The host never saw the joiner's
links (+0x13A4 stayed 0) and START never appeared.

**What resets it (on4, from a hardware write watch on +0xC83, `$B3_ONLINE_WATCHPOINT` below):** the stack at the
write was CNetMsgHeader::Reset < CNetPlayer::ResetMessages 0xFBED0 < CNetSession::ResetMessages 0xFBF50 <
CNetSession::RebuildPlayerList 0xFD6B0 < the session's lobby callback A (Func_FD710 0xFD710) < CLobbyClient::NotifyPlayersChanged
0x1BA0E0 < CLobbyClient::UpdateState, the lobby poll in CNetSession::Func_FC710.
- **CLobbyClient::PlayersChanged 0x1B98A0 watches each player's OPPARAM**, not his name: it compares the string at
  player +0x40 of the game record (LobbyApiOppT::aParam, OPPARAMn = the player's USERPARAMS, his car pick) and the
  player count with a cache at client +0x40. So every car pick or join / leave of any player fires callback A.
- Func_FD6B0 then resets every player's message headers (ResetMessages), moves the players to the previous list
  (+0x50) and listens for the players again (lobby slot 19, LobbyPlayerCallback 0xFD490). Func_1B7D80 0x1B7D80 takes
  each player's old record back as it is, with its link state (3) and its posted copy (+0x540) intact.
- A list posted but not yet sent before such a reset is lost: the table no longer changes, so SendPlayerList never
  posts it again. B's own 'gset' USERPARAMS at its lobby page's first frame (its car pick) comes back as '+agm' one
  frame after the post. The same happens on A for B's entry, when B's pick arrives (one repair line on A's side).
- **This is the original's behaviour.** Every function of the chain matches (ResetMessages 0xFBF50 differs only in
  store scheduling). On Xbox Live a joiner's links came up through an XNet lookup and key exchange, after its car
  pick, so its first post came after the reset; on the PC the links are up within frames of 'gjoi'. It is a latent
  bug of the game that only fast links show (a car change at the wrong frame on a fast LAN-like link would hit it on
  the Xbox too).
- **Minimal port fix (port/online/xonline.cpp ReArmLostPlayerLists, every Swap):** a remote player whose type 9
  message is back in its reset state, not pending, while its posted copy names players (ids >= 0) gets the posted
  copy cleared (-2). The game's own SendPlayerList posts the list again on its next call. It fires once per reset
  (on3's version fired every frame of the race, ~2000 times, since SendPlayerList does not run there and its posted
  copy stayed "set" at -2). Log: `deburn3: online: player N: the link list was reset before it was sent: posting it
  again`. src/ is unchanged.

### The server's side of the start

- **'gsta' clears the lock bit.** The host's page reaches state 0xB with its game record still locked. The first
  Slot0 0x9EE60 frame whose request status is "done" then takes the else-if
  `!+8 && IsGameOwner && locked && state != 0x11`. That branch unlocks the game and goes to state 0xC (0x9F115..0x9F150
  in the original). The launch test in `case 0xB` is never reached, and the game was unlocked at once.
  - deburn3-lobby now clears SYSFLAGS 0x1000 when it starts a game, and pushes '+agm' before the 'gsta' reply.
  - Joins to a started game are still refused ('lock'). The host's own unlock after the race opens it again.
  - With this change the host launches. EA's server must have done something to the same effect.
- **'gsta' sets the started bit (on4).** SYSFLAGS |= 0x80000 in the same record: what launches the joiners ("How a
  joiner launches (on4)").
- **The game closes its lobby connection when its race starts.** The host's connection closed 1 s after 'gsta'. The
  server used to treat that as leaving the game: it handed HOST to B and sent a '+agm' without A, and B's session
  dropped A.
  - Now a player whose connection closes while its game is started stays in the game, marked away. The record lists
    it from a copy of its name, addresses and DBUDP.
  - It also stays in its room's user list. The peer lookups and the lobby player listener read that list
    (CLobbyClient::FindListEntry 0x1BD970).
  - The game is deleted when every member is away or gone.

### How a joiner launches (on4)

on3 left B on its lobby page while A raced. The launch path is in the lobby page itself, and it is driven by the game
record, not by '+ses' or the race traffic:
- **CB3OnlineLobbyPage::UpdateLaunchGame 0xA1560**, second half (every page, host or guest, called by Slot0 while
  the state is not 0xB / 0xF / 0x11): when the game record's SYSFLAGS has **bit 19 (0x80000)** and the page is not
  in 0xC / 0xD / 0xE, it stores the host's player id (g_fe_5A3740), calls CNetSession::RebuildPlayerList (the players are
  listed again for the race), loads the game info (OnlineLoadGameInfo 0xA3AA0), shows text 0x3A3 and goes to
  **state 0xB**.
- **Slot0 0x9EE60 case 0xB** then launches (LobbyStartForward(1), the start cue) once every link is confirmed
  (+0x13A4), the session is active again (g_netSession +5 m_active: Func_FD6B0 clears it, LobbyPlayerCallback 0xFD490 sets it
  when the restarted listening reports the local player),
  and the lobby request is done.
- The host gets to 0xB by its own path (0x11 -> 'gsta' -> 0xB), so only joiners need the bit.
- **Bit 19 is "started", set by the server.** The game never sets it: StartGame 0x1BB920 sends only 'gsta' with the
  NAME. CLobbyClient slot 26 0x1BB970 tests it and slot 27 0x1BB980 clears it with a 'gset' (src names them
  IsGameRanked / ClearGameRanked; the ranked flag is bit 16, LobbyOnlineInfoCallback 0x1BBD90). The game list shows
  it as flag 1 (ListGames 0x1BB370: 0x80000 -> 1, 0x10000 -> 2, 0x1000 -> 4). **Matching-side naming item:** slots
  26 / 27 are IsGameStarted / ClearGameStarted, and UpdateLaunchGame's comment ("a ranked game being set up") should
  say "the game has started".
- **deburn3-lobby sets SYSFLAGS |= 0x80000 on 'gsta'** (with the lock clear of on3), so the '+agm' and '+ses' it
  pushes carry it. When the host reopens the game (its unlock 'gset' after the race) the server clears the bit
  again, or the next joiner's page would launch at once. tools/lobbytest.py checks the '+ses' flags.
- The fault was ours (the server's records), not the game's or src's.
- B's leaving after ~1000 polls (CheckHostPresent 0x1B9FE0 is the likely counter) was not looked at again: with the
  bit set B launches with A and never gets there.

### Diagnostics: `$B3_ONLINE_NETLOG`

`B3_ONLINE_NETLOG=1` logs the following (tools/onlinetest.py turns it on):
- every 50 datagrams, a histogram of race message types both ways;
- the session's players (id, link state, the type 9 message's flags, the list built and posted, the table each
  reported);
- the reliable out queue (32 entries at g_netSession +0xA0);
- every Swap, the changes of each player's type 9 message, of the out queue, of the menu flow, and of the session's
  state and phase.

`=2` logs every datagram's header. The fields are read at the game's Xbox addresses, so this is diagnostics only.

`B3_ONLINE_WATCHPOINT=1` (on4, Windows): a hardware write watch (DR0 on the main thread, set through a vectored
exception handler) on the type byte (+0xC83) of the first remote player's pending type 9 message. Every write logs
`wp frame N write XX eip ... stack: ...` (up to 80); resolve the addresses against build/port/<exe>.map (on4 used
build/on4/maplookup.py). tools/onlinetest.py passes it with `--env B3_ONLINE_WATCHPOINT=1` (porttest drops the
caller's B3_* variables). Retarget s_wpAddr in port/online/xonline.cpp for another field.

### Not yet for play across the internet

- **Addresses.** The server hands out the address it sees each client at (ADDRn = the TCP peer address) plus DBUDPn.
  - On a LAN or one PC, that is the address the peers can reach.
  - Across the internet, behind NAT, it is the router's public address, and DBUDPn is the client's local port. The
    router maps that port to another one, or to none until the client has sent something out.
  - Peers behind one NAT share one public address. That breaks the address-keyed peer map: two players on one
    address, as with three instances on one PC.
  - LADDRn (the client's own idea of its address, from 'addr') would serve a LAN, but the game does not use it.
- **What is missing:**
  - The public UDP port each client is seen at. A STUN-like probe would supply it: the server could answer a UDP
    datagram on its port.
  - ~~Hole punching, or a relay for symmetric NATs: libjuice's ICE and TURN.~~ Done by on6 ("NAT traversal
    (on6)"), together with the public-port probe above (STUN on the lobby server).
  - ~~A peer map keyed by (address, port) or by a per-peer virtual address.~~ Done by on5: every player has the
    virtual address 127.219.x.y from its user ident, so two peers on one public address are told apart.
- The lobby's TCP connection works across the internet as it is: the client connects out, and the server needs one
  open port.

## The online name (on5)

(on5, 2026-11-29; the user's decision, item 5 of the plan.)

**The gamertag is the profile's name.** The account XBOX LIVE > SELECT GAMERTAG lists and signs in with is named after
the profile the player started the game with:
- **Where it comes from.** g_playerNames[0] (0x4CFAD4, UTF-16, 18 characters per player; the profile name is up to 8,
  default "BURNOUT": profile/records.cpp).
- **When it is read.** Each time the XBOX LIVE flow lists the accounts: XOnlineGetUsers 0x31AA96 → FillUser →
  PortOnlineName (port/online/xonline.cpp). A profile loaded or renamed later is picked up the next time.
- **The character set.** It is converted to what a gamertag holds: ASCII letters, digits and single spaces. The
  accented Latin-1 letters the European name entry offers are folded to their base letter (É → E, ß → s), anything
  else is dropped, and an empty result becomes "BURNOUT".
- **Overrides.** `[online] name` / `$B3_ONLINE_NAME` are overrides only (the tests use them). Empty, the default, means
  the profile's name.

**The server's rule for a name in use: append a number** (port/lobbyserver/lobbyserver.cpp free_name).
- Every profile starts as "BURNOUT", so two players who kept the default would collide. The first signs in as
  BURNOUT, the next as BURNOUT2, then BURNOUT3, and so on.
- The name is cut so that the number fits the 15 characters of a user name. Names compare without regard to case.
  'logn' (name in use) is sent only when no number up to 99 is free.
- **A name is in use** when a live session has it, or when a player kept away in a started game has it (that player
  comes back after the race). A player's own instance does not count against it; an instance is its address and race
  port (DBUDP).
- **The same instance keeps its name.** The server remembers each instance's last name (`remembered_name`), so after a
  race a player gets the same name back whoever signs in first. If the instance's old connection is still open (not
  yet seen closed), the new sign-in replaces it.

**How the client learns its name.** The protocol carries it as the 'auth' reply's NAME (LobbySessionOnReply 0x21B2A0
stores it and sends it as the 'pers' request's GTAG, so the persona and every record carry the assigned name).
- The game's own CLobbyClient keeps the name it asked for. Login 0x1BA7E0 copies it to m_userName (+0x3A8) and to
  m_gameName + 0x40. IsGameOwner and the player lists compare the game records against m_userName (QueryPlayers,
  slot 41 0x1BC7D0, ...). With BURNOUT2 in the records and BURNOUT in m_userName, a renamed host would not know
  its own game.
- So the port's ProtoAriesPeek hook (port/src/eaonline/lobbyapi.cpp PortLobbySignedIn) copies the 'auth' reply's
  NAME into both fields of g_netSession.m_lobby (CLobbyClient at 0x57BCFC) before any game record arrives.
  - Log: `deburn3: online: the server signed us in as 'BURNOUT2' (asked for 'BURNOUT')`.
  - The peer map skips the player's own entries by that name too (PortOnlineLobbyName).
- **What the screens show.** The RESULTS table shows the server's names, for example "1st BURNOUT2 / 2nd BURNOUT"
  (build/on5/x2/a/shot_after1_0.png). The game lobby page's title is the game's name. CREATE GAME proposes it, and
  the scripted runs keep the default, so it showed the host's name ("BURNOUT", build/on5/x7/b/shot_joined.png).
  SELECT GAMERTAG lists the account by the profile's name. Where else the game shows the player's own name was not
  checked.
- **Not used: 'dupl'.** The SDK has its own answer for a name in use: an 'auth' reply typed 'dupl' takes LobbySession
  to state 5 (LobbySessionOnReply). That was Xbox Live's "this account is signed in elsewhere". It needs a player's
  choice and would not give two players with the default name a game, so the server never sends it.

**Open questions for the user:**
1. On the Xbox, where did your own gamertag appear in the online screens?
2. A renamed player is "BURNOUT2" in the lobby's lists and the results, but SELECT GAMERTAG lists the profile's name
   (BURNOUT). Is that fine, or should the server's name appear there too?

## Online races in a row (on5)

**What the game does after an online race.** These are the original's flow states, traced on both instances with the
flow state's fields peeked every second (build/on5/x4; tools/onlinetest.py FLOWPEEKS):
1. **RESULTS.** The finish order, best lap, total time and takedowns, with "B Quit" and "A Continue To Lobby".
2. **A: sign in to EA again.** The game closed its lobby connection when the race started. CB3OnlineStage::Start
   0x1A930 sets the sign-in flow's m_81 / m_82 (g_menuFlow.m_state630 = C_vt_003AC170 at 0x5677A0). The flow then
   reconnects (state0 0x17: ServerScreen()->Activate2, g_screenMgr+0x6840) and signs in (OnlineTermsShow,
   +0x6C3C: "SIGNING IN TO EA").
3. **The stats screen** (m_81, FeStatsScreenStart +0xBCD0) sends the race's 'rank' record.
4. **Then FlowState170_Mode6 0x6E410 opens LOBBY SELECT** (+0x7D70), still signed in, with the number of the lobby the
   player was in (0xA4900 with a roomId other than -1): the page enters that lobby (our "Room 1") by itself.
   - If the server had put the player back into its game (g_inLobbyGame), with the game no longer marked as started,
     it would go to that game's lobby page instead (kMenuStateOnlineLobby). Our server takes the player out (below).
   - Until 2026-12-25 the port tore the session down here and showed SELECT GAMERTAG. That was an error of
     the decompilation: CB3OnlineLoginToLobbyState::OnMessage 0x6E4C0 called the handler of the link error (0x6E370)
     for this screen. The jump table at 0x6E660 has 0x6E566 for sub-state 4, which calls 0x6E410. Corrected in
     022216b9c.
5. **BURNOUT POINTS, then the room.** To race again, the host creates the game again and the others join it.

**What the server does** (port/lobbyserver/lobbyserver.cpp):
- The game record of a started game outlives the race. Every player closes its lobby connection at the start, so every
  member is away (on3's rule). A game whose members are all away waits `--away-timeout` seconds (default 900) for
  them, and is then deleted.
- A player who signs in again from the same instance (address + race port) is back from the race.
  - It gets its old name (on5's name rule above).
  - It leaves the game: `drop_away_member` takes it out, HOST moves to the next member, and the last one back deletes
    the game.
  - The first sign-in after the race is the stats sign-in. It already takes the player out.
- A 'gcre' whose name is still held by a started game with every member away (the host creating its game again while
  someone is still racing) replaces that old record.
- **Not the default: `--resume-games 1`.** It gives a returning player its game back: same user ident, '+who' G = the
  game, the record's player present again. The client then asks for the game ('gget') and moves into its room
  (ProcessLoginState 0x1B9C80).
  - The game does not expect that after a race. The host's frontend left the game ('gdel' FORCE=1: the owner quitting,
    Func_1BAF70).
  - A joiner crashed: the lobby's NotifyPlayersChanged → callback A → Func_FD6B0 → LobbyPlayerCallback →
    Func_1B7D80 → NetPeerAssign 0x1B6BF0 ran on the torn-down session and read a missing player (build/on5/x2/b).
  - The switch is kept for experiments only.
- **The BURNOUT POINTS screens** (g_screenMgr+0x37E0, flow/takedowns.cpp's deferred reward screens) come up when the
  player next enters a room. A goes through them.

**The test.** `tools/onlinetest.py --races N` plays N races in a row:
- after each race but the last, both players' finishes are forced (scenes.toml's `force_finish`);
- A on RESULTS; the game signs in and enters Room 1 again by itself; A through BURNOUT POINTS;
- the host creates the game again (CREATE GAME), and the joiners open JOIN GAME 30 s later and join it;
- START, and the race.

Each race k is checked: the marks race<k> / raced<k> with 90% of the race seconds of race clock, and lobby<k> (the game
lobby reached again).

## Any number of players on one address (on5)

**The problem.** The game keys its race peers by IPv4 alone (CNetSession::Func_1B7EF0 compares a datagram's source
address with each player's), so on3's port map handled one instance per address. Three instances on one PC (or two
players behind one NAT) were indistinguishable.

**Virtual addresses from the server** (deburn3-lobby `--virtual-addrs 1`, the default):
- **The address.** Every player's address in the records the game reads is a virtual address of its own:
  127.219.x.y, from its user ident (x = ident >> 8, y = ident & 255). It is the same in every record: A in '+who' and
  '+usr', ADDRn in the game records.
  - The player's own '+who' carries it too, so g_lobbyAddrText / g_lobbyAddr (ParseLobbyAddress 0xFD760) hold the
    virtual address.
  - The peer lookups build their entry from the user record's A / R (`$000000017f..`), so the lookup result is
    virtual as well.
- **The real address and race port go beside it:** DBADDR / DBUDP in user rows, and DBADDRn / DBUDPn in game records.
  The game's own decoders ignore these fields.
- **The client maps them** (port/online/xonline.cpp). PortLobbyPeers (port/src/eaonline/lobbyapi.cpp) registers each
  other player from the game records and the room's '+usr' rows: PortNetSetPeer(virtual, real, port, name).
  - PortNetSendTo sends a datagram for <virtual>:1000 to <real>:<port>.
  - PortNetRecvFrom reports a datagram from <real>:<port> as coming from <virtual>:1000, looked up by (address, port)
    (FindPeerByWire).
- **Without virtual addresses.** A server started with `--virtual-addrs 0` sends no DBADDRn. The map then has
  real = virtual: on3's behaviour, one instance per address.
- **Internet use.** The same mapping tells two players behind one NAT apart once their public ports are known. That
  is NAT traversal's part (libjuice, later).
- Log: `deburn3: online: peer 'Charlie' at 127.219.0.3: its race port 1000 is UDP 127.0.0.1:41020`.

`tools/onlinetest.py --players N` (2-8) runs N instances. Instance i is named NAMES[i] (Alpha, Bravo, Charlie, ...)
with port offset 40000 + 10 i. A hosts; each joiner starts once the previous one is in the game lobby, and every
instance waits until the session counts N players.

## NAT traversal (on6)

(on6, 2026-11-29; plan item 4, the user's choice of libjuice.) Two players behind home routers race peer to peer:
each pair of players opens an ICE connection (libjuice), and the game's race datagrams travel over it. The game's
netcode, src/ and the EA client are unchanged.

**The library.** libjuice v1.7.5 (github.com/paullouisageneau/libjuice). **Its licence is MPL 2.0**, not LGPL-2.1 as
the plan said (libjuice changed licence at v1.0; the pinned release's LICENSE and every source header say MPL 2.0).
MPL is file-level copyleft: the libjuice files must stay available as source (they are the pinned release, unchanged)
and keep their notices; our own files are not affected. The port still links it as its own DLL, juice.dll, as the
brief asked.
- `tools/portdeps.py` pins the tag archive (`libjuice v1.7.5`, sha256 in tools/portdeps.lock) and `build_juice()`
  compiles its 21 C files with the port's x86 cl into build/port/deps/juice/juice.dll + juice.lib (no Nettle: its
  built-in SHA / HMAC; ~3 s). tools/portbuild.py links juice.lib with `/DELAYLOAD:juice.dll` and copies the DLL
  next to the exe, as with b3wma.dll / SDL3.dll. port/online/nat.cpp loads it with LoadLibrary first, so a missing
  DLL means plain sockets (log `juice.dll did not load`), never a crash.
- The lobby server compiles the same pinned sources into deburn3-lobby (statically: MPL allows it) for its STUN /
  TURN side: `port/lobbyserver/build.py` fetches the pin if missing (`portdeps.ensure(names=["libjuice"])`) and
  builds with cl on Windows, with $CC / cc for the C files and $CXX for the server elsewhere. `--no-juice` builds
  without it (no STUN / TURN; the signalling channel still works).

### Design

- **Per peer, one libjuice agent** (port/online/nat.cpp), created when the lobby records register the peer
  (PortNetSetPeer, on5's virtual-address map) and destroyed when it is forgotten or the player signs in again.
- **The data path.** PortNetSendTo (port/online/xonline.cpp) asks PortNatSend first: if the peer's ICE connection is
  up (CONNECTED / COMPLETED) the datagram goes over juice_send; otherwise the plain socket as in on5. libjuice's
  receive callback queues each datagram with the sender's virtual address; PortNetRecvFrom hands queued ones out
  first, as from `<virtual>:1000`. CXNetLink::ReceiveFrom 0x1B6310 polls with `select()` before `recvfrom`, so the
  override port/src/cg1/online/xnetlink.cpp also maps `select` to PortNetSelect, which reports the race socket
  readable while the queue holds a datagram.
- **Signalling: a TCP connection of our own to the lobby server**, beside the EA client's, written by port code. The
  least invasive choice: the decompiled client is not touched, no packet kind is added to its connection (whose reply
  pairing rules are strict, "Rules the server must keep"), and the connection can outlive the lobby connection, which
  the game closes when the race starts. Same host and port as the lobby (one port to open on the server).
  - The server's 'auth' reply carries `DBNAT=<token>` (random, per sign-in); the SDK ignores the field, and
    port/src/eaonline/lobbyapi.cpp (PortLobbySignedIn) hands it to nat.cpp.
  - Packets use the Aries framing (12-byte header) with tagged-text payloads, kinds the EA client never sends:
    - `dbnh TOKEN=<token>` (hello) → reply `dbnh` type 0 with ADDR (our virtual address), STUN (the server's UDP
      port, 0 = none), TURN (1 = relay offered) and TURNUSER / TURNPASS (temporary credentials for this player, 12 h,
      `--turn-quota` allocations); type 'auth' = unknown token. A server without the channel (on5's) answers
      'auth' too: the client then stays on plain sockets.
    - `dbsg TO=<virtual> T=offer|answer|cand|done SID=<n> D=<SDP in hex>` → forwarded to the player whose NAT
      connection has that virtual address, with FROM (the sender's virtual address) in place of TO; type 'nopr' back
      when that player has no NAT connection (yet).
    - `dbpg`: keep-alive every 20 s (the server drops a silent connection after `--idle-timeout`).
  - A new sign-in (a new token, after every race) re-sends the hello on the same connection and drops the old peers.
- **Roles.** The player with the lower virtual address offers (local description, then trickled candidates and
  'done'); the other answers. An offer not connected within 8 s is made again with a new SID (after 5 tries every
  30 s; 2 s after a FAILED state); the answerer replaces its agent when a new SID arrives.
- **STUN and TURN on the lobby server.** deburn3-lobby runs libjuice's juice_server (its own thread) on UDP
  `--stun-port` (default: the same number as the TCP port, 21810). It always answers STUN binding requests. TURN is
  **off by default** (`--turn 1` turns it on; `--turn-ports A-B` fixes the relay ports): every relayed datagram passes
  through the server, which costs its bandwidth. The relayed addresses are `--public-addr` when given (needed on a
  server behind NAT or with several interfaces), else the server's interface addresses.
- **Host candidates win on a LAN / one PC.** ICE prefers host pairs; libjuice gathers the machine's interface
  addresses (never loopback), so two instances on one PC connect over a LAN address.
- **Threads.** nat.cpp runs one signalling thread (the TCP connection, agent creation and destruction, offers and
  retries); libjuice runs its own (callbacks). Two locks: one for nat.cpp's tables (never held while calling
  libjuice), one around every libjuice call outside a callback, so an agent is never destroyed while the game's
  thread sends through it.

**Settings** (port/README.md):

| Key | Env | Default | Meaning |
|---|---|---|---|
| `nat = auto\|off\|relay` | `B3_ONLINE_NAT` | auto | auto: ICE per peer, the plain socket until it connects (and for good if it never does); off: on5's plain sockets only, no agents, no NAT connection; relay: only relay candidates are signalled and the plain path is never used (tests and diagnostics: the race must pass through the server's TURN relay) |
| | `B3_ONLINE_NATLOG=1` / `2` | off | libjuice's own log at debug / verbose (default: its warnings) |

Server options: `--stun-port N` (0 = no STUN / TURN), `--turn 0|1`, `--turn-ports A-B`, `--turn-quota N`.

**Logs** (err.log, `deburn3: online: nat:` lines):
- `ICE for the race traffic (nat = auto)`, then `channel up: we are 127.219.0.1, STUN on UDP 21810, TURN relay off`;
- per peer: `offering ICE to 'Bravo' (127.219.0.2, session 1)` (or `offer from ... answering`), then
  `peer 'Bravo' (127.219.0.2) connected over ICE: local a=candidate:... typ host / remote a=candidate:... typ host`
  (the selected pair: `typ host` = direct on a LAN, `srflx` = through the routers' mappings, `relay` = through the
  server's TURN);
- `race datagrams to 'Bravo' (127.219.0.2) now go over ICE`, `sent / received N datagrams over ICE`.
- The server logs `NAT channel of Alpha (127.219.0.1, real ...)`, `STUN on UDP port N`, and with `--log-level debug`
  every forwarded `NAT offer / answer / cand / done`.

### Results on this PC (on6)

`tools/onlinetest.py` (all on loopback, 1 race of 30 s; runs in build/on6/t1-t6):
- `--nat auto`: PASS, all seven milestones; selected pairs host/prflx and host/host (the machine's LAN IPv6
  addresses), the race traffic over ICE from the lobby page on.
- `--nat auto --players 3`: PASS; all three pairs over ICE (host/host, host/prflx), >= 1000 datagrams received over
  ICE per instance.
- `--nat relay`: PASS with relay/relay on both sides (the TURN relay of deburn3-lobby `--turn 1`). The first try,
  with every agent on the same address, picked srflx/prflx: TURN permissions are per IP address and every instance
  on one PC has the same one, so the direct path stayed open. Hence onlinetest's per-instance loopback binding
  (`B3_ONLINE_NAT_BIND`, port-testing.md).
- `--nat off` and `--nat off --players 3`: PASS, no agent and no NAT line (on5's behaviour).
- Nothing waits longer: B's script marks joined / players / race1 fall on the same frames (2350-2351 / 2757-2758)
  with off, auto and relay. In `auto` the plain path carries the first datagrams; in `relay` the game's own
  retransmissions cover the moment until ICE is up.

### Testing across two machines and routers

What the user can try (automated tests stay on this PC):
1. Host deburn3-lobby where both players can reach it (a VPS, or one player's PC with TCP + UDP 21810 forwarded on
   its router). Start it with `--public-addr <its public IPv4>` and, to have a fallback, `--turn 1 --turn-ports
   49160-49200` (open those UDP ports too).
2. Each player sets `[online] server = <host>:21810` (nat stays `auto`) and its own name; no `port_offset` change is
   needed on separate machines.
3. One creates a game, the other joins and the host presses START.
4. In each err.log look for: `nat: channel up` (the signalling works; `refused the NAT channel` = an old server),
   `peer '...' connected over ICE: local ... typ X / remote ... typ Y` (X / Y: `host` = same LAN, `srflx` / `prflx`
   = hole punched through the routers, `relay` = through the server's TURN), and `race datagrams ... now go over
   ICE` before the race starts. `ICE failed` repeating with no `connected` line means no path: both routers are
   symmetric NATs (try `--turn 1` on the server) or a firewall blocks UDP. `B3_ONLINE_NATLOG=1` adds libjuice's own
   log (candidate gathering, STUN / TURN answers, connectivity checks).
5. The server log shows each player's `NAT channel of ...` line; with `--log-level debug` the forwarded offers and
   candidates.

Known limit: a player who loses the ICE path mid-race (state DISCONNECTED) falls back to the plain socket in `auto`
until a new offer connects; across the internet that plain path usually does not pass, so the game's own timeouts
decide (host migration, "When the host leaves mid-race").

### Running the server on Linux

The server is portable C++17 plus libjuice's C sources (POSIX sockets and pthreads; nothing Windows-only). On a
Debian / Ubuntu host:

```sh
sudo apt install g++ gcc python3            # a C++17 compiler, a C compiler (libjuice), Python 3 for build.py
git clone <this repository> burnout3 && cd burnout3
python3 port/lobbyserver/build.py --test    # -> build/lobbyserver/deburn3-lobby; fetches the pinned libjuice
                                            #    release from GitHub into build/port/deps/libjuice/ (sha256-checked)
                                            #    on first use; --no-juice builds without STUN / TURN
build/lobbyserver/deburn3-lobby --public-addr 203.0.113.7 --turn 1 --turn-ports 49160-49200
```

`$CXX` / `$CC` choose the compilers (default c++ / cc). Built and tested in WSL Ubuntu 24.04 (g++ 13.3) by on6.

**Ports to open** (firewall and, behind a router, port forwards):
- **TCP 21810**: the Aries lobby (the game's redirector and lobby connection) and deburn3's NAT signalling
  connection (`--port`).
- **UDP 21810**: STUN, and TURN when `--turn 1` (`--stun-port`; 0 turns both off).
- **UDP `--turn-ports` range** (only with `--turn 1`): the relayed addresses, one per relayed player and peer.
  Without `--turn-ports` they are random high ports, which a firewall would have to allow wholesale.
- `--public-addr` is needed when the host's own interface address is not the one players reach (NAT, cloud VMs): it
  is the '@dir' ADDR and the TURN relayed address.

An example systemd unit (`/etc/systemd/system/deburn3-lobby.service`):

```ini
[Unit]
Description=deburn3 lobby server (Burnout 3 PC port online play)
After=network-online.target
Wants=network-online.target

[Service]
User=deburn3
ExecStart=/opt/deburn3/deburn3-lobby --config /etc/deburn3-lobby.conf
Restart=on-failure
NoNewPrivileges=true

[Install]
WantedBy=multi-user.target
```

with `/etc/deburn3-lobby.conf` holding `key = value` lines (`port = 21810`, `public_addr = 203.0.113.7`, `turn = 1`,
`turn_ports = 49160-49200`, `log_level = info`). Logs go to stdout / stderr (journalctl -u deburn3-lobby).


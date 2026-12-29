# rwb: second reader of rv15 (src/eaonline), and first review of the files it left
Comments only. Evidence: `build/coord/second_rwb.json` (28 files), `build/coord/reviews_rwb.json` (10 files).

## Part 1: 5 FIXED, 1 OPEN, the other 23 HOLD

| Verdict | File | What was wrong, and the proof |
|---|---|---|
| FIXED | lobbysession.cpp:165 | "called again every time" after a disconnect: event 5 ends when the api is 'offl' (0x2174EF jumps past 0x218FBA), so it repeats only after 'down' |
| FIXED | onlinemessage.h:17 | entry 8 is also the end of XlUserGetMessage's search: '-lst', '-gat', '-xbl' .. |
| FIXED | dirtynetxbox.h:12 | SocketLookupNew gets the session holder's address (netsession.cpp), not the peer's |
| FIXED | packetsecurity.cpp:20 | what the ticket is for |
| FIXED | tagfield.cpp:293 | SetRaw gives 0 only when the end character is the same too |
| OPEN | lobbyroom.h | rename to `lobbygame.h`: it holds LobbyApiGameT; a room is LobbyApiRoomInfoT in lobbyapi.h. Its comments are corrected |

## Claims checked in the machine code
- **Row 0x21B140 is wrong: CONFIRMED.** 0x21B177-0x21B189 drops the callback when iError is -1 (a refusal). rv15's "repeats after a disconnect" is too broad. The row should be:
  `| 0x21B140 | LobbySessionPoll | When the redirector names no server ('down'), the callback is called again in every update until the time limit; after a time-out ('time') it is not called at all | Once, in both cases | Nothing: the game has its own handler for the lost connection (0x1B9180) | read in the code |`
- **0x217010 LobbyApiCancel: CONFIRMED**, but only ids with bit 0x1000 (4096-8191, 12288-16383 ..) are not cancelled. Needs over 4096 requests in one connection: hardly reachable.
- **0x221320 ProtoAriesBufReserve: CONFIRMED.** A garbage size that is negative makes it read in front of the buffer. Reachable only with the server's key and a partial send with packets waiting: rare.
- **0x214FC0: CONFIRMED.** The state stays '+xbl', and the sign-in screen has no time limit that I could find. Reachable: Xbox Live answers, EA's server does not. The present row there ('-gat') is a different, harmless effect.
- 0x2153B0, 0x222450 and 0x217360 also CONFIRMED; 0x21BA90 agrees with the source, not disassembled.

## Rename wishes of rv15
AGREE: NetTimeZoneOffset, iDirty, bMark, iRank, pGame / pRow, bMessageShown / bMeasure, pQos, and Socket* for BuddySock* / BuddyXmap*; for BuddyLookup* rather `HostLookup*`, because SocketLookup* exists.
Better: eaonline_21c3e0 -> `netutil` (time is half of it), eaonline_21c5c0 -> `netthread` (`netidle` is too near netconnidle).

## Part 2: 10 files recorded
.h and .cpp of cryptrsa, protohttp, protossl, rankquery, buddyxbox. Read whole, not recorded, false comments corrected:
- buddyclient.h / .cpp: from 0x220550 on it is the socket layer; needs the Socket* names, better a file of its own.
- buddyapi.h / .cpp: BuddyApiSetFlags 0x211610 clears bits (-> BuddyApiClearMarks), BuddyApiRequest 0x211960 clears a flag (-> BuddyApiDropFlag), BuddyApiRequestEx 0x2125F0 sets one (-> BuddyApiAddFlag), BuddyApiFindEx 0x211920 sets the callback; iAddr and iArg are pointers.

## New possible mistakes of the original (* also seen in the machine code)

| Address | What happens |
|---|---|
| 0x220DF0 * | 'stat' answers 0 for a connection that failed, so nobody hears of a refusal; each caller waits for its time limit (30 s) |
| 0x224240 * | If the name lookup cannot be started, SslUpdate (0x224551) calls through a null pointer: a crash, rare |
| 0x21E3A0 * | "Appear offline" chosen during a race (state 5 -> 0, pause menu 0x86E70) does not restart the Xbox friends list, nor does going online later: no invites until the next sign-in |
| 0x2258E0 * | A failed mute list leaves the count at -1 if the XDK does not set it: up to 31 KB behind the array are read and sent |
| 0x224400 * | Adds the padding of a record to a length that already holds it; the cipher used has no padding |
| 0x214840 | Every player looked up leaves a task handle open, not only the first step (row 0x214910) |
| 0x214910 | Result 1 with address 0 when the second question cannot be sent; ProcessNATData takes it as found |

Rows to correct: 0x219020 does not free the object, it returns it uncleared (0x21908D); 0x224B40, second half: only for payloads of up to 4 bytes.

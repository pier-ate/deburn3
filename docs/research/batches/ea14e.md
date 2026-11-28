# ea14e: EA SDK buddyclient, the large functions and the update pump (escalation)

Escalation batch, 2026-11-28. Nothing committed. `tools/tuscore.py --cmp`: buddyclient 50/59 -> 57/72 (7 gained,
13 new functions written, 0 lost); buddyapi 66/76 (0 changed, after the BuddyRecT / BuddyClientT header changes).
EA SDK (progress.py eaonline/): 338 matched / 423 attempted / 433.

## Results (src/eaonline/buddyclient.cpp)

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x21C930 | 0x69 | MATCH | 1 | BuddyLangFind, `static __inline` (EBX codes, EDI count; key/out/size on the stack); stays out of line at its two call sites |
| 0x21CAB0 | 0x37 | MATCH | 2 | BuddyNameStrip, plain `static` (ESI); a `static __inline` version vanished (inlined everywhere) |
| 0x21D230 | 0x4E | MATCH | 2 | BuddyClientSetState, plain `static` (EAX client, EDX state) |
| 0x21D2F0 | 0x256 | MATCH | 3 | BuddyClientRosterItem (client, ev): `uList = 0` after the list set-up, `> 0` flag tests, nested single exit |
| 0x21D550 | 0x1A9 | MATCH | 2 | BuddyClientOnPresence: was 108 as `static` (client moved to a register) |
| 0x21EBD0 | 0x30A | MATCH | 3 | BuddyClientConnect: store order pEventUser, pEvent, iPort (rotation rule) |
| 0x21EFA0 | 0x263 | MATCH | 2 | BuddyClientUpdateRec: `goto fail` to the -3 tail placed last, `(x & 0x80204) > 0` |
| 0x21CB70 | 0x17E | NONMATCHING 78 | 2 | RecvChat: EDI saved late in the game; tail merge of the two USER SetStrings |
| 0x21CCF0 | 0x3EB | NONMATCHING 227 | 3 | ParsePresence: register homes; one BuddyLangFind site expanded in the game (153 while it was `static`) |
| 0x21E6E0 | 0x1D1 | NONMATCHING 56 | 2 | OnRoster: the game keeps a zero result in ESI |
| 0x21E8C0 | 0x2BB | NONMATCHING 180 | 1 | XboxFriends (BuddyXboxSetup callback): pointer + down-counter loop |
| 0x21F3A0 | 0x28E | NONMATCHING 97 | 2 | DropRec: iResult in a stack slot, zero in EBX |
| 0x21F630 | 0xC86 | NONMATCHING ~398 | 4 | BuddyClientUpdate (959 insns): structure, calls and blocks follow the game; kind reload in EAX and constant homes differ |
| 0x220DF0 | | not attempted | 0 | BuddySockControl-like ('conn' / 'bind' / 'peer' / 'stat'); its callers 0x2245E5 / 0x224C6F are in protossl (another worker's TU); cdecl, so it can be written on its own later |
| 0x220460, 0x221050, 0x221290, 0x2209B0, 0x220550, 0x2205E0, 0x220760, 0x220B90, 0x220C70 | | not attempted | 0 | the module's older NONMATCHING ones (budget) |

## The message pump

Documented in docs/research/game-architecture.md "BuddyClient: the buddy connection and its message pump":
connect / login record, states 0-7, the lookup poll, timers, the nine request slots, and the per-packet table
(RECV, SEND, BRDC, PING, -1 link up / lost, AUTH, ADMN, RGET, ROST, RNOT, PGET, RADD/RADM, PADD/PDEL, RDEL/RDEM, RRSP,
GRSP/GRVK, GINV, GNOT, EPST, EPGT, USCH, USER), plus the BuddyRecT layout and flag bits.

## Structures

- include/eaonline/buddyclient.h: BuddyPeerT = the lookup object (status, address, poll +8, close +0xC);
  BuddyClientT: iUnk4D4 int (ea13b merge item), aLogin +0x5B0, aUnk6B0 split (resource 0x10, aAddr6C0), pMsgUser /
  pMsgCb +0x8CC / +0x8D0, iRosterLeft +0x8DC, pChange / pChangeUser +0x8E8 / +0x8EC (new BuddyClientChangeT),
  aInvite +0x8F0, aSlots[9] (was 5 + a gap), iRosterDone +0xCF8, aXboxName +0xCFC, iTitleId +0xD60.
- include/eaonline/buddyapi.h: BuddyRecT fields from BuddyClientParsePresence (aName 0x21, aLang, aStatus, aPresence
  = TITL, aExtra, aLangCode, cState); the 8-byte alignment now comes from an anonymous `__int64` union with pEntry
  (+0x100) instead of the guessed `iUnkE8` (EXTR runs over +0xE8).
- BuddyAttrBits 0x21C9A0 takes the event by value (its caller 0x21D2F0 copies it with `sub esp, 0x18`); still MATCH.
- BuddyClientSet8D0 / Set8E8 have their real parameter types (still MATCH).

## New matching rules

ltcg-matching.md "ea14e: non-/GL helpers called in one function and expanded in others; statics change the caller's
convention" (+ one RULES.md line): two copies of a helper the game both calls and expands; no `static` on handlers
the game calls with stack arguments; `(x & m) > 0` for `test` + `ja`/`jbe`; nested single exits share the epilogue;
three adjacent argument stores come out rotated; the `?:` host pointer; the `__int64` union for an 8-aligned struct
passed by value.

## Merge items

- **Not done (budget): ea12a's move of buddyapi.cpp's local buddy-client declarations into
  include/eaonline/buddyclient.h.** Real signatures, now all defined in buddyclient.cpp: BuddyClientConnect(client,
  const char *pHost, int iPort, int iTimeout, const char *pUser, const char *pResource, BuddyClientEventT, void *);
  BuddyClientUpdateRec / BuddyClientDropRec(client, BuddyRecT *, BuddyReqReplyT, void *, int iSeconds);
  BuddyClientUpdate(client) -> unsigned int clock; BuddyClientSet8D0(client, BuddyClientEventT, void *);
  BuddyClientSet8E8(client, BuddyClientChangeT, void *); BuddyClientSendIdle(client, const char *pRes, int iPres,
  int iDelay); BuddyClientDisconnect returns int; BuddyClientCreate returns BuddyClientT *; BuddyClientInviteReply
  reads 3 arguments. buddyapi.cpp still uses `void *pClient` and BuddyApiT * user arguments; BuddyApiT::pClient
  should become `BuddyClientT *` first and the callbacks (BuddyApiAddCb etc.) be typed BuddyReqReplyT /
  BuddyClientEventT / BuddyClientChangeT. Re-score with tuscore --cmp build/ea14e/buddyapi.base.json.
- include/eaonline/eaonline_2262e0.h: EaLookupCreate is (const char *pName, int iTimeoutMs) -> BuddyLookupT *
  (a tail jump to BuddyLookupCreate 0x221050); buddyclient.cpp casts `(int)pName` through the current
  `(int, int)` declaration.
- 0x21DB40 BuddyClientFn21DB40 (the BuddyXbox notify callback, BuddyXboxNotifyT) is a stand-in in
  harness/eaonline/buddyclient.standins.nogl.cpp; write it in buddyclient.cpp.
- Final link: s_aBuddyLangs 0x41CFD4 (2 x 12 bytes; the game's table has one entry before a 0x41CFE0 global),
  g_iBuddyModeR 0x3C5EAC, g_iBuddyModeM 0x3C5EB4.
- Harness: stand-ins BuddyClientFn21EFA0 and BuddyClientConnect removed (real bodies); new stand-ins EaLookupCreate,
  BuddyXboxSetNotify / Setup / GetName / Update, ProtoAriesUpdate / Peek / Recv / Connect, LobbyListGet / Update,
  _stricmp, TagFieldDelete, TagFieldGetToken, BuddyClientFn21DB40; driver calls the four new public functions.

## symbols.csv

13 rows appended with tools/symedit.py (source ea14e): 0x21C930, 0x21CAB0, 0x21CB70, 0x21CCF0, 0x21D230, 0x21D2F0,
0x21D550, 0x21E6E0, 0x21E8C0, 0x21EBD0, 0x41CFD4, 0x3C5EAC, 0x3C5EB4.

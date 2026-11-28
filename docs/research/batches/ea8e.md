# ea8e: EA online SDK, lobbyapi complete (2026-11-28)

Escalation batch. Nothing committed. `tools/tuscore.py --cmp` on every touched TU: lobbyapi 6 -> 27 / 30 (21 gained,
0 lost), protoaries 10 / 11 (0 changed), eaonline_2262e0 9 / 9 (0 changed); lobbysession rebuilt 10 / 11 (as in ea3b:
it includes lobbyapi.h).

## Results (src/eaonline/lobbyapi.cpp)

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x215A30 | 0x90 | MATCH | 2 | LobbyApiReqNew, static (api EBX): queue a request before the first 'ping'; `n = *pp; *pp = r; r->next = n` |
| 0x215AC0 | 0x53 | MATCH | 1 | LobbyApiReqPop, static (cmd EAX, out EDX, api EBX); 'DQUE' takes any |
| 0x215B20 | 0x8B | MATCH | 3 | LobbyApiPingTake, static (addr EBX, (char *)-1 = timed out) |
| 0x215BB0 | 0x63 | MATCH | 1 | LobbyApiSetRoomCount, static (api EBX, room ECX) |
| 0x215C20 | 0x3D | MATCH | 1 | LobbyApiDispatch, static (event EDI): handlers of kind 0..5 |
| 0x215C60 | 0x63 | MATCH | 1 | LobbyApiListPoll, static (api EBX): kind-2 event to changed list slots |
| 0x215CD0 | 0x1D8 | MATCH | 1 | LobbyApiIdle, static (api ESI): ping timeouts + one cache touch |
| 0x215EB0 | 0x3E | MATCH | 1 | LobbyApiPingDone (EaCacheStart callback) |
| 0x215EF0 | 0x1A | MATCH | 1 | LobbyApiPingStart, static (api EAX) |
| 0x215F10 | 0xED | MATCH | 1 | LobbyApiMoved, static (count EAX, room ECX, api EDX) |
| 0x216000 | 0x118 | MATCH | 1 | LobbyApiServDecode, static (out EAX, record ESI) |
| 0x216120 | 0x61 | MATCH | 1 | LobbyApiOnConnect ('news' reply: 'new7' -> conf, kind-3 'conn') |
| 0x216190 | 0xF2 | MATCH | 1 | LobbyApiLogout |
| 0x216500 | 0x30C | MATCH | 1 | LobbyApiRequest |
| 0x216810 | 0x475 | MATCH | 3 | LobbyApiRoomDecode (0x4E0-byte game record) |
| 0x216C90 | 0x5E | MATCH | 1 | LobbyApiExpandColor (9-bit RGB) |
| 0x216CF0 | 0x51 | MATCH | 1 | LobbyApiOnceHandler |
| 0x216D50 | 0x55 | NONMATCHING 9 | 3 | LobbyApiOnce: EDI pop placement |
| 0x216DB0 | 0x51 | MATCH | 1 | LobbyApiCancelOnce, static (id ECX, api EDX); as compiled it frees `&aHandler[id & 0x1000].pUser` for ids 0..5 only (an SDK bug, reproduced) |
| 0x216E10 | 0xE0 | MATCH | 2 | LobbyApiCreate |
| 0x216F50 | 0xB1 | NONMATCHING 29 | 5 | LobbyApiConnect: flush loop entered through an aligned head (+ permuter 240 s, 22 with junk aliases) |
| 0x217010 | 0x54 | MATCH | 1 | LobbyApiCancel |
| 0x217070 | 0x2E2 | MATCH | 1 | LobbyApiUserDecode (0x1B0-byte user record) |
| 0x217360 | 0x1CB3 | NONMATCHING 10 | 3 | LobbyApiUpdate, 2199 instructions: two rows (strcpy base/index order, one push schedule) |

The six already matching (0x216290, 0x2162F0, 0x216330, 0x2163B0, 0x216460, 0x216EF0) stayed MATCH.
Near misses of other TUs (item 2) were not attempted (budget); protoaries 0x221320 (score 1) turned out to be the same
base/index shape as LobbyApiUpdate's open row (ltcg-matching.md "ea8e", "Open").

## The message pump

Written up in docs/research/game-architecture.md "LobbyApi: the lobby connection and its message pump": event
kinds 0-5, the request / reply matching, the state machine 'init' -> 'rdir' -> 'conn' -> 'skey' -> 'idle' (+ 'auth',
'acct', 'offl', 'term'), timeouts and the server clock, and the packet kinds with their records ('+who', '+rom',
'+pop', '+usr', '+uss', '+ust', '+usm', '+rnk', '+snp', '+agm', '+gam', '+sst', '+ses', '+mgm', '+msg', '+bud', '$...',
'~png', 'move' / 'room', 'sele', 'pers', 'auth', 'acct', 'snap', '@tic', '@dir'). The source follows the game's
control flow to 10 rows of 2199, so it can serve as the reference for the port's lobby work.

## Structures (include/eaonline/lobbyapi.h)

LobbyApiT laid out to its full 0x15F8 bytes (state, deadline, ping state, timeouts, key, VERS / autd / perd / conf
records, 'self' user, room, list slots, server address / ports / SESS / MASK, handlers, request list, ids, server
clock, four stat rows, 'serv' record, host name). New: LobbyApiEventT, LobbyApiCallbackT, LobbyApiReqT (0x5C),
LobbyApiRoomT (0x4E0) with LobbyApiOppT / LobbyApiPartT, LobbyApiUserT (0x1B0), LobbyApiServT (0xBC),
LobbyApiRoomInfoT (0x10C), LobbyApiRankT (0xA0). LobbyApiListSlotT's iArg0 / iArg1 are the slot's change callback and
its user pointer (names kept: the fields are shared with LobbyApiOpenList's parameters).

## New matching rules

ltcg-matching.md "ea8e: a whole non-/GL module at once; array-of-struct loops index the element directly" (+ one
line in RULES.md): write a module's statics together with all their callers; `p->a[i].f` instead of an element
pointer; node unlink order; alloc-fail block placement; `if (a != K) {..} else if ..` for a two-way test with a
shared success block; open-coded dispatch copies; memset of a 0x1C-byte row; and the open base/index case.

## Merge items

- ea8e-1 (done, from ea7b): eaonline_2262e0 now uses cryptrsa's EaArc4Init / EaArc4Apply / EaArc4T
  (tools/identrename.py with build/ea8e/arc4.map; include/eaonline/eaonline_2262e0.h includes cryptrsa.h instead of
  its own EaCipherT). symbols.csv notes of 0x226330 / 0x226380 / 0x2264E0 still say EaCipherInit / EaCipherApply.
- ea8e-2: ProtoAriesCreate 0x221420 takes `int iBufSize` (unused; LobbyApiCreate passes 0x8000): protoaries.h /
  protoaries.cpp / protoaries.drv.cpp changed.
- ea8e-3: lobbyapi.cpp declares locally TagFieldMerge 0x213D40, TagFieldSetCrypt 0x213B70, TagFieldSetAddress 0x213770,
  TagFieldGetHex 0x2141D0, TagFieldGetStruct 0x2142B0 (tagfield module, not written yet), EaCacheUpdate 0x222450,
  CryptStrCmpI 0x222E60, CryptArc4Text 0x2229C0 (with `const char *` key), BuddyHexFormat 0x220700, and
  ProtoAriesTick 0x243210 = NetConnElapsed with the transport passed (the module passes an argument the tick ignores).
- ea8e-4: lobbysession.cpp / lobbytracker.cpp / rankquery.cpp still declare LobbyApiRequest / Connect / GetRecord /
  CloseList / Cancel with `void *` api and their own names (rankquery's LobbyApiCancelRequest = LobbyApiCancel 0x217010,
  `(api, id)`; its second parameter is an id, not a pointer). lobbyapi.h now declares all of them.

## Proposed symbols.csv rows

0x00215A30,LobbyApiReqNew,func,custom,likely,ea8e,"static; api EBX; (cmd, cb, user) -> 0x5C-byte request queued before the first 'ping'"
0x00215AC0,LobbyApiReqPop,func,custom,likely,ea8e,"static; cmd EAX, out EDX, api EBX; oldest request if its kind matches ('DQUE' any)"
0x00215B20,LobbyApiPingTake,func,custom,likely,ea8e,"static; address EBX ((char *)-1 = timed out); (api, out, tick)"
0x00215BB0,LobbyApiSetRoomCount,func,custom,likely,ea8e,"static; api EBX, room ECX; (count): slot-0 room row T + text"
0x00215C20,LobbyApiDispatch,func,custom,likely,ea8e,"static; event EDI; (api): handlers of the event kind 0..5"
0x00215C60,LobbyApiListPoll,func,custom,likely,ea8e,"static; api EBX: kind-2 event to each list slot whose LobbyListUpdate > 0"
0x00215CD0,LobbyApiIdle,func,custom,likely,ea8e,"static; api ESI: 'ping' timeouts, one slot-1 user cache touch per update"
0x00215EB0,LobbyApiPingDone,func,cdecl,likely,ea8e,"EaCacheStart callback (_, result, api): ping result +0x18, retry 3, next ping +0x14"
0x00215EF0,LobbyApiPingStart,func,custom,likely,ea8e,"static; api EAX: EaCacheStart(cache, server addr, LobbyApiPingDone, api)"
0x00215F10,LobbyApiMoved,func,custom,likely,ea8e,"static; count EAX, room ECX, api EDX; (name, flags): kind-4 'move', clears slots 1 and 5"
0x00216000,LobbyApiServDecode,func,custom,likely,ea8e,"static; out EAX, record ESI: I T SF CF O S N D P (0xBC bytes)"
0x00216120,LobbyApiOnConnect,func,cdecl,likely,ea8e,"'news' reply callback: 'new7' text -> conf record, kind-3 'conn'"
0x00216810,LobbyApiRoomDecode,func,cdecl,likely,ea8e,"(LobbyApiRoomT 0x4E0, record): IDENT NAME .. OPIDn .. PARTSIZEn .. SESS"
0x00216C90,LobbyApiExpandColor,func,cdecl,likely,ea8e,"(rgba out, 9-bit color; 0 = white)"
0x00216CF0,LobbyApiOnceHandler,func,cdecl,likely,ea8e,"handler LobbyApiOnce registers: calls once, unregisters, frees"
0x00216D50,LobbyApiOnce,func,cdecl,likely,ea8e,"(api, kind, cb, user) -> handler id"
0x00216DB0,LobbyApiCancelOnce,func,custom,likely,ea8e,"static; id ECX, api EDX (as compiled only ids 0..5)"
0x00217010,LobbyApiCancel,func,cdecl,likely,ea8e,"(api, id): drops a request's callback, -1 = all; handler ids -> 0x216DB0"
0x00217070,LobbyApiUserDecode,func,cdecl,likely,ea8e,"(LobbyApiUserT 0x1B0, record): I N F A P S X G AT CL LV MD WT WI R US HW RP MA LA"
0x00213D40,TagFieldMerge,func,cdecl,guess,ea8e,"(record, len, fields): copies name=value fields in (LobbyApiRequest)"
0x00213B70,TagFieldSetCrypt,func,cdecl,guess,ea8e,"(record, len, name, key, value): PASS with the redirector MASK"
0x00213770,TagFieldSetAddress,func,cdecl,guess,ea8e,"(record, len, name, addr)"
0x002141D0,TagFieldGetHex,func,cdecl,guess,ea8e,"(data, out, bytes): SKEY"
0x002142B0,TagFieldGetStruct,func,cdecl,guess,ea8e,"(data, out, size, format \"l*\")"
0x00222450,EaCacheUpdate,func,cdecl,guess,ea8e,"(cache): per-update address-cache work (LobbyApiIdle)"

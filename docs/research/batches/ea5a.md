# ea5a: EA online SDK buddyclient (2026-11-28)

New TU src/eaonline/buddyclient.cpp (+ include/eaonline/buddyclient.h, harness/eaonline/buddyclient.{drv,standins.nogl}.cpp).
The task's "ea-w22..w26 buddyclient" are really waves ea-w13..w17 of `python build/agent_ea1/waves.py` (w22-w26 are
protossl / cryptmd5 / buddyxbox). TU boundary 0x21C930-0x221320 (config/tu_split_eaonline.csv ea14) checked against
lobbylist (ends 0x21C3E0), ea4b's 0x21C3E0 / 0x21C5C0 modules and protoaries (starts 0x221320): consistent.
Result: 29 functions written, 28 MATCH (all via the harness itself; `progress.py eaonline/buddyclient`: no DATA? lines).

## Results

| va | size | status | note |
|---|---|---|---|
| 0x21C9A0 | 48 | MATCH | `BuddyAttrBits` handler: ATTR flags bit 20 -> 24, bits 18-19 |
| 0x21C9D0 | 71 | MATCH | `BuddyClientInitLists` (hash table 0x2222B0(1000,2000), LobbyListCreate(100,100,0)) |
| 0x21D700 | 116 | MATCH | `BuddyClientReply(client, BuddyEventT ev, slot)`: see rules |
| 0x21D960 | 136 | MATCH | `BuddyClientAddRec` (copy 0x108-byte record, table + list insert, OR the flags) |
| 0x21D9F0 | 128 | MATCH | `BuddyClientClearFlags` |
| 0x21DDD0 / 0x21DDE0 | 10 / 25 | MATCH | `BuddyClientGetBuf` (+0x128), `BuddyClientSetDebug` |
| 0x21DE00 | 131 | MATCH | `BuddyClientSetProduct` (locale "enus" -> 4 shorts) |
| 0x21E140 | 81 | MATCH | `BuddyClientCheckName(client, name)`: -3 for empty, '/', '@', '.' unless +0x20 |
| 0x21E1A0 | 64 | MATCH | `BuddyClientFind` (result local = 0, single exit) |
| 0x21E2D0 | 33 | MATCH | `BuddyClientNameAt` (result local = 0) |
| 0x21E300 / 0x21E320 / 0x21E350 / 0x21E390 / 0x21E490 / 0x21E550 / 0x21E570 | 15-58 | MATCH | ResetLogin, SetUnk, Login, SetPresence, Send ('SEND' -> 0x21D780), Set8D0, Set8E8 |
| 0x21F210 / 0x21F290 / 0x21F320 | 115 / 142 / 123 | MATCH | Xbox friends hooks ("BuddyApi: Doing %s Action") |
| 0x2206A0 / 0x220700 | 92 / 89 | MATCH | `BuddyHexParse` / `BuddyHexFormat` ("$" + 16 hex digits, 64-bit) |
| 0x2208D0, 0x220900, 0x220F90 | 39 / 168 / 45 | MATCH | NetStop, `BuddySockCreate`, `BuddyXboxControl` ('xmap' / 'xdns') |
| 0x221020, 0x221250 | 38 / 60 | MATCH | `BuddyLookupFree`, `BuddyNetShutdown` (tail jump to the XDK cleanup) |
| 0x2209B0 | 133 | NONMATCHING 6 | `BuddySockClose`: the game stores `pSock->pNextFree` after `push 0` (EaUnlock arg), ours before; tried a named pointer for the store and the earlier for(;;) unlink; best 6 |

Not reached (budget): 0x21C930 (105, ebx/edi register params), 0x21CAB0 / 0x21CAF0 / 0x21D230 / 0x21D280 / 0x2207E0 /
0x220550 / 0x220760 (static register-convention helpers: need their callers in this TU first; 0x220A40 calls 0x220760,
and inlines the 0x2207E0 error map), 0x21CA20 (141), 0x21E4C0, 0x220A40, 0x220AD0, 0x220B90, 0x2205E0, 0x221050,
0x221190 / 0x221290 (sockaddr), 0x21D780, 0x21DD10, 0x21DE90, 0x21DA70, 0x21E3A0, 0x21E5F0, 0x21E1E0, 0x21D840,
0x21DBD0, 0x21D0E0, 0x220C70, 0x21CB70, 0x220DF0, 0x21D550, 0x21E6E0, 0x21DF60, 0x21D2F0, and the six large ones.

## New facts (rules)

- A protocol handler's arguments after the client are one by-value struct (`BuddyEventT`: 5 ints + the parsed record
  string); the callee passes `&ev` (= address of the first stack argument after the client) as the event pointer to
  the request's reply callback. Write the handler as `(BuddyClientT *c, BuddyEventT ev, int iSlot)`, with a local
  `pClient`-style copy only where the game keeps the client in EBX.
- Request slots (5 x 20 bytes at +0x904) are indexed through `int *` arithmetic in the game: `piRow = (int *)c + slot * 5`
  and fields `piRow[0x242..0x245]` (a struct array folds the 0x904 base into the displacement; the game does not).
  The 5th field (callback) is read as `piRow[0x245]`, the argument as `((int *)c)[slot * 5 + 0x244]`.
- Single exit with a pre-set result local (`p = 0; if (a) { if (b) p = ...; } return p;`) reproduces the game's
  `xor eax,eax` first / `mov eax, ecx` in the arm (NameAt) and the register-held zero (Find, AddRec).
- 64-bit hex parse: shift first, `llValue <<= 4; ...; llValue |= c;` with `for (p++, c = *p; c; c = *++p)`.
- Linked-list unlink as `while (*pp) { if (*pp == s) { *pp = s->pNext; break; } pp = &(*pp)->pNext; }` matches
  the game's loop (not the `if (head) for(;;)` form).

## Merge items

- none for include/ (new header include/eaonline/buddyclient.h only; nothing existing changed).
- config/tu_split_eaonline.csv: ea14 stays (0x21C930-0x221320).

## Proposed symbols.csv rows

0x0021C9A0,BuddyAttrBits,func,cdecl,likely,ea5a,"handler(client, 5 ints, record): ATTR flag bits"
0x0021C9D0,BuddyClientInitLists,func,cdecl,likely,ea5a,"creates the name table 0x2222B0 and the LobbyList (+0x8C4/+0x8C8)"
0x0021D700,BuddyClientReply,func,cdecl,likely,ea5a,"(client, BuddyEventT by value, slot): fires the slot's reply callback when the ID tag matches"
0x0021D960,BuddyClientAddRec,func,cdecl,likely,ea5a,"(client, record 0x108 bytes): add or merge, OR the flags"
0x0021D9F0,BuddyClientClearFlags,func,cdecl,likely,ea5a,"(client, name, mask): clears bits, drops the record when 0x1C0204 is clear"
0x0021DDD0,BuddyClientGetBuf,func,cdecl,likely,ea5a,"client + 0x128"
0x0021DDE0,BuddyClientSetDebug,func,cdecl,likely,ea5a,"(client, level, cb) +0x9B8/+0x9BC"
0x0021DE00,BuddyClientSetProduct,func,cdecl,likely,ea5a,"(client, title, sku, locale, allowDots, unk)"
0x0021E140,BuddyClientCheckName,func,cdecl,likely,ea5a,"(client, name): 0 or -3"
0x0021E1A0,BuddyClientFind,func,cdecl,likely,ea5a,"(client, name) -> record"
0x0021E2D0,BuddyClientNameAt,func,cdecl,likely,ea5a,"(client, index < 20) -> name at +0x9C4 + 0x27 * i"
0x0021E300,BuddyClientResetLogin,func,cdecl,likely,ea5a,"clears +0x1D4 / +0x2D4 / +0x4D8"
0x0021E320,BuddyClientSetUnk,func,cdecl,likely,ea5a,"(client, name) copies into +0x1D4 once a product is set"
0x0021E350,BuddyClientLogin,func,cdecl,likely,ea5a,"(client, pass, locale) TagFieldSetString into +0x2D4"
0x0021E390,BuddyClientSetPresence,func,cdecl,likely,ea5a,"+0x4D8"
0x0021E490,BuddyClientSend,func,cdecl,likely,ea5a,"-> 0x21D780 with tag 'SEND'"
0x0021E550,BuddyClientSet8D0,func,cdecl,likely,ea5a,"(client, a, b): +0x8D0 = a, +0x8CC = b"
0x0021E570,BuddyClientSet8E8,func,cdecl,likely,ea5a,"(client, a, b): +0x8E8, +0x8EC"
0x0021F210,BuddyClientFn21F210,func,cdecl,likely,ea5a,"Xbox friends hook: sets flag 0x80000, then 0x21EFA0"
0x0021F290,BuddyClientFn21F290,func,cdecl,likely,ea5a,"Xbox friends hook: sets flag 0x20000"
0x0021F320,BuddyClientFn21F320,func,cdecl,likely,ea5a,"Xbox friends hook"
0x002206A0,BuddyHexParse,func,cdecl,likely,ea5a,"(__int64 *out, len >= 8, \"$hex\")"
0x00220700,BuddyHexFormat,func,cdecl,likely,ea5a,"(char *dst, const __int64 *src): \"$\" + 16 hex digits; table 0x3C5EBC"
0x002208D0,BuddyClientNetStop,func,cdecl,likely,ea5a,"0x21C870 + hook removal, clears 0x41CFEC"
0x00220900,BuddySockCreate,func,cdecl,likely,ea5a,"(family, type, proto): socket + FIONBIO + SO_BROADCAST for UDP, list head 0x41CFE4"
0x002209B0,BuddySockClose,func,cdecl,likely,ea5a,"(sock): unlink, shutdown, closesocket, free chain 0x41CFE8"
0x00220F90,BuddyXboxControl,func,cdecl,likely,ea5a,"(tag 'xmap' / 'xdns', a, b) sets 0x41CFEC / 0x41CFF0"
0x00221020,BuddyLookupFree,func,cdecl,likely,ea5a,"destructor stored at +0x0C of the object 0x221050 creates"
0x00221250,BuddyNetShutdown,func,cdecl,likely,ea5a,"hooks off, closes every socket, tail jump XDK cleanup 0x339834"

## Context pack gaps

No ctxpack for EA TUs. The task text named waves w22..w26; the buddyclient waves are w13..w17 (waves.py). Callee
names for 0x21C5C0.. / 0x222010.. (ea4b / allocator modules) are placeholders (`EaLock`, `EaTableFind`, ...) in the
harness stand-ins; rename them when those TUs get headers.

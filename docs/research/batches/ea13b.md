# ea13b: EA SDK buddyclient and lobbysession (Sonnet)

buddyclient 45/57 -> 50/59 (5 gained, 0 lost, tuscore --cmp); lobbysession 10/11 -> 14/15 (4 gained, 0 lost).
EA SDK overall (progress.py): 326 / 395 attempted / 433.

## Results

| va | name | status | attempts | note |
|---|---|---|---|---|
| 0x21D0E0 | BuddyClientSendPresence | MATCH | 1 | static, client in ESI; written with its caller 0x21E3A0; the 4-byte field at +0x4D4 is read through `*(int *)pClient->aUnk4D4` |
| 0x21E3A0 | BuddyClientSendIdle | MATCH | 1 | was 9: only the ESI convention of the callee |
| 0x21CAF0 | BuddyNameSplit | MATCH | 3 | static; parameter order (iTagLen, iResLen, pSrc, pTag, pRes): the ints first land on the stack, the three pointers last take EAX / EBX / EDI |
| 0x21DBD0 | BuddyClientAddReply | MATCH | (with 0x21CAF0) | was 15: call set-up only; call is `BuddyNameSplit(4, 0x10, aText, tag, res)` |
| 0x21DF60 | BuddyClientRosterOpen | MATCH | 1 | (client, callback, user) -> pList; sends 'EPGT' then two 'RGET' (lists B and I) |
| 0x21AE50 | LobbySessionParseList | MATCH | 2 | static: record in EBX, (list, name) on the stack; params (pList, pName, pRecord) |
| 0x21AEB0 | LobbyRemapInit | MATCH | 4 | static, session in EAX; XBOX_REMAP list into g_aLobbyHosts (0x41CE00, 9 x 12 bytes) |
| 0x21B220 | LobbySessionOnSendReply | MATCH | 1 | callback of the 'pers' request, not in the task list but needed as the 0x21B2A0 callback address |
| 0x21B2A0 | LobbySessionOnReply | MATCH | 3 | the function holding the calls at 0x21B326 / 0x21B32D / 0x21B38C |

Not written: 0x21CB70, 0x220DF0, 0x21D550, 0x21E6E0, 0x21D2F0 (their only callers are inside
the over-600-byte functions 0x21E6E0 / 0x21F630 and 0x2245xx, and 0x21CB70's / 0x21D550's are in 0x21F630; ran out of tool budget before starting those).
0x21DF60 turned out to be a plain cdecl function, not a static.

## Rules

- **Static parameter order with five parameters:** when the game keeps three pointers in registers and two ints on the
  stack, declare the ints FIRST: (iTagLen, iResLen, pSrc, pTag, pRes). Reordering only the pointers (ea10e sweep) never
  moved the ints out of registers. The register-taking parameters are the LAST ones.
- **A switch-less code chain after a store:** `pSession->iInfo298 = pMsg->iCode;` then `int iCode = pMsg->iCode;` tested
  against 0 and the 4cc constants keeps the code in EAX (comparing `pMsg->iCode` repeatedly caches it in ESI).
- **Strength-reduced loop test:** `cmp esi, 0x41ce64` on a pointer that steps by the element size is `iCount < 8` over
  an indexed global (`g_aLobbyHosts[iCount].x`), not a pointer loop.
- **Multi-character constants:** read the immediate as big-endian text: `push 0x73656375` is 'secu' (NetConnStatus),
  `0x70657273` is 'pers'. Do not read the bytes in memory order.
- **Zeroing order:** `i = 0; iCount = 0; for (; iCount < 8; i++)` gives `xor edi; xor ebx` as the game.

## Merge items

- include/eaonline/buddyclient.h: no edits. `*(int *)pClient->aUnk4D4` (+0x4D4) and `*(int *)(pClient->aUnkCF7 + 1)` (+0xCF8) read
  members that should become named ints. BuddyClientSendIdle / RosterOpen prototypes live in harness/eaonline/buddyclient.drv.cpp.
- include/eaonline/lobbysession.h: no edits; LobbyPersonaListT (+0x80, 4 x 0x20 names + count at +0x100) and LobbyHostT
  are local to src/eaonline/lobbysession.cpp (aUnk80 / aUnk49C / aUnk8D4 still unnamed in the header).
- BuddyXboxControl takes FOUR arguments in the game's callers in 0x21AEB0 (lobbysession.cpp declares the 4-argument form
  locally; buddyclient.cpp defines the 3-argument one).
- Data to place at the game's address in the final link: g_aLobbyHosts 0x41CE00 (defined in lobbysession.cpp).
- Harness: stand-in BuddyClientFn21D0E0 removed (now a static); lobbysession standin `LobbySessionOnReply` replaced by real
  bodies, stand-ins added for TagFieldGetListItem, LobbyApiGetRecord, SocketInTextGetAddr, BuddyXboxControl (4 args), sscanf,
  NetMd5Digest; buddyclient stand-ins added for NetConnStatus, TagFieldSetToken, TagFieldSetHex, LobbyListSetMode.

## Proposed symbols.csv rows

```
0x0021D0E0,BuddyClientSendPresence,func,cdecl,likely,ea13b,"static (client in ESI): builds the presence record (EX/P/STAT/PROD/EXTR/SESS/ATTR) and sends 'PSET'; clears the deadline +0x4DC"
0x0021AE50,LobbySessionParseList,func,cdecl,likely,ea13b,"static (record in EBX, list, name on the stack): up to four 0x20-char PERSONAS items -> list, count at +0x80"
0x0021AEB0,LobbyRemapInit,func,cdecl,likely,ea13b,"static (session in EAX): XBOX_REMAP list of the conf record into g_aLobbyHosts 0x41CE00, then BuddyXboxControl xmap / xdns"
0x0021B220,LobbySessionOnSendReply,func,cdecl,likely,ea13b,"(api, msg, session) callback of the 'pers' request"
0x0021B2A0,LobbySessionOnReply,func,cdecl,likely,ea13b,"(api, msg, session) callback of the 'auth' request: NAME / PERSONAS / CPAT / CDEV, sends 'pers'"
0x0041CE00,g_aLobbyHosts,data,,likely,ea13b,"9 x {addr, mask, key} XBOX_REMAP entries"
```

## Context-pack notes

No ctxpack existed for this batch; the owner of 0x21B2A0 was found from `--callers` (0x21B326 lies in it, not in 0x21B1A0), and
`xbedis --callers` prints a wrong list of "callers" for a prefix address (whole symbol list) when the target has none below.

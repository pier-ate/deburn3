# ea23e: EA SDK escalation, rankquery / xluserxbox / protoaries / protohttp / lobbytracker (Opus)

2026-11-29. Plain `/O2 /Ob1` (non-/GL) EA SDK code. **5 new MATCH, 0 lost** (`tuscore.py --cmp` against
build/ea23e/*.base.json for every touched TU, plus buddyclient and lobbyapi, which include the changed
protoaries.h): rankquery 11 -> 15 / 18, xluserxbox 11 -> 12 / 13; ProtoAriesUpdate 417 -> 17, which becomes a MATCH
once a protossl.h merge item is applied (see below).

| va | name | before -> after | lever |
|---|---|---|---|
| 0x21A6E0 | RankQueryStatus | 12 -> MATCH | **behaviour bug**: the 'list' query without flag 2 returns -6, not 0 |
| 0x21AD80 | RankQueryFunc_21AD80 | 15 -> MATCH | selector switch written `default:` first, then the cases in the game's body order |
| 0x21A500 | RankQueryCreate | 44 -> MATCH | `pSlots = pQuery->aSlot; pQuery->pSlots = pSlots;`, memset and `pSlots[i].f` through the local |
| 0x21A460 | RankQuerySet | 53 -> MATCH | the per-name hash through `static __inline RankHashStrInline` (a copy of the out-of-line RankHashStr) |
| 0x210D80 | XlUserGetName | 29 -> MATCH | `int iResult = 0;` set on both arms (else-if); **behaviour bug**: the name is at +0x35 (after its length byte at +0x34), not +0x39 |
| 0x221630 | ProtoAriesUpdate | 417 -> 17 | `__forceinline` reset helper, `void` return, one iResult for the accept length and the results, direct SslConnect test, chained `iRecvTotal = iRecvGot = ..` |

Not improved (all forms recorded in the annotations): XlUserFn_210BB0 0x210BB0 (7), ProtoHttpCreate 0x219020 (9),
RankQueryMatch 0x21A3C0 (20), LobbyTrackerOnView 0x21B860 (51: all 120 orders of the switch arms), RankQueryGetField
0x21ACA0 (99). Not attempted: ProtoHttpUpdate 0x2190E0 (266), ProtoHttpRequest 0x219570 (404), BuddyXboxDiff
0x225FD0 (237), RankQueryListDone 0x219F10 (48).

## Rules

- **A `static __inline` helper with a malloc / free call stays out of line under `/Ob1`; the game expanded it.**
  ProtoAriesNewRecv (free the old buffer, malloc 13, write a 12-byte header) was called out of line at all three
  sites (ours 374 instructions, the game 441): `static __forceinline` -> 417 to 86. Compare the instruction counts
  first: a large deficit with a `call` to a TU-local helper is this. The bl=0xFF / esi=4 constants the old note
  blamed came for free once it was expanded.
- **A function whose exits never set EAX returns void.** ProtoAriesUpdate's returns are bare `pop; ret` after
  SslDestroy; `int` + `return 0` added an `xor eax,eax` on every exit (86 -> 52 with the next rule).
- **A store of a call result into a stack slot that is never read back is an address-taken variable reused.**
  The game writes the SslSend / SslRecv results to [esp+0x24], the slot whose address it passed to SslAccept as the
  address length: one `iResult` serves both (`iResult = 0x10; SslAccept(.., &iResult)`). A result that the game
  does not store (SslConnect) was tested directly, not assigned.
- **Read cdecl argument roles off the push order, also for forwarders.** `push 0x10; lea eax,[..]; push eax` is
  (.., pointer, 0x10). SslControl 0x224C50 only forwards its arguments, so its own MATCH proves nothing about their
  types; BuddySockControl 0x220DF0 memsets argument 3 by argument 4, so they are (void *pBuf, int iLen).
- **A selector switch whose tree falls into the default block right after the compares is written default first**
  (RankQueryFunc_21AD80; ea17e's rule for message types, here for a 3-case integer switch with an `iSel == -91`
  `sete` tail).
- **A static helper the game calls at one site and expands at another needs a `static __inline` copy** (ea14e),
  also when the expansion is the whole reason for the register homes: RankQuerySet's written-out loop put the
  sum in ESI and lost pSlot's EDI; the copy's own uHash variable gave the game's EDX sum (53 -> MATCH).
- **A pointer local assigned to a member and then used** is not the same as reading the member back: RankQueryCreate
  kept the slot base in EBX only with every later use (the memset and the loop) through the local; the local
  used for the memset alone, with the loop on `pQuery->aSlot[i]`, scored 43 (the old note's "local slot base"
  try scored 86 in some other form).
- **Behaviour bugs hide behind "block layout" notes.** Two of the five gains were wrong constants (a return value,
  a buffer offset). Read the game's immediates and displacements before any source-form search.

## Merge items

- **include/eaonline/protossl.h + src/eaonline/protossl.cpp (ea22e's area):** `int SslControl(SslT *pSsl, int
  iSelect, void *pBuf, int iLen)` (now `int iValue, void *pValue`), and `BuddySockControl(int iSock, int iSelect,
  void *pBuf, int iLen)` at protossl.cpp:19. Then in src/eaonline/protoaries.cpp write `SslControl(pAries->pSsl,
  'peer', &pAries->uFamily, 0x10)` and `SslControl(pAries->pSsl, 'bind', &Sock, 0x10)`: ProtoAriesUpdate 0x221630
  then MATCHes (checked with casts in place, 12 / 12). protohttp's `SslControl(.., 'stat', 0, 0)` calls are unchanged.
- include/eaonline/protoaries.h: ProtoAriesUpdate now returns `void` (done here; buddyclient and lobbyapi
  rebuilt: 0 changed). harness/eaonline/buddyclient.standins.nogl.cpp still defines an `int` stand-in, harmless
  (no shared header, the caller ignores the result).

No new symbols.csv rows.

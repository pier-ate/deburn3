# ea11e: EA online SDK, buddyapi completed (2026-11-28)

Escalation batch. Nothing committed. Files touched: src/eaonline/buddyapi.cpp, include/eaonline/buddyapi.h,
harness/eaonline/buddyapi.{drv,standins.nogl}.cpp, config/symbols.csv (symedit.py), docs (this file, RULES.md,
ltcg-matching.md "ea11e", PROGRESS.md).

`tools/tuscore.py --cmp`: buddyapi 48/57 -> **66/76** (18 gained, 0 lost); buddyclient 38/45 (0 changed; it includes
buddyapi.h, rebuilt directly: 38). `progress.py eaonline/buddy`: EA online SDK 299 matched / 361 attempted / 433.
Budget ran out before buddyclient's statics (0x21CAB0, 0x21D230, 0x21CAF0 and their large callers) and the ea8a merge item
(buddyclient.cpp including buddyxbox.h): not attempted.

## Results (src/eaonline/buddyapi.cpp)

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x210F00 | 70 | MATCH | 1 | BuddyApiAddEntry, static (api EAX; name, mark bits on the stack): 0x28-byte node on pEntries |
| 0x210F50 | 194 | MATCH | 2 | BuddyApiAddCb (request reply callback): `bSkip` flag set in every switch case (rule 4) |
| 0x211020 | 99 | MATCH | 1 | BuddyApiMakeEntry (was 67): memset of the 0x14 entry |
| 0x211090 | 178 | NONMATCHING 45 | 3 | BuddyApiApply (api, BuddyRecT old, BuddyRecT new by value): shared MakeEntry tail |
| 0x211150 | 148 | NONMATCHING 53 | 3 | BuddyRosterOldestMsg: two *pTime tails |
| 0x211880 | 160 | MATCH | 2 | BuddyApiRosterCb (roster loaded): index zeroed before the roster test |
| 0x211960 | 365 | MATCH | 3 | BuddyApiRequest: inline `BuddyApiOnline` test, tMsg store order iCode, iType, pText |
| 0x211AD0 | 102 | MATCH | 1 | BuddyApiCountFlag (was 44): `int iIndex = 0;` + `for (; ..)` |
| 0x211C80 | 71 | MATCH | 1 + 22 scratch | BuddyRosterIsInGame (was 52): inline getters (rule 1) |
| 0x211CD0 | 155 | MATCH | 2 | BuddyRosterSend: inline pending test |
| 0x211DA0 | 197 | MATCH | 2 | BuddyApiBlock: pFindCb / pFindUser store order |
| 0x211E70 | 119 | MATCH | 1 | BuddyApiLookup (was 31): inline BuddyApiFindEx copy (rule 2) |
| 0x211EF0 | 205 | MATCH | 4 | BuddyApiRespond: inline BuddyApiFindEx copy |
| 0x211FC0 | 213 | MATCH | 4 | BuddyApiSendAction: inline BuddyApiFind + pending copies |
| 0x2120C0 | 604 | MATCH | 1 | BuddyApiSendText (TYPE=C USER BODY SECS=259200; ',' broadcasts) |
| 0x212320 | 166 | MATCH | 3 | BuddyApiProbeLimit: inline IsInGame + early index zero |
| 0x212450 | 334 | NONMATCHING 116 | 5 | BuddyApiDropOldest: six locals set before the roster test, the count tested once |
| 0x2125F0 | 505 | NONMATCHING 130 | 1 | BuddyApiRequestEx: first draft |
| 0x2127F0 | 288 | MATCH | 1 | BuddyApiRosterEventCb ('pget' / 'ginv' handler) |
| 0x212910 | 212 | MATCH | 1 | BuddyApiFlush (per-frame update, 600 s invite timeout) |
| 0x212B00 | 352 | NONMATCHING 151 | 1 | BuddyApiConnectCb: first draft |
| 0x212C60 | 424 | MATCH | 3 | BuddyApiChatDispatch: inline `BuddyApiMsgRoom` with a branch-set local (rule 1) |
| 0x212E60 | 242 | MATCH | 2 | BuddyApiInit: `p = 0` in the fail arm, shared `return p` |
| 0x211500 | 118 | NONMATCHING 16 | 2 | BuddyRosterSetMark (was 23): inline BuddyEntryDropMsg; entry ebp vs edi |
| 0x2114B0 | 80 | NONMATCHING 2 | 1 | BuddyRosterFreeMsg: unchanged (eax/ecx tie), now through the inline drop helper |
| 0x2117A0, 0x210DE0, 0x2116E0 | | NONMATCHING 12 / 15 / 54 | 0 | not attempted |

0x211880, 0x2127F0 and 0x212B00 were missing from the ea1 function list (Ghidra missed the callback starts);
0x212B00 was a stand-in.

## New matching rules

ltcg-matching.md "ea11e: non-/GL modules inline their own getters; dead stores are inlined locals" (+ one RULES.md line):
1. A stored-but-never-read stack slot (`mov [esp+N],reg`, often a dead parameter slot) is the result or local of an
   inlined `static __inline` function assigned on two paths (null-checking getter, `r = 1; if (..) r = f(); return r;`).
   Plain locals, parameters, one-member structs and arrays do not keep the store (build/agent_ea11e/ig.cpp, 22 variants).
2. An inlined copy of BuddyApiFind / BuddyApiFindEx fixes the block order of a `||` early-return chain.
3. Locals zeroed before the first test: `int i = 0;` at the declaration and `for (; i < n; i++)`.
4. A flag assigned in every switch case gives `sete` + the shared tail; memset of a 0x14-byte allocation gives five
   dword stores; an 8-byte member makes struct-local callers align their frame.

## Header changes (include/eaonline/buddyapi.h, EA-only)

- BuddyRecT: `__int64 iUnkE8` (aPresence shortened to 0x63): the struct is 8-aligned and 0x108 bytes, as the client's
  0x108-byte copies and the `and esp,-8` frames of its local users show (offset a guess).
- BuddyEntryT: +4 is `unsigned short usNewMsg` (0x212C60 stores a word) + usUnk06.
- BuddyMsgT moved up and completed (0x18 bytes: iType, iArg04, iCode, uTime, uFlags, pText).
- BuddyApiT: uTick +0x54, pPgetCb/pPgetUser +0x60, uInviteTime +0x68, aInviteName[0x20] +0x6C, iUnk8C, iMsgLimit +0x9C,
  iTextMax +0xA4, iDoneCode/iDoneArg +0xBC/+0xC0; pRosterCb typed BuddyRosterCallbackT (entry, what).
- 18 new prototypes (the module's remaining functions; 0x210F00 stays a static of the TU).

## Merge items

- ea11e-1: buddyapi.cpp declares its buddy-client callees locally with descriptive names, under the addresses:
  BuddyClientUpdateRec 0x21EFA0 (buddyclient.cpp: BuddyClientFn21EFA0), BuddyClientDropRec 0x21F3A0, BuddyClientBlockRec
  0x21F210 (symbols: BuddyClientFn21F210), BuddyClientRosterSend 0x21F320 (BuddyClientFn21F320), BuddyClientAction
  0x21F290 (BuddyClientFn21F290), BuddyClientInviteReply 0x220460, BuddyClientUpdate 0x21F630, BuddyClientCreate
  0x21DD10, BuddyClientRosterOpen 0x21DF60, BuddyClientSet8D0 / Set8E8 (0x21E550 / 0x21E570: the message and roster
  event handlers), BuddyClientGetBuf 0x21DDD0, BuddyClientResetLogin 0x21E300. When buddyclient.cpp writes them,
  move the prototypes to buddyclient.h and rename the symbols.csv BuddyClientFn* rows.
- ea11e-2: include/cg1/buddyclient.h (game view, not edited): BuddyRosterSend 0x211CD0 is `(entry, cb, user)`, not
  `(entry, int a, int b)`; BuddyApiFlush 0x212910 is the per-frame update; BuddyApiRespond 0x211EF0 answer 2 = decline.
- ea11e-3 (from ea8a, not done): buddyclient.cpp should include include/eaonline/buddyxbox.h instead of its loose
  BuddyXboxSetCb / Command / SetHook declarations.
- harness: buddyapi.standins.nogl.cpp drops the stand-ins of the functions now written (RequestEx, ProbeLimit, AddCb,
  Init, Send, ConnectCb, ChatDispatch, Request) and adds the client / tagfield / CRT callees (strchr, sprintf);
  __chkstk (0x2120C0's 0x1298-byte frame) is left unresolved.

## symbols.csv

Applied with tools/symedit.py: ea10a's 9 rows, 25 ea11e rows (every new buddyapi function + 6 buddy-client callees +
strchr 0x243AD0), 0x2120C0 confidence likely. Rows in build/ea11e/rows.txt.

## Context pack / tooling gaps

No ctxpack for EA TUs. A scratch case (build/agent_ea11e/ig.cpp + ig.drv.cpp, `harness.py --nogl-tu --flags "/O2 /Ob1
/G6 /DV=n"`) tests variants of one function in about 3 s each; `--flags` there replaces the driver's flags too.

# ea4a: EA online SDK tagfield + buddyapi (2026-11-28)

Worker batch after ea3e. Budget about 70 tool calls, so only part of the list was reached.
`progress.py eaonline`: tagfield 6/9 -> 9/15 (6 new functions written, 3 MATCH), buddyapi 47/55 -> 48/57
(2 written, 1 MATCH). Nothing committed; lobbysession / lobbytracker / rankquery / protohttp untouched.

## Results

| va | size | status | note |
|---|---|---|---|
| 0x213000 | 68 | MATCH | `TagFieldParseDigits` (static; eax = pStr, esi = pValue, ecx = max digits, 0 -> 256); first try |
| 0x213050 | 0x1AF | MATCH | `TagFieldGmTime` (static; eax = seconds, stack pTm; the EA SDK's own gmtime). The year estimate divides by **366** (magic 0xB30F6353, not 365's 0xB38CF9B1); month table .rdata 0x36FF70 is leap-row first, indexed `iYearDays & 1` |
| 0x2131A0 | 0x8E | MATCH | `TagFieldMkTime` (static, bisection over the 32-bit range; `mid = ((hi & lo) & 1) + (hi >> 1) + (lo >> 1)`; `(d = a - b) == 0 && (d = ..) == 0 ..` chain), its only caller is 0x214520 |
| 0x213C50 | 0x1AC | NONMATCHING 56 | `TagFieldSetDate`: same name-copy register class as SetNumber/SetFlags, sprintf args pushed field by field |
| 0x214520 | 0x1EA | NONMATCHING 133 | `TagFieldGetTime` ("$hex" / decimal / "yyyy.mm.dd hh:mm:ss"); ours holds a zero in ebx, the game uses eax and keeps the first char in bl; the dead arg slot is reused for the number exactly as the game does (esi = &arg0, matched without help) |
| 0x214710 | 0x95 | NONMATCHING 8 | `TagFieldGetDate(pStr, &y,&m,&d,&h,&mi,&s, iOffset)`: offset is the LAST stack argument; push order of `&tm` vs `add eax,iOffset` |
| 0x211B40 | 0x72 | MATCH | `BuddyRosterCompare(ctxA, ctxB, pRecA, pRecB)` sort callback; both `pEntry` loads before the tests; `<=` gives 1, else -1 |
| 0x211E70 | 0x77 | NONMATCHING ~15 | `BuddyApiLookup` (not `BuddyApiFind`: taken); the game has the shared `return -8` inline, ours at the end; tried 3 shapes |
| 0x213630 / 0x2136E0 | | NONMATCHING 27 / 25 | unchanged (name-copy register allocation); permuter run (6 workers, 200 s) stayed at 24 |
| buddyapi 8 NONMATCHING (0x2117A0 12, 0x211C80, 0x2114B0 2, 0x210DE0, 0x211AD0, 0x211020, 0x2116E0, 0x211500) | | unchanged | permuter on 0x2117A0 reached 3 in 80 s (dp mutator) in an unapplied scratch run, then stalled; not applied (semantic guard / no MATCH) |
| 0x2117A0 | | | BuddyApiReset 0x211800 was already annotated and MATCH |

Not reached: 0x213230 (7-bit varint decoder, static: eax = pSrc, ebx = pDst, stack iMax; callers 0x214040 and 0x2142B0
in the same TU), 0x214040 TagFieldGetString, 0x213ec0, 0x2141D0, 0x2142B0, 0x2131A0's neighbours 0x213280 (TagFieldSetRaw,
560 bytes, is still the harness stand-in), 0x213970/0x2138E0/0x213AB0/0x213B70/0x213D00/0x213D40 (ea-w04 list),
buddyapi 0x210F00 (static EAX helper; its only caller is inside 0x2125F0 / 0x212450, both unwritten),
0x211150, 0x211CD0, ea-w06, 0x2120C0.

## New facts (rules)

- tagfield.cpp helpers 0x213000 / 0x213050 / 0x2131A0 are `static` and need their callers in the TU (0x214520, 0x214710,
  0x213C50); written as the ea3e rule says, 3 first-try MATCHes.
- A dead stack parameter slot gets reused by VC for an address-taken local (0x214520 stores the number through
  `lea esi,[esp+arg0]`): our compile did it by itself, no trick needed.
- The harness prints `diff: score N` BEFORE the `0xVA name: status` line of the function it belongs to.
- harness stand-ins needed: `sprintf` (0x243215), `_stricmp` (0x244C51), `NetTimeNow` (0x21C540 = time(0)),
  `BuddyClientRequest` (0x2202C0).

## Merge items

- include/eaonline/tagfield.h: added TagFieldSetDate (0x213C50), TagFieldGetTime (0x214520), TagFieldGetDate (0x214710).
- include/eaonline/buddyapi.h: added BuddyRosterCompare (0x211B40), BuddyApiLookup (0x211E70).
- harness stand-ins added: tagfield.standins.nogl.cpp (sprintf, NetTimeNow), buddyapi.standins.nogl.cpp (BuddyClientRequest,
  _stricmp); drivers call the new functions.

## Proposed symbols.csv rows (not in the file yet)

0x00213000,TagFieldParseDigits,func,custom,likely,ea4a,"static; eax = pStr, esi = int *pValue, ecx = max digits (0 = 256); returns end pointer"
0x00213050,TagFieldGmTime,func,custom,likely,ea4a,"static; eax = seconds since 1970, stack struct tm *; returns it; month table 0x36FF70"
0x002131A0,TagFieldMkTime,func,custom,likely,ea4a,"static; stack struct tm *; bisection inverse of TagFieldGmTime"
0x00213C50,TagFieldSetDate,func,cdecl,likely,ea4a,"(record, length, name, time or 0 = now): '%d.%d.%d %d:%02d:%02d'"
0x00214520,TagFieldGetTime,func,cdecl,likely,ea4a,"(string, default or 0 = now): $hex / decimal / yyyy.mm.dd hh:mm:ss"
0x00214710,TagFieldGetDate,func,cdecl,likely,ea4a,"(string, &year,&month,&day,&hour,&min,&sec, offset seconds); 0 or -1"
0x0021C540,NetTimeNow,func,cdecl,likely,ea4a,"time(0) wrapper (CRT 0x245D18)"
0x00211B40,BuddyRosterCompare,func,cdecl,likely,ea4a,"sort callback (ctx, ctx, BuddyRecT *a, BuddyRecT *b); state then _stricmp of the names"
0x00211E70,BuddyApiLookup,func,cdecl,likely,ea4a,"(api, name, arg, cb, user): client find + request 0x2202C0; sets pFindCb/pFindUser"
0x002202C0,BuddyClientRequest,func,cdecl,likely,ea4a,"(client, rec, arg, cb 0x210F50, api, +0xAC)"
0x00244C51,_stricmp,func,cdecl,likely,ea4a,"CRT; checks the locale flag at 0x41D4A8 first"
0x00243215,sprintf,func,cdecl,likely,ea4a,"CRT"

## Context pack gaps

No ctxpack exists for EA TUs (no batch json); worked from xbedis / convprobe / the harness diff.

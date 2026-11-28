# ea13a: EA SDK dirtynetxbox, netconnxbox, rankquery (Sonnet, partial)

The worker stopped at its tool-call budget. protossl was not started. Nothing was lost (tuscore --cmp):
- dirtynetxbox 4 -> 5 of 10 matching;
- netconnxbox 9 -> 16 of 18;
- rankquery 7 -> 9 of 16;
- protossl unchanged at 6 of 7.

## Results

| va | name | status | note |
|---|---|---|---|
| 0x214840 | SocketLookupStart | MATCH | |
| 0x214910 | SocketLookupPoll | NONMATCHING 10 | the kid's second word is stored through EDI (`[edi+4]`) in the game, ours uses `[esi+0x90]`; tried: struct copy, word copies, pointer declared first or at the top (28) |
| 0x214FC0 | NetConnIdleProcDirty | MATCH | switch on iOpen; case 4 falls through into case 0 |
| 0x2152A0 | NetConnQuery | MATCH | |
| 0x2153B0 | NetConnConnect | NONMATCHING 15 | the pin is read through `lea edx,[esp+0x38]; mov eax,[edx]` in the game |
| 0x2157E0 | LobbyGetMachineId | MATCH | a for loop over the 6 MAC bytes, `'$'` stored before the loop |
| 0x214D40 / 0x214DB0 / 0x214E00 / 0x214E80 | the four statics | MATCH | verified in the real harness; annotations corrected |
| 0x214EF0 | NetConnXblTag | NONMATCHING 41 | was 18 in the scratch caller; the game keeps the first `return '-svc'` and jumps back to it |
| 0x21A5D0 | RankQueryOpen | MATCH | |
| 0x21A770 | RankQuerySetRange | MATCH | three-level table walk (stride 0x28, 0x28, 0x48) |
| 0x21ACA0 | RankQueryGetField | NONMATCHING 99 | the game reloads iField from the stack after LobbyListGet; tried: if chain (162), switch (99) |
| protossl 0x223070 .. 0x224C50 | | not attempted | out of budget |

## Rules

- **Error-result tails:** when the game returns a negative code through a register that also holds the success value
  (`or ebp,-1; mov eax,ebp`), use one result variable (`iCount = -3`) and a single `return`. Write the success path
  as the `if (r >= 0)` branch and the failure as its `else`, so the failure tail is laid out last (0x2152A0).
- **Statics with no caller in the TU:** writing the real caller was enough to turn four "NONMATCHING unverified"
  statics into MATCH.
- **Character constants:** `'-gat'` is 0x2D676174; check the byte order against the game's immediate.
- **Unrolled hex loops:** a plain `for (i < 6)` with two stores per byte gives the game's unrolled code (0x2157E0).

## Facts

- 0x214840 / 0x214910 are not BuddyApi functions, the pack's guess was wrong. They are the lookup object's start and
  poll (SocketLookupT): +0x18 XNADDR, +0x3C XNKID, +0x44 XNKEY, +0x54 task, +0x58 pending.
- NetConnRefT +0x10 holds 16 saved accounts (0x70 bytes each, name at +0x0C, flags at +0x1C, pin at +0x20).
- 0x41CDE8 is the machine id text ('$' and 12 hex digits), directly after the 16-byte MAC buffer at 0x41CDD8.

## Merge items

- include/eaonline/dirtynetxbox.h: added SocketLookupStart, SocketLookupPoll.
- include/eaonline/rankquery.h: added RankQueryOpen, RankQuerySetRange, RankQueryGetField.

## Proposed symbols.csv rows

0x00214840,SocketLookupStart,func,cdecl,medium,ea13a,starts the XOnline session lookup of a user entry
0x00214910,SocketLookupPoll,func,cdecl,medium,ea13a,polls the lookup: 1 when done
0x00214FC0,NetConnIdleProcDirty,func,cdecl,medium,ea13a,NetConn idle state machine
0x002152A0,NetConnQuery,func,cdecl,medium,ea13a,lists the saved accounts
0x002153B0,NetConnConnect,func,cdecl,medium,ea13a,logs on a saved account
0x002157E0,LobbyGetMachineId,func,cdecl,medium,ea13a,machine id text from the MAC
0x0021A5D0,RankQueryOpen,func,cdecl,medium,ea13a,opens a product view
0x0021A770,RankQuerySetRange,func,cdecl,medium,ea13a,selects group/subgroup/entry
0x0021ACA0,RankQueryGetField,func,cdecl,medium,ea13a,one field of the selected entry

(Some of these addresses already have rows under other names: 0x214840 / 0x214910 as Crt_*, 0x2157E0 as
LobbyGetMachineId, 0x21A5D0 / 0x21A770 / 0x21ACA0 as guesses; the coordinator decides the rename.)

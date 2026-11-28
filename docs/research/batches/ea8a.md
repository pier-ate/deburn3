# ea8a: EA online SDK, buddyxbox (2026-11-28)

New TU: src/eaonline/buddyxbox.cpp + include/eaonline/buddyxbox.h + harness/eaonline/buddyxbox.{drv,standins.nogl}.cpp.
Harness (harness.py with the three files): 18 MATCH / 19 assigned (counting the static log helper). 0x225FD0 (622 bytes) skipped as told:
it is a stand-in (`BuddyXboxDiff`, the list-diff that fills the 0x1C-byte event records BuddyXboxNotify reads).
No existing EA file touched. protossl extras (0x223070 etc.) not attempted: they need SslRecT's layout (0x8000+ bytes) and the
two big functions 0x223500/0x224400; 0x224AC0 and 0x224B40 only call the static helpers 0x223070 / 0x223240.

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x2256C0 | 72 | MATCH | 1 | static `BuddyXboxLog(pX /*ESI*/, fmt, ...)`: vsprintf into char[0x1000] (_chkstk), `pLog(pLogUser, text)`; must sit inside `extern "C"` so the harness finds `_BuddyXboxLog` |
| 0x225710 | 66 | MATCH | 1 | `BuddyXboxFind(list, name)`: stricmp over 0x56-byte records |
| 0x225760 | 197 | MATCH | 3 | `BuddyXboxPoll(pX, user, hTask, hFriends, list)`; `if (a && b) {...} else return -1`, `pFriend++` in the for increment, `? -1 : -2` |
| 0x225830 | 168 | MATCH | 1 | `BuddyXboxNotify(pX, count<=25, list, events)` |
| 0x2258E0 | 156 | NONMATCHING | 5 + permuter | `BuddyXboxClose`: only a register swap (iLen/i EBP/EBX) + `mov [esp+c],bl` vs 0; best about 9 |
| 0x225980 | 110 | MATCH | 2 | `BuddyXboxStop`: `do {..} while (iResult == 0)` (XOnlineTaskContinue returns 0 while running) |
| 0x2259F0 | 129 | MATCH | 1 | `BuddyXboxStart`: `if (pX && (a < 0 \|\| (h10 == 0 && b < 0)))` error; continues with pX unchecked (original quirk) |
| 0x225A80 | 41 | MATCH | 2 | `BuddyXboxSetup`: `iResult = -1; if (pX) {...}` |
| 0x225AB0 | 5 | MATCH | 1 | tail jump to 0x2259F0 |
| 0x225AC0 | 57 | MATCH | 1 | `BuddyXboxReset` |
| 0x225B00 | 25 | MATCH | 1 | |
| 0x225B20 | 58 | MATCH | 1 | `BuddyXboxNew` (memset 0x55FC) |
| 0x225B60 | 22 | MATCH | 1 | tail call through pFree |
| 0x225B80 | 77 | MATCH | 1 | `BuddyXboxRequest`: `while (r != S_SUCCESS && r >= 0)` |
| 0x225BD0 | 278 | MATCH | 4 | `BuddyXboxSetCb(pX, name, action)`; case order D/R/V, J, E, I, M (jump table order is source order); `if (a == 'D' \|\| a == 'R') return 0; if (a != 'I') return -1;` |
| 0x225D20 | 445 | MATCH | 1 | `BuddyXboxCommand`: `char cAction = (char)iAction` kept in a local; 0x56-byte friend copy `aCopy = *pFriend` (struct pack(2)) |
| 0x225F10 | 156 | MATCH | 3 | `BuddyXboxGetName`: `if (a && b && n > 0) {...; return (r >= 0) - 1;} return -1;`, `unsigned short aw[101]` (frame 0xCC) |
| 0x225FB0 | 25 | MATCH | 1 | |
| 0x226240 | 149 | MATCH | 1 | `BuddyXboxUpdate` |
| 0x225FD0 | 622 | not attempted | 0 | skipped as told (stand-in `BuddyXboxDiff`) |

## New facts and rules

- XOnlineTaskContinue returns 0 while the task runs, 0x1500F0 when done, 0x1500F1 when results are available; the game loops `while (r == 0)` / `while (r != 0x1500F0 && r >= 0)`.
- A static helper in an `extern "C"`-less region is mangled and the harness reports `symbol not found`; wrap the TU body in `extern "C" { }` (the header only wraps declarations).
- A struct with an `unsigned __int64` member aligns to 8 inside an array (`BuddyXboxEnumT` gave +4 padding); `#pragma pack(4)` / `pack(2)` around such records reproduces the game's strides (0x10, 0x56).
- `(x & mask) > 0` on an unsigned compiles to `test; jbe/ja` like the game's friend-state tests; `!= 0` gives `jne`.
- Jump-table case order: the switch arms are emitted in source order, so the arm addresses of the table give the original case order.
- Friend record layout (0x56 bytes, XONLINE_FRIEND): xuid +0 (12 bytes with flags), gamertag +0xC, state +0x1C, title id +0x30. The list is `{int count; friend[100]}` (0x219C); the object keeps two (double buffer) at +0x1C.

## Split corrections

None. 0x2256C0-0x2262E0 is buddyxbox as in config/tu_split_eaonline.csv.

## Merge items

- src/eaonline/buddyclient.cpp declares `BuddyXboxSetCb/Command/SetHook` locally with `void *pXbox` and loose argument types; they could include include/eaonline/buddyxbox.h (`BuddyXboxT *`, name/action for SetCb and Command, hook with the 6-argument type). Not changed (not my file).
- The buddyclient field `pXbox` is a `BuddyXboxT *` (0x55FC bytes, allocated with BuddyXboxNew 0x225B20 from the client's alloc/free pair).

## Proposed symbols.csv rows (already applied with tools/symedit.py --append)

See build/agent_ea8a_syms.csv: 20 rows, 0x2256C0-0x226240 BuddyXbox* (BuddyXboxDiff 0x225FD0 included).

## Context pack gaps

- ctxpack needs a batch json in build/batch_<name>.json (tu + va); the `run:` line it prints lacks the standins file (harness.py needs `harness/eaonline/<tu>.standins.nogl.cpp` as a third file).
- It labels the XONLINE friends imports `?`/`_XOnlineOfferingPurchase@20` (0x31AB90/0x31ABB1 are XOnlineFriendsGameInvite style: (user, XNKID by value, count, friends)); the library symbol names from xonline.lib are not resolved.

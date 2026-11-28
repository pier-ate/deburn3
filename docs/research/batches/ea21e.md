# ea21e: EA SDK escalation, protohttp / protoaries / rankquery / buddy (Opus)

The agent stopped at its 140-turn limit while this report was still in progress. The coordinator rebuilt every TU it
touched (`progress.py --force`) and compared each against the agent's own saved baselines (build/ea21e/*.base.json,
`tuscore.py --cmp`): **6 gained, 0 lost**. The diffs were scanned for dead code, volatile, labels and asm: none.

**Scores:**
- buddyapi went from 67/76 to 70/76, buddyclient from 59/73 to 61/73, and xluserxbox from 10/13 to 11/13.
- protoaries, protohttp and rankquery are unchanged. Their edits are the ea19e merge item (SslUpdate comes from
  protossl.h) and tidying.

**RankQueryListDone 0x219F10** stays at 48. Its annotation lists every switch form tried: a late pass merges the equal
`store -7; jmp notify` blocks, which the game's code keeps apart.

The gains, the agent's four rows first:

| va | name | before -> after | note |
|---|---|---|---|
| 0x221290 | BuddyLocalIp | 22 -> MATCH | DirtySock `struct sockaddr` (char sa_data[14]) + accessor macros: port high byte stored explicitly, address bytes [5]..[2], read back as `(unsigned char)sa_data[n]` (the game's dword load + cl/ch) |
| 0x210DE0 | BuddyApiEventCode | 15 -> MATCH | the last `return` of the if chain in an `else` (permuter; the plain `if (..) return 9; return ..;` puts a shared `mov eax,7` at the end) |
| 0x2109B0 | XlUserDestroy | 8 -> MATCH | g_XlUserLastState / g_XlUserLastTag file-static (and declared in address order) |
| 0x2209B0 | BuddySockClose | 6 -> MATCH | g_pBuddySocks / g_pBuddyFreeSocks / g_iBuddyXmap / g_iBuddyXdns file-static |
| 0x211500 | BuddyRosterSetMark | 16 -> MATCH | (found by the coordinator's rescore; see the annotation) |
| 0x211150 | BuddyRosterOldestMsg | 53 -> MATCH | (found by the coordinator's rescore; see the annotation) |

**Rule:** module-private globals declared `static` in the TU, in address order, change register allocation in their
users (XlUserDestroy, BuddySockClose). EA's code had them file-static.

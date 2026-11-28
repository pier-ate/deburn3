# ea18e: EA SDK escalation, lobby / friends / connection manager (Opus)

The agent stopped at its 140-turn limit without a report. Following the no-resume rule, the coordinator scored its
on-disk edits against the baselines the agent saved before starting (build/ea18e/*.base.json), rebuilding every touched
TU with `tools/progress.py --force` and `tools/tuscore.py --cmp`: **11 gained, 0 lost**. The diffs were scanned for
permuter artefacts (dead code, volatile, labels, asm): none. The rules below are taken from the agent's annotations.

| va | name | before -> after | lever (from the annotation) |
|---|---|---|---|
| 0x217360 | LobbyApiUpdate | 1 -> MATCH | the 'snap' test is a flag local, `bSnap = (..); if (bSnap)` |
| 0x216D50 | LobbyApiOnce | 9 -> MATCH | the record set-up is its own `if (pOnce != 0)` block |
| 0x216F50 | LobbyApiConnect | 29 -> MATCH | written so the request-list flush loop tests the list twice per pass, as the game's does |
| 0x21BFC0 | LobbyListCompare | 15 -> MATCH | the two record pointers read into locals first |
| 0x21B7D0 | LobbySessionTransition | 17 -> MATCH | the search sets a found flag (a `goto found` matches too) |
| 0x21BBA0 | LobbyTrackerCreate | 67 -> MATCH | the callers push (api, 10); header and driver updated |
| 0x2258E0 | BuddyXboxClose | 18 -> MATCH | `iLen = i = 0;` chained before the close call, then `for (; ..)` |
| 0x220760 | BuddyXmapAddr | 36 -> MATCH | pMap and pRule each read the global |
| 0x214EF0 | NetConnXblTag | 41 -> MATCH | the last test is an if |
| 0x2153B0 | NetConnConnect | 15 -> MATCH | the pin test is a 4-byte memcmp |

After this batch:
- lobbyapi is complete (30/30), and so are lobbylist (17/17), lobbysession (15/15) and netconnxbox (18/18);
- lobbytracker is at 9/10, buddyxbox 19/20, buddyclient 59/73 and buddyapi 67/76.

**Switch compare trees:** VC roots a 4-value compare tree at index 2. The game's tree is rooted at 'over', which is
index 2 of five values, so a missing fifth case changes the root (the lobbytracker note).

**Not reached** (no report, so the extent is unknown): protohttp and protoaries, which have baselines but no edits, and
the rest of buddyapi / buddyclient. BuddyRosterClearFlags 0x2117A0 is newly annotated NONMATCHING: the game keeps an
`and eax,0x4428C08` that ours folds away.

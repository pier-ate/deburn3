esc87_close report

Result: 2 MATCH of 26 assigned (9 attempted with source/harness edits or variants, the rest not reached).
No match lost: the incremental progress.py run rebuilt 223 TUs (raceobj.h is widely included); a per-function
compare against the ledger snapshot taken before it (build/agent_esc87/progress_before.json, cmpall.py) shows
lost [] and gained [0x16D00, 0x1C9E50]. Whole tree after: 2642 matched / 4227 attempted.

va | size | status | score before -> after | attempts | cause / note
0x1C9E50 | 55 | MATCH | 11 -> 0 | 2 | FindSound: the bank is a typed sub-object pointer taken first and the flag read through it (`Bank *b = &node->bank; if (b->loaded)`): bank=EAX (lea above the je), flag=CL as in the game. `node->loaded` + `node->bank` (char array decay) gave flag AL, lea ECX after the branch.
0x16D00 | 241 | MATCH | 7 -> 0 | 1 | ShutdownRace: the byte store went through RaceField's char*-derived pointer, which aliases the flow vptr load; with a real `bool quit` member (include/game/raceobj.h +0x2E1D8, replaces padding, same layout) the load schedules above the store as in the game.
0xC3620 | 204 | NONMATCHING | 4 -> 4 | 3 (9 variants) | Free-list push register tie (game heap ECX,ECX then reload EDX; ours EDX,ECX then ECX). Every widget Release that inlines the root-node free has the game's shape and all are NONMATCHING (0xB5AE0, 0xBF860, 0xD9860, 0xE99A0, 0xF0910, 0xEA640): one shared cause, not found. The game calls FeFreeRootSprite 0x1C1610 out of line from 13 sites, so the inlined copies are a separate header-inline helper. A harness file with the real 0x1C1610 body was not inlined (plain) / dropped (__forceinline, LNK2001); reverted. Variants: no-helper real body (worse, 20 rows), member Free, f-local order, next/prev locals.
0x1C9DE0 | 108 | NONMATCHING | 4 -> 4 | 1 (3 variants) | Same tie (Unload). free-head local, slot pointer, next reference: unchanged.
0x1E5F0 | 179 | NONMATCHING | 5 -> 5 | 1 (3 variants) | session+8 materialised in EDI (`add edi,8`); int arithmetic forms all fold the 8.
0x2D5B0 | 263 | NONMATCHING | 20 -> 20 | 1 (3 variants) | current+8 (`add ecx,8`); `(int)p + 8`, `int *p; p += 2`, `&((int *)p)[2]` fold the same.
0x11FE90 | 267 | NONMATCHING | 10 -> 10 | 2 | Replay block's scratch registers rotated by one through the whole block (EAX/ECX/EDX vs ECX/EDX/EAX). id local, inlined IsHevy helper: same. The identical block in 0x11FC60 has OUR rotation in the game, so the preceding code decides it. Reverted.
0x1666A0 | 228 | NONMATCHING | 9 -> 9 | 1 | Swapping the else-if arms leaves the layout unchanged (canonicalised); reverted. The extra `push eax` is the callee 0x166790's e-on-stack convention (its own NONMATCHING note).
0x11FC60 | 547 | NONMATCHING | 14 -> 14 | 0 (analysed) | Hoisted float constant order around three stores (R8b class).
0x17E600 | 214 | NONMATCHING | 10 -> 10 | 0 (analysed) | `volatile` range param loaded before the scale broadcast (game after, ECX); a stack-pin problem like esc80's CONV_STACK float.
0x188600 | 274 | NONMATCHING | 10 -> 10 | 0 (analysed) | vel2 register param in EDX (game ECX); the CONV_STACK'd vel1 takes ECX in ours.
0x17E490 | 184 | NONMATCHING | 28 -> 28 | 0 (analysed) | 8 regalloc rows, not attempted.
0x1CC2C0, 0x1CBF30, 0x1B4F00, 0x1EFE0, 0x1BED00, 0x117520, 0x1B4310, 0x1C9B30, 0x1CD800, 0x1B6310, 0x1EE80, 0x1BE9B0, 0x5A640 | - | not attempted | - | - | out of budget.

New rules (docs/RULES.md esc87 line; docs/research/ltcg-matching.md "esc87_close"):
- Flag in CL and sub-object lea in EAX above the je (ours: flag AL, lea ECX after the branch) = take a typed pointer
  to the sub-object first and read the flag through it (`Bank *b = &node->bank; if (b->loaded) F(b)`), 0x1C9E50.
- A load the game schedules above a byte store to `this` = the store is a real member, not
  `*(T *)((char *)this + off)`, which aliases the load (0x16D00). Candidates: the other RaceField<bool> stores in
  src/game/gameobj.cpp (Init 0x15A60 and others) for a cheap batch agent.

TU counts (before -> after): game/gameobj 44/53 -> 45/53; cg1/audio/audioengine 57/80 -> 58/80;
frontend/widgets/C_vt_003AB518 4/9 -> 4/9; race/race_001 19/41 -> 19/41; vehicle/playercarrumble 25/58 -> 25/58;
profile/profile_002 11/19, track/gamedata 12/15, physics/corona 15/54 unchanged (variants only, src untouched).

Split corrections: none.
Merge items: include/game/raceobj.h: `bool quit;` at +0x2E1D8 (was pad5[4], now quit + pad5[3]; same layout).
The front-end flows that write it through `reinterpret_cast<char *>(&g_race)[0x2E1D8] = 1` (C_vt_003AC170,
C_vt_003AC17C, flow_007; assets_001 has its own view) could use g_race.quit; not changed (other agents' TUs).
harness/frontend/widgets/widget_standins.h and C_vt_003AB518.drv.cpp were edited for the experiment and restored.
Proposed symbols.csv rows: none.

Files changed:
src/cg1/audio/audioengine.cpp
src/game/gameobj.cpp
include/game/raceobj.h
docs/RULES.md
docs/research/ltcg-matching.md
(src/frontend/widgets/C_vt_003AB518.cpp, src/race/race_001.cpp, src/vehicle/playercarrumble.cpp,
harness/frontend/widgets/widget_standins.h, harness/frontend/widgets/C_vt_003AB518.drv.cpp: edited and restored)

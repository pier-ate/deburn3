k2x (Opus): the four functions that match in the harness and differ in the whole-program link build/ltcgfull_i22, and six known flippers

RESULT: 2 of the 4 fixed at the link's own symbol count, 1 explained and predictable but still open, 1 explained further and still open.
No harness match gained or lost (tree 4193 of 4254).

LINK RESULTS (relink.py on ltcgfull_i22 with my five files replaced; score, 0 = match). "pad" = data symbols added in front.
va       | i22 | pad 0 (k2x_2) | pad 4 (k2x_p4) | pad 27 (k2x_p27) | status
0x66C40  |  2  | 0 | 0 | 2 | better odds, still hangs on the number (harness 41 -> 58 of 64 pads right)
0x2AEA0  |  2  | 0 | 0 | 0 | fixed in all three links; cause was a missing dependency, not the number (its harness tie remains: 42 of 64)
0x5F4A0  |  2  | 2 | 0 | 0 | OPEN: hangs on the number, no source form found
0x1A6070 |  2  | 2 | 2 | 2 | OPEN: does not hang on the number
Totals: i22 4174; pad 0 4175, pad 4 4172, pad 27 4173. In each total three rows are only the snapshot's age: 0x2A720 "gained" is m37x's source;
0x6FDA0 and 0x7A1C0 "lost" were renamed Slot1 -> Slot0 by b3x after the snapshot and score 0 under the old name in all of the links.
Really lost by the pad: pad 27: 0x5C380, 0x112E70 (and 0x66C40 not gained); pad 4: 0x5FD30, 0xBA6A0, 0x186030, 0x1B64E0.
So no pad tried is right for every function, and I do not propose one.

WHICH NUMBER: the count of symbols the linker has read before the file, modulo 64. The compiler keeps a function's constants in 64 chains; an address
goes into chain (symbol number & 63), an integer into (value & 63). The dropped constants' numbers are reused by the variables in chain order, and loads at one
spot follow these numbers. Read from the running compiler; details in docs/research/ltcg-matching.md "k2x". The model reproduces the harness
padscan at 64 of 64 pads for 0x5F4A0, 0x5FD30, 0x2AEA0, 0xBA6A0, and it predicted 0x5F4A0, 0x5FD30, 0xBA6A0 correctly in all three links (9 of 9).

PER FUNCTION
0x66C40  the named locals n and i were numbered side by side; the bound now stands in the loop condition.
0x2AEA0  the link's scheduler lacked an edge from the first load. Needed both: (a) g_snapshotInHeader / g_snapshotInData written as members of
         g_game (nothing stores into the separate globals); (b) a volatile store of the lock word in CLock::TryAcquire (0x18BB0), marked
         "needed for a match". (a) alone: 2; (b) alone: 2 (sublinks and link k2x_1).
0x5F4A0  the halves of data->track (#1cc, #1cd) need falling numbers. 23 of 64 harness pads. 77 scratch forms, over the budget of 60: stopped.
0x1A6070 in the link nothing writes g_breakerRandScale, so it is held over the loop as one more split variable, and the two latch reloads
         pop their numbers the other way round. 8 more forms here in a sublink: 2, 2, 2, 2, 2 / 22, 26, 105.

THE FLIPPERS (harness, pads right / tested). None is independent of the number.
0xBA6A0  29/64   hangs on it; in i22 two symbols from the edge, which explains b3x's loss. 2 more forms: 26+ rows, or again 29/64. Not changed.
0xB4B10  42/64   hangs on it; 43 dropped constants, no single pair found. Matches in link k2x_1.
0x5FD30  34/64   hangs on it. Race rules as g_game members would give 58/64, but take 0x5F4A0 from 23 to 2: not applied.
0x1B64E0 60/64   nearly stable (harness bad at 49-52), yet lost in the link at pad 4.
0x303D0  60/64   nearly stable (bad at 32-35).
0x186030 14/16   (every 4th pad) nearly stable, yet lost in the link at pad 4.
New ones seen: 0x5C380 22/64, 0x112E70 27/32 (every 2nd pad).

FILES CHANGED
src/frontend/flow/flow_004.cpp, src/gamemodes/gamemodes_013.cpp, src/net/net_013.cpp, src/net/C_vt_003AC6E8.cpp, src/game/locks.cpp;
notes only: src/game/eventrecords.cpp, src/world/trafficmodels.cpp; new include/game/snapshotin.h;
drivers harness/net/net_013.drv.cpp, harness/net/C_vt_003AC6E8.drv.cpp, harness/gamemodes/gamemodes_013.drv.cpp (stand-in globals removed);
docs/research/ltcg-matching.md "k2x"; new tools/symbucket.py, tools/linktrace.py, tools/test_symbucket.py (these three are still untracked).
Behaviour: none changed. The harness code of every changed function still scores as before.

CHECKS
tuscore --cmp: flow_004 2/2, eventrecords 10/11, gamemodes_013 75/75, net_013 7/7, C_vt_003AC6E8 60/60, locks 6/6; 0 lost. TUs whose drivers use
locks.cpp: soundmgr, entitymgr, loadscreen, fe3d, gameobj, C_vt_003AAE48, race_003: 0 changed. eventrecords and trafficmodels got comments only
and were rebuilt. gate k2x 0 errors 0 warnings; annbind no hits; argroles 0 rows for 0x66C40 and gamemodes_013; switchcheck SAME.
Relinks: 4 of 8 (k2x_1 without locks.cpp, its --score was cut off by my timeout; k2x_2; k2x_p27; k2x_p4). build/ltcgfull_i22 not changed.

MERGE ITEMS
1. include/game/raceobj.h: real CB3Game members at +0x2DFA4 (CSnapHeader *) and +0x2DFA8 (char *), splitting pad2D7B8; then drop game/snapshotin.h.
2. config/symbols.csv: rows g_snapshotInHeader / g_snapshotInData are those members. Also inside g_game by address: race rules 0x4D4B40..0x4D50E4,
   g_onlineOwner (+0x2E068), g_crashSetup1P (+0x2D430), g_onlineSetup (+0x2D7C8).
3. docs/RULES.md: "A pair of loads that matches in the harness and not in the link: linktrace.py DIR schedorder 0x<va> --all --edges first (missing
   edge: member of g_game, or a volatile store in the callee); if the edges agree, symbucket.py --link DIR (symbol-number tie)."
4. CLAUDE.md commands: symbucket.py 0x<va> [--pads 0,20] | 0 --link DIR --sym NAME; linktrace.py DIR schedorder 0x<va> --all --edges.
5. A new full ltcgfull run is needed as the next baseline: i22 is older than b3x's and m37x's sources.

LEADS
- 0x5F4A0 needs the high half of the track id created after the low half: a different type of the id, not another spelling of the finder.
- 0x1A6070: what keeps the scale out of the register over the loop without letting it escape.
- Before the final link: compute every tie's good shifts with symbucket.py on that link. The real program has one symbol order, so matching
  file and symbol counts should settle the true ties together; one pad will not.

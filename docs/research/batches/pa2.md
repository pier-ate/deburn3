# pa2: .data in place by the linker, and the library part of .rdata

Goes on where `pa1.md` and `pb1.md` stopped. Scratch: `build/agent_pa2/`. Rules and evidence: `final-link.md` "pa2", `ltcg-matching.md` "pa2".

## Result

Private final link t5 (full compile of the tree of 12:26, `build/agent_pa2/go2.sh t5`), `placerun.py --measure`, what the linker itself has put at the game's place:

| block | after pa1 (pa1_2) | t3 | **t5** |
|---|---|---|---|
| library .data | 23,424 bytes | 32,792 | **32,792 of 32,792** |
| A | 0 | 148,381 | **197,040 of 197,040, one run** |
| B | 0 | 75,134 | **141,376 of 141,376, one run** |
| library .rdata, in place | - | 3,244 of 95,241 | 9,724 of 96,464 |
| library .rdata, runs of equal distance | - | 116 | **25** |
| E, F, G and I | unchanged | | unchanged |

In t5 placerun.py moves nothing in .data any more (tool: 0 bytes). In .rdata it still moves 210,506.

**The SHA-1 is not the original's.** 11 bytes of .text differ, in two functions: 0x5F4A0 and 0xB4B10. Both are load-order ties of `config/ties.csv`, which
`tiepads.py` settles in a full build. That it settles them with these sources was not tried. All other sections are equal in the finished file, which still has 474 bytes
of .rdata and 1,832 of .data copied from the original, and one wrong pointer that placerun.py corrects (0x3EC098, "None", in pc2's list).

**t5 has one change that is not in the tree**, see the next section. Without it A has the steps +4 and +8 at 0x3EBDCC and 0x3EBEA0 (seen in t3 and t4).

## To be done by the owner of vehicle/entitytable.cpp (pc2 has claimed it)

`g_physicsMonitorIds[28]` must be 28 variables: `build/agent_pa2/overlay/src/vehicle/entitytable.cpp`, two places with "physicsMonitorId". All functions of the file are
equal in t5 with it. Then remove the `extern` in harness/vehicle/entitytable.drv.cpp line 124 and change the name in config/symbols.csv row 0x003EBDCC. The harness was not run with it.

## What was wrong, and what changed

| place | cause | change |
|---|---|---|
| all of A and B, 0x14C8 | wmslspqnt.obj's unused .data kept wmsencrom.obj's | the coordinator's `QFE_WITHOUT` row |
| g_hudSafeBottom / Right | the menus read constants of hudmanager.cpp | `CB3HUDManager::SetFullScreenArea()`, `extern inline` in that file |
| g_hudFontTextDraw | second name of g_2dTextDrawB[2] | the readers use the table; variable, stand-ins and config row are gone |
| g_audioDevice | RenderWare Audio's variable 0x3C1068 | `_rwaOpenResult` in src/renderware/audio/core/rwacore.c |
| 0x4076A0 (8 bytes) | a fourth CVec2(0, 0), which nothing reads | `kBarBase[4]` in listpos.cpp |
| 0x40A3D0-0x40A5E0 | row 362's second group of header vectors | net/voicemode.cpp includes the three vector headers, rigidbody.cpp one group less |
| g_minusSign, 0xA5250 | a 32-bit load since pa1 took the variable out of the hidden file | lobbylist.cpp reads the global directly at both places |
| xvoice's tables | com_wmsrom, com_wmsapf, wmsdecrom, wmsconfig: same tables, other order | new `tools/libtables.py`, called by finallink.py, with tests |
| com_wmsfft.obj (0x80 bytes) | not in the game | `QFE_WITHOUT` |
| 0x3710D4-0x371100 | hawk2.obj and two doubles in front of nciscmr3200.obj | `BY_HAND` in libplace.py; `vecdtor_object()` stands in xvoice.lib and has the doubles |
| dsapi / mcpvoice 0x36C17C | - | was in place in t3 already |
| pooldata's five floats | - | stand behind the game's data, not among the libraries (t3's map) |

g_trailSparkDefs 0x41918C was no fault: B is one run without a change there. The tools that named 0x3C7F70 name 0x3C7DC0 now (datalayout, dataplan, filerows, finalops,
objextent, coverstatus); none of them was run afterwards.

## Honest count

- `libtables.py` copies no byte: it moves our library's tables and stops when a byte is not the game's. **The order is steering**, read from the game's addresses.
- `vecdtor.obj` is a file of our own making. The game has its function and its two doubles, but which library file they come from is not known.

## The unbroken stretch from 0x36B7C0

It still ends at **0x36C2B0** (2,800 bytes), as before; so nothing of block K came into place. What stops it, front to back:

1. 0x36C2B0-0x36C2FC, 0x371128, 0x372AA0-0x373200: numbers a library keeps only when our float pool does not have them (list in `pb1.md`). No steering was done.
2. 0x36D6BC: pi / 2 in RenderWare's balight.c, the same cause.
3. 0x36F850-0x37054C: the five texts, pc2's; its report says that the functions which had them are not known.
4. 0x372B18: 1.15, which game code reads from the library's copy.

From 0x373228 to the end of the library part everything stands at one distance (-0x30).

## A mistake of mine

At 12:26 I deleted `build/agent_pa2/t3/full` while pc2's control relink `pc2bn` was using it as its base. pc2bn must not be used as evidence; pc2b was finished before.
Note for pc2: `build/coord/pa2_note_for_pc2.txt`. `t4/full` and `t5/full` are kept until pc2 is done.
I also edited vehicle/entitytable.cpp for a few minutes (about 12:08 to 12:10) without looking at the claims, while pc2 was working on it. Both of my edits are taken back.

## Checks

- Harness (`progress.py --no-map`) on each changed file: all match; last total 4254 of 4254, EA 433 of 433, merged from several runs, not one full run.
- `rwmatch.py` rwacore.c 13 of 13. `test_libtables.py` and `test_finallink.py` pass.
- Not run by me: `datacheck.py`, a full `progress.py`, the PC build, `tiepads.py`.

## For the PC build

`port/hud/hudlayout.cpp` line 49 uses `g_hudSafeRight`, which is gone (`krScreenRight`, 610); its line 10 names it in a comment. `g_audioDevice` is `_rwaOpenResult` now.

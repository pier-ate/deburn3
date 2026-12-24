k1p (Opus escalation): vehicles, HUD, physics, camera, 2D drawing. STATUS: done.
2 new MATCH (0x4F020, 0x59D20), 0 lost, 3 improved. My TUs: 802 -> 804 of 885 annotated.

Changed functions
va | score before | after | link i9 -> k1p_b | note
0x4F020 | 8  | MATCH          | 8 -> 0   | `pool + 1` in a local next to `pool`
0x59D20 | 18 | MATCH          | 26 -> 0  | same rule. 0 in the link only when g_hudWideBar escapes: 8 without (k1p_a), 0 with (k1p_b, a scratch
                                            object standing for k1t's row in config/data_cppescape.csv)
0x5FD30 | 18 | NONMATCHING 2  | 18 -> 2  | branch lead real: the mode switch in an inlined helper, case 0 leaves by `return`. Left: order of the
                                            two loads of data->track (same tie as 0x5F4A0)
0x4FCA0 | 12 | NONMATCHING 7  | 12 -> 7  | fade kept in fade[k], pos[k] in a local, both needed
0x11ECF0| 46 | NONMATCHING 39 | 46 -> 39 | gearbox pointer named at the top. Trade: the two reads of m_80 / m_count are now [ebx+..], the game's [esi+..]
0x50790 | 0  | MATCH          | same     | its MATCH_VOLATILE is gone (`CHudSprite **slot = &m_sprite; .. (*slot)->`)
0x11AEF0| 144| NONMATCHING 144| same     | last `return 0` is `return acc.countFlat` (same value; the game's branch goes there)

Tried, unchanged
va | score | builds (hand forms + sweep) | note
0x161DE0| 14 | 33+5  | branch lead real (game does not repeat the count test); every form that drops the repeat is worse
0x118410| 116| 9     | 114 with a form whose block layout is not the game's: not kept
0x57FA0 | 150| 0     | read; needs CFeTexDict::Alloc's parameter order (merge item)
0x58F80 | 496| 0+2   | branch lead 0x592F8 is a tail merge, same meaning
0x11C7C0| 599| 2+3   | lead 0x11D33E: the game stores wheel+0x5C in both arms, ours after the join, same meaning; two stores in the source: 776
0x1C8510| 71 | 161+10 |  0x1084E0 | 56 | 71+14 |  0x54700 | 13 | 18+19 |  0x104E20 | 6 | 60+9 (all orders of the ease stores)
0x110AF0| 14 | 9+22  | fx re-read at its uses 14-74
0x12C860| 10 | 10+15 | base/index order; index, member array, reversed sums: same code (30 more forms not built)
0x12CEF0| 8  | 0+5   | same base/index tie as 0x12C860
0x4E450 | 35 | 31+30 |  0x50F60 | 17 | 20+6 | only XMM3/XMM4 crossed
0x18C510| 15 | 8+13  |  0x1AF280 | 8 | 18+6 | 6 with x's store through a reference, but another store moves: not kept
0x1634A0| 60 | 57+6  | 43 with `unsigned short prev = i - 1` in the second loop's else arm: two instructions the game has not, not kept
Sweeps only (hoist / un-name / repeated member, 5-50 builds each, no gain): 0x5DFD0 0x15F10 0x18D790 0x130C80 0x105BD0 0x11A810 0x117520
0x1C1060 0x1AF980 0x5A010 0x1AFC90 0x159240 0x4E960 0x1C1CB0 0x54D90 0x56300 0x12A210 0x12FEE0 0x56DB0 0x18CBC0 0x159E80 0x111750 0x110420
0x5DD40 0x5F0A0 0x55150 0x10AC20 0x10DD20 0x1B24A0 0x1C2790 0x1C2D90.
Not touched: 0x50A70, 0x19A10, 0x1C6850.

Full reads (item 3)
0x57040 | 272 | 42 builds. All that is left is in the first 0x190 bytes: i and the zero in ESI, the game's in EBX (its byte stores use bl).
              Tested zeros (`p ? p : 0`), dead zero initialisers, unit helper written out: same code.
0x12D640 | 217 | 32 builds. PartFxRand: the game does `step += seed` in ECX and fild's the stored seed; all 7 spellings 219-242. d1 / d2 in each
              other's slot: 14 forms, no change. Frame 0x558, ours 0x538, also with a box of its own for the link part (348).
0x5CA10 | 136 | 3 builds. Read, no difference in meaning; only operand order and one arm's schedule (0x5D7B2).
0x131F60 | 181 | 0 builds. Read: the game loads m_owner before the model at the loop head and keeps &q in EDI; slots follow from that.

Item 2: harness/hud/hud_005 now links the real SetPromptText (new harness/hud/hud_005.prompt.cpp, game_010.cpp). Both functions stay
MATCH. hud_prompt_standins.h has no user left in harness/hud (widgets_010.textpos.cpp still names it).

Rules
1. `x + 1` used in two or more calls: a local of its own set next to `x` (`int frontPool = pool + 1;` right after `int pool`), not written
   at each use. Written out it is a compiler temporary and the whole function's register order changes (0x59D20: 17 regalloc rows;
   0x4F020: 8). Set later than next to `pool` it does not work (42 / 18). Two cases. 0x17FFF0 below is related (one product named), not the same.
   tool: build/agent_k1p/hoist.py + hrun.py try it on every near miss.
2. One case: the game keeps a tail shared by two switch cases in the EARLIER case (the later one jumps back): put the switch in an inlined
   helper, end the earlier case with `return`, the later with `break` (0x5FD30).
3. One case: a member read back right after its store (a reload the game has) without volatile: take `T **slot = &m_x` before the store,
   store by name, read through `*slot` (0x50790; storing through slot too is worse: 8-13).

Links: k1p_a (6 TUs): 3,928 -> 3,928, gained 0x4F020, lost 0xBA6A0. k1p_b (same + g_hudWideBar escaping): 3,929, gained 0x4F020 and
0x59D20, lost 0xBA6A0. 0xBA6A0 is in a file I did not change; i1p and i2b gained it, k2s_a / k2s_b lost it, all without touching it. I did
not find out what flips it.

Checks after the edits: progress --force on the 6 TUs, cmpall (0 lost), annbind, switchcheck (same), constset (0), argroles ({}), storec (0 rows).
Two corona scores moved in my table (0x17FB10, 0x1834E0): another agent's edits.

Behaviour bugs: none found.

Merge items
- physics/corona.cpp 0x17FFF0, 8 -> 0 in a scratch harness build (not scored in the link; not my file). In FxSub17FFF0 replace
      sc = sc * 0.19f + g_k3A5600;
  by  float scaled = sc * 0.19f;
      sc = scaled + g_k3A5600;
- g_hudWideBar is in both config/data_cppescape.csv (k1t) and config/data_noescape.csv (esc639: 0x53700, 0xC9870). 0x59D20 needs it to
  escape. In k1p_b, where it escapes, neither of those two is lost.
- CFeTexDict::Alloc(layer, parent) order for 0x57FA0; g_profile and the record at 0x44CB20 as one object for 0x15F10 (both older).

Files: src/hud/{hud_001,hud_003,hud_005,awards}.cpp, src/game/eventrecords.cpp, src/vehicle/playercarrumble.cpp,
harness/hud/hud_005.standins.cpp, harness/hud/hud_005.prompt.cpp (new). No shared header, no config, no new symbols.csv rows.

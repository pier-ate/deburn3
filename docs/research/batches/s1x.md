s1x (Opus escalation, 2026-12-25): the order of stack slots, read from C2.Dll 13.10.3077

1. RESULT
va       | size (insns) | before -> after | status                              | builds | note
0x12B390 | -   | 70 -> 0 | MATCH in src/physics/physics_002.cpp | 58 | plain C++; matches in the whole-program relink too
0x54700  | 262 | 13 -> 0 | scratch only, merge item for m29r's file | 8 | plain C++; 0 in the relink too
0x2C640  | 563 | 4 -> 0  | scratch only, merge item for m29r's file | 10 | plain C++, but the grouping is a guess; 0 in the relink too
0xD8530  | -   | 37 unchanged | not attempted (read only) | 0 | NOT a slot problem, see 5
0x149DB0 | 138 | 6 unchanged  | not attempted (read only) | 0 | NOT a slot problem, see 5
0x4FCA0  | 293 | 7 unchanged  | not attempted (read only) | 0 | register pair first, slots follow, see 5
In src/: 1 matched. With the two merge items: 3.

2. MECHANISM (C2.Dll base 0x10700000)
Driver 0x107855AF. Steps:
 a. Count (0x10785D05 -> 0x10788642): final tuples in code order, sources then destination, +1 to symbol+0x38 for every
    operand naming a memory object. Loops do not weight. Runs before equal tails are merged.
    A memory-form __asm block counts 2 for every address-taken object still in scope.
 b. List (head 0x108A78A4, next +0x30): size ascending, then count descending; of equal counts, first to reach it stands first.
 c. Sharing (0x10791426): last slot without a conflict and with size*2 >= the object's size, else a new slot.
    Slot count = SUM of the members, size and alignment = maximum. Records of 0x1C bytes at 0x108A7890.
 d. Sort (0x107AE0C4, comparator 0x107AE9C2) only if the slots total more than 0x80 bytes. Key count*1000/size, signed
    integer, high first. Kernighan & Ritchie quicksort with a middle pivot, not stable.
 e. Offsets (0x10790E34, 0x1077479D): ESP frame, first slot lowest; EBP frame the reverse (read from the code, not tested).
Consequence: one slot more or fewer permutes all slots of equal density. That is rule m27p-2.
Corrects w6a: density and not count; the sum and not the maximum for shared slots; no sort up to 0x80 bytes; and the tie rule.

3. TEST OF THE MODEL: order and offsets agree with the compiler on 20 of 20 functions, all ESP frames
0x2C640 (10 slots compared) 0x54700 (7) 0xD8530 (12) 0x12B390 (38) 0x130C80 (8) 0x125E20 (46) 0x118410 (15) 0x11D460 (47)
0x5CA10 (100) 0x5B670 (29) 0x42BC0 (26) 0x114270 (15) 0x112E70 (15) 0x115130 (25) 0x123FD0 (50) 0x4FCA0 (18) 0xF59B0 (3)
0x131F60 (24) 0x33130 (10) 0x56300 (5). Also about 35 variants of the first two and 0x12B390.
0xF59B0, 0x54700, 0xD8530, 0x130C80 and 0x56300 are frames of at most 0x80 bytes (list order).
The model checks OUR compiles. It says nothing about the original source beyond the slot order it must give.

4. MERGE ITEMS
(1) src/hud/strikeout.cpp, 0x54700 CB3HUDPrimaryMessage::Refresh, 13 -> 0 (batch m29r).
  Why: `row` needed a fifth counted reference and the game has none in its final code. A call written in two arms counts twice
  and is merged afterwards.
  old:
            if (!replay && !(char)icon->IsDone())   // the game tests AL
                return;
            icon->Free();
  new:
            if (replay)                             // s1x: Free written in both arms; merged later, but counted twice
                icon->Free();
            else if ((char)icon->IsDone())          // the game tests AL
                icon->Free();
            else
                return;
  Same behaviour. Pads 0..60 step 4: 0 at all 16. Relink: 0. A nested form (`if (!replay) { if (!IsDone) return; Free(); }
  else Free();`) also gives 0. Copy: build/agent_s1x/copies/strikeout_54700_f1.cpp
(2) src/track/track_002.cpp, 0x2C640 DrawTrafficDebug2C640, 4 -> 0 (batch m29r).
  Why: the last two float slots have equal density; the game's order needs one slot more in front of them.
  new, at file scope: struct SRoadEnds { CVec4 hi, lo, nearLo, farLo; };   // s1x: this grouping gives the game's slot order
  old: SRoadPair ends;     new: SRoadEnds ends;
  old: SRoadQuad p;        new: CVec4 nearHi, farHi;
  and p.nearLo -> ends.nearLo, p.farLo -> ends.farLo, p.nearHi -> nearHi, p.farHi -> farHi in the function.
  Harness 0 (copy build/agent_s1x/copies/track_002_2c640_g1.cpp). The pads and the relink were run with the same struct written
  without a name inside the function (copy ..._d2.cpp): 0 at all 16 pads (0..60 step 4), 0 in the relink. Take the named
  form: the unnamed one adds a constructor symbol containing the function's name, and ltcgfull / relink then report
  0x2C640 as "ambiguous" and do not count it. A second grouping also gives 0: SRoadPair ends kept,
  `struct { CVec4 nearLo, farLo, nearHi; } p; CVec4 farHi;`. Two groupings match, so neither is proven to be the original one.
  Which one is kept is a choice of taste.
(3) docs/research/ltcg-matching.md: append build/agent_s1x/doc_section.txt at the end, then python tools/docsplit.py;
  add to "w6a: stack slot order" the line "Corrected by s1x: rules 1, 2, 4 and 5."
(4) docs/RULES.md, replace the (w6a) line by:
- (s1x, corrects w6a) Stack slots: up to 0x80 bytes in list order (size, then reference count, then first to reach it); above that by count*1000/size, high = lowest address, with an unstable quicksort, so one slot more or fewer permutes equal ones. Shared slots add their counts. References count before equal tails merge: a call in two arms counts twice. `python tools/slotorder.py 0x<va> --refs --what ..` (ltcg-matching.md "s1x: how C2.Dll orders stack slots").
(5) CLAUDE.md command list: python tools/slotorder.py 0x<va> [--src copy.cpp] [--refs] [--what "a+1,merge b c"]   # slot order model against a traced compile, ~2 s

5. LEADS
 - 0xD8530: every slot already pairs with the game's. The rest is EAX / ECX choices, [a+b] operand order and one store.
 - 0x149DB0: slots agree; two copies through EAX / EDX stand in another order.
 - 0x4FCA0: EDI / ESI and ECX / EDX exchanged at the two loop ends. 16 of 41 paired slots differ and this was not analysed
   with the model.
 - Slots moved with few other rows (build/agent_s1x/open.py, aligned listings): 0x5B670 31 of 56, 0x123FD0 42 of 71,
   0x115130 22 of 46, 0x112E70 8 of 44, 0x5F0A0 3 of 8. Next candidates for slotorder.py --what.

6. CHECKS
 - progress.py physics/physics_002.cpp: 4159 / 4254 for the whole tree, other agents' work included.
 - tuscore --cmp physics_002: 0x12B390 70 -> 0, 0 lost. padscan 0x12B390: 0 at all 64 pads.
 - difftest 0x12B390: SAME, 95 % covered, 333 of 400 runs. annbind and switchcheck: no row.
   argroles: 1 function, 3 call sites, nothing crossed. xcuvals --operands: no row for it. gate.py s1x: 0 errors, 0 warnings.
 - test_slotorder.py --build: 7 tests pass (5 of them traced functions in one test).
 - Relink 1 of 2 (build/ltcgfull_i19, the three files replaced together, log build/agent_s1x/relink1.log): 12B390, 54700 and
   2C640 at 0. Gained 5, of which 0x54D90 and 0x56300 come from other batches' work in strikeout.cpp and 0xB4B10 is a known flipper.
   Lost 3: 0x5FD30 and 0x66C40 are known flippers. 0x5C380 StrikeSpriteDraw (0 -> 6, one load moved two rows) is NOT on
   the list. It stood at 6 in 11 earlier relinks with other files replaced (g4_4, g4_5, m13s, m14s_1, m15v_a, m20w_1,
   m21w_a, m22p_1, m22p_2, m22w_a, m22w_b) and at 0 in others, so I take it for a flipper and propose adding it to the list.
   I did not test which of the three files moves it here; the second relink was not used. Look at it in the next full link.
   0x2C640 is not in relink.py's gained list although tuscore gives 0: its symbol was "ambiguous" there, see 4 (2).

7. BEHAVIOUR: unchanged, no bug found.
8. FILES CHANGED: src/physics/physics_002.cpp (0x12B390 and its helper MirroredPoint), new tools/slotorder.py,
   tools/test_slotorder.py, tools/c2dbg.py. No symbols.csv rows.

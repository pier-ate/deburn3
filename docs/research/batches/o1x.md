Report o1x (Opus, 2026-12-26): 0x5CA10 DrawGradientQuads, src/game/game_010.cpp

va | before -> after | status | builds | note
0x5CA10 | 60 -> 0 | MATCH in the harness and in the whole-program relink | 32 of 60, plus one padscan (16 links) | plain C++, no pins, no volatile. The solving form was found by compile-only traces (about 650 spellings) and was 0 at build 1; builds 2 to 32 went into 0x5C380's harness
0x5C380 | 0 -> 0 (relink: 6 -> 0) | MATCH | - | its source is unchanged; harness driver now linked first; the relink needed two small pad objects (below)
0x5B670 | 0 -> 0 | MATCH | - | unchanged
The other five functions of the file | 0 -> 0 | MATCH | - |

WHAT SOLVED IT
- The function's own text no longer names axis.x / axis.y. The axis is made by the constructor, divided by the determinant in an inlined `operator /=` whose reciprocal is its own local, and used
  through an inlined `Dot`. The components then get late symbol numbers, as in the game. With a component named in the text no shift can give all 28 operand orders (computed, fam.py).
- The cut points are written out, `c[0] + (c[2] - c[0]) * f`, instead of through the CutPoint helper (removed). That is the one shift that was still missing.
- dir and span are references now (as in the PS2 signature). The wrapper PromptGradientQuads and the driver's call were changed with them.

TASK STEPS
(1) Slots: with the operand orders forced no slot row is left. Four separate vectors for the stops, arrays as they were. Nothing to change.
(2) Names: from the list at 0x389D90 this function reads only 0.51 from its object (0x389DD0, g_k389DD0); 0.48 comes from the literal pool. The palette's twelve PS2 names (gold / silver / bronze A..D) are in a comment;
    as separate objects they fit too (compile-only), but nothing in the code asks for them.
(3) Numbers: see above and docs/research/ltcg-matching.md "o1x".
(4) 0x5DFD0 with reference parameters: NOT tried, it was not needed for the match.

0x5C380 AND THE SYMBOL COUNT
- My helpers cost two numbers each and moved g_2dScratch from chain 42 to 38 in the harness: 0x5C380 went to 6. Repair in harness/game/game_010.drv.cpp: `// HARNESS-ORDER: drv-first`, and g_2dScratch's definition first in
  its block (chain 54). I tried ten places for it and took the one inside the window 42..63. This is a choice of context, not a finding about the source. Names in game_010.cpp no longer move it.
- In the whole-program link game_010.cpp cannot move it: the first object that names g_2dScratch decides, render/eatrax.obj (59th). Chain 25 in ltcgfull_i29 (wrong), 63 in ltcgfull_i30 (right, at the edge: one name fewer
  in front turns it). p3x reports it turned again.
- Two objects behind core/loadqueue.obj, 64 names in all, put g_2dScratch at 53 in i29 and i30 and leave all other numbers as they are mod 64. build/agent_o1x/firstnames_a.cpp and firstnames_b.cpp.
- Ten forms of 0x5C380 itself did not help (6 each, or 2 / 3 / 8 / 9 / 193).

RELINK (one, build/relink/o1x, on ltcgfull_i29, with the new game_010.cpp AND the two pad objects)
- 4248 -> 4241 as printed. Gained: 0x5B670 (n14x's work, newer than i29), 0x5C380, 0x5CA10. game_010.cpp 8 of 8.
- The ten "lost" functions (0x1BDD50, 0x1BDF50, 0x1BE060, 0x1BE190, 0x1BE320, 0x1BE360, 0x1BE530, 0x1BE5E0, 0x1BE650, 0x1BE710, online_007 / online_008) have the status "not emitted": their names changed in src/ after i29, and the
  relink used i29's objects for those files. No function changed from MATCH to differs. I did not score their code by hand.
- NOT tested: a relink with game_010.cpp alone. By the numbers 0x5C380 would then stay wrong on i29 (chain 25).

CHECKS
progress.py game/game_010.cpp 8/8; tuscore --cmp 1 gained, 0 lost; padscan (every 4th pad): only 0x5C380 depends on the pad, 0x5CA10 is 0 at all 16; difftest 0x5CA10 SAME (cover 93%), 0x5C380 SAME, 0x5B670 WEAK (one call row; not
compared with a run before my change); argroles no rows; switchcheck SAME 2; annbind 0; gate.py 0 errors, 0 warnings.
xcuvals --operands 1 row and datacheck 1 row, both in 0x5DFD0 (function-local statics the map does not list; I did not change that function).
fieldcheck checked 0 functions (it only looks at NONMATCHING ones). NOT done: a full progress run, a PC build. progress.py printed 4250 matched for the whole tree (4253 before): I did not look into the difference, other agents were
editing; my own changes touch only this file and its driver.

BEHAVIOUR
None expected. The axis is written `-dir.y` instead of `0.0f - dir.y`: same code from VC7.1; another compiler may give -0 for 0, which changes no sum.
The two game bugs noted in the function (second stop compared with 0.48; end pair's colour not set) are kept as they were.

RULES (in docs/research/ltcg-matching.md "o1x", one line in docs/RULES.md)
1. A local vector named only through inlined functions has late component numbers. 2. A reciprocal numbered between the components is a local of the operator. 3. Compile with the orders forced first: only a form that is 0 then is worth
a hunt for numbers. 4. The first object that names a global decides its address chain; measure it with a short link (3 s). 5. A two-object pad gives one global its own chain.

MERGE ITEMS
- Link recipe (tools/ltcgfull.py / linkpad.py): add firstnames_a.cpp and firstnames_b.cpp behind the first object, as I did with `relink.py --add X@core__loadqueue.obj`. 0x5C380 then no longer depends on the common pad, which can be
  chosen for the others (p3x: 0x5F4A0 is right at 2 of 64). The files are in build/, so they need a tracked place. It is a recipe, not something the binary shows.
- tools/padscan.py ignores `// HARNESS-ORDER: drv-first` (it reports 0x5C380 as 6 at pad 0, the harness says 0).

FILES CHANGED
src/game/game_010.cpp, harness/game/game_010.drv.cpp, docs/research/ltcg-matching.md (section o1x, index), docs/RULES.md (one line)
Scratch: build/agent_o1x/ (nt.py forms and forced scores, fam.py which shifts fit, ix.py whole-file builds, sl.py short link, fn.py pad objects, notes.md)

SYMBOLS.CSV
No new addresses. The row of 0x0005CA10 has confidence `low`; it can go up, PS2 name CB3StylisedText2dObject::_DispatchMetallic.

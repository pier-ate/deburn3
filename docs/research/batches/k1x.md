k1x (Opus escalation): menu widgets + tools/branchmap.py
STATUS: done. 1 new MATCH (harness and whole-program link), 3 improved, 0 lost. 15 functions tried, 9 of them from
the near-miss list (the task asked for 15 of that list: NOT reached).

FUNCTIONS (size column = game instructions; attempts = scratch builds)
va | size | status | attempts | note
0xE9C50 | - | MATCH | ~105 | 8 -> 0, link 8 -> 0: column counter = second member of a pair; its MATCH_VOLATILE is gone
0xE5B90 | 473 | NONMATCHING 113 -> 84 | ~190 | link 84. All blocks and branches are the game's now. Left: recB / id homes EBX / EBP swapped, register rotation of the return copies, one mov
0xB5D80 | 945 | NONMATCHING 175 -> 59 | ~75 | link 59. Case 6's counter = second member of a pair (`imul i,0x27E0`). Left: case 8's m_layerW load, case 17's unset text / mode slots, case 20 rotation
0xCE2B0 | 551 | NONMATCHING 349 -> 234 | ~600 | link 234. One CFeIdPair loop position. Left: 13 instructions (icon arms' tails merged), row / column in ECX / EDX swapped, measure store address
0xCC080 | - | NONMATCHING 8 | ~110 | unchanged; every spelling of the sum gives the same code
0xE0250 | - | NONMATCHING 11 | ~40 | unchanged; product via helpers / in place / declared apart
0xC07E0 | - | NONMATCHING 12 | 16 | unchanged
0xEAC60 | 683 | NONMATCHING 1 | 19 | unchanged; 9 copy-loop / name forms give the same code, the pointer-step loops 42
0xC8F10 | 206 | NONMATCHING 2 | 15 | unchanged; icon as struct member, as `style`, texture in `tex`: same code
0xDDCF0 | 326 | NONMATCHING 2 | 12 | unchanged; parent stays in ECX
0xBBB90 | 499 | NONMATCHING 9 | 9 | unchanged; row in a pair 57
0xCBE40 | 160 | NONMATCHING 6 | 12 | unchanged; zero stores as loops 8-27, +0x70 through a pointer 22-28
0xC4AC0 | 715 | NONMATCHING 82 | ~65 | unchanged; the pair counter is WORSE here (147-223); ~50 ways to re-read text[i] all give the same code
0xE84E0 | 334 | NONMATCHING 49 | 11 | unchanged; horizon = 0 in an else arm has the game's 334 instructions but scores 56
0xB8BC0 | 339 | NONMATCHING 49 | 14 | unchanged; any sprite local takes EDI from v1 (82-168)
not attempted (diff and source read only): 0xD6D20, 0xC9B00, 0xD4080, 0xD3060, 0xDF960, 0xEFF90, 0xED530, 0xDAED0, 0xE0740,
  0xC24E0, 0xEF600, 0xBCBA0, 0xCA8F0, 0xC1BD0, 0xBEC10, 0xB6F90, 0xD4C80, 0xEB5E0, 0xE8BC0
not attempted, not opened: 0xC9460, 0xE7A70, 0xF1410, 0xEBE20, 0xD2020, 0xB53F0, 0xE33B0, 0xBDD90, 0xD5AD0, 0xDA0B0, 0xBA1C0,
  0xD8530, 0xC6720; task item 5 (Func_CF2E0 by-value CFeIdPair) and item 6 (full read) not done
BUDGET: the 40-build cap was exceeded on 0xE9C50, 0xCE2B0, 0xE5B90, 0xCC080, 0xB5D80 and 0xC4AC0.

RULES
1. VC does not strength-reduce an index built from a loop counter that is a struct member at a NON-ZERO offset (`struct { int row, col; } p;
   for (p.col = 0; ..)`). Signature: the game recomputes `imul i,K` / a scaled index every pass (or keeps row and column apart)
   where ours walks a pointer. Three cases: 0xE9C50 (113 as a plain int -> 0), 0xB5D80 (175 -> 59; the same counter at
   offset 0, or alone in the struct, gives 191), 0xCE2B0's column loop. It is not a general improvement: 0xC4AC0 and 0xBBB90 get worse.
   build/agent_k1x/srscan.py (game recomputes, ours steps a pointer) leaves only 0xC4AC0 and DrawGlobe 0xF31E0 outside lowprio / EA files.
2. To put a shared fail block BEHIND the success return, write the success path inside the last test
   (`if (ok) { ..; return x; } fail: ..`). A `goto fail` from a plain sequence puts the block in front of the join (0xE5B90 107 -> 84).
3. `result = X; break;` keeps a full copy of a return block that a direct `return X;` merges with an identical one
   (0xE5B90 case 0x100: 461 -> 474 instructions, game 473).

TOOL: tools/branchmap.py + tools/test_branchmap.py (8 tests pass)
- Compares in-function branch targets and conditions, game vs our last harness build, on aligned instructions. Kinds TARGET, PLACE, COND
  (default), LACK, EXTRA. Output build/reports/branchmap.tsv (branchmap_part.tsv when filtered). No compile.
- A harness score of 0 DOES prove branch targets and conditions: they are part of the compared text; one test checks that a wrong
  target or condition is rejected. Whole tree, --matches --slack 0, all kinds: 4,372 functions, 0 rows (run before the last
  small change of the row tolerance, not repeated).
- NONMATCHING, whole tree: 283 checked, 36 with rows, 128 rows (also before that change).
- LEADS outside my files (candidates, not verified as wrong behaviour): 0x16D420 (16DC4D), 0x176290 (176403), 0x1634A0 (16357E),
  0x15C130 (15C3FF), 0x1CC910 (1CCA66 / 1CCA7F), 0x5F0A0 (5F31D), 0x58F80 (58FE9), 0xF31E0 (many), 0x161DE0, 0x21CB70, 0x21F630,
  0x6D4C0, 0x5FD30, 0x57FA0; EA: 0x212B00, 0x222AE0 (three inverted), 0x21B860 (21BA66), 0x219570 (21969A jb / jl), 0x2190E0,
  0x219F10, 0x213280, 0x2142B0.
- Widget rows read: 0xE5B90's three are resolved; 0xE8BC0 E939A is the same test with the store hoisted, not a wrong branch;
  0xB6F90 B77A5 is the glyph loop's own back edge laid out differently; 0xCE2B0's three jumps are its merged arm tails.

BEHAVIOUR BUGS found: none.
UNSAFE FORMS: none added. One MATCH_VOLATILE removed (0xE9C50).

CHECKS
- progress.py --force on the three TUs + tuscore against baselines taken before any edit: 1 gained, 3 better, 0 lost.
- One relink of build/ltcgfull_i9 (build/relink/k1x): 3,928 -> 3,931, 0 lost. Only 0xE9C50 is this batch's; 0xCE080 and 0xCE140 are j1x's
  (landed after the snapshot, same file). Link scores: 0xE9C50 0, 0xE5B90 84, 0xCE2B0 234, 0xB5D80 59.
- switchcheck, constset, storec, argroles on the changed NONMATCHING functions: no findings (switchcheck: one weak ARMS? row, 0xB5D80).
- No header and no harness file changed. No full progress.py run.

MERGE ITEMS
- CLAUDE.md command list: a line for tools/branchmap.py.
- docs/research/ltcg-matching.md + docs/RULES.md: rules 1-3 above.
SPLIT CORRECTIONS / SYMBOLS: none.

FILES CHANGED
src/frontend/widgets/C_vt_003AB500.cpp (0xE9C50, 0xE5B90)
src/frontend/widgets/C_vt_003AB5A8.cpp (0xCE2B0)
src/frontend/widgets/widgets_002.cpp (0xB5D80)
tools/branchmap.py, tools/test_branchmap.py (new)

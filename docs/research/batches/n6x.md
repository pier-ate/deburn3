n6x (Opus): 0xEFF90, 0x1C340, 0x1BB6B0, 0x195DD0, 0x5F0A0, 0xF2010, then the many-forms tools
============================================================================================

0 new MATCHes. 0xEFF90 went from 5 to 1 (plain C++, in src/). The other five functions are unchanged; two of them got no build at all.

RESULT TABLE
va | size | status | score before -> after | builds | note
0x000EFF90 | 0x97F | NONMATCHING | 5 -> 1 | 12 | plain C++; left: one compare row at +0x89B/+0x89F
0x0001C340 | - | NONMATCHING | 23 -> 23 | 2 (117 forms) | cause of the second key loop's sum found (symbol numbers), not reached
0x001BB6B0 | - | NONMATCHING | 31 -> 31 | 0 | source and rows read only, no form built
0x00195DD0 | - | NONMATCHING | 147 -> 147 | 0 | source and rows read only, no form built
0x0005F0A0 | - | NONMATCHING | 59 -> 59 | 2 (45 forms; the first run was stopped by its time limit) | the control copy scored 130, not 59: these scores do not carry over
0x000F2010 | - | not-attempted | 6 | 0 | no new idea

CHANGES
1. src/frontend/widgets/C_vt_003AB4C8.cpp
   - `static const float kOptionLabelX = 68.0f;` at file level, used for all five loaded 68.0 (0xEF450 twice, 0xEFF90 three times). The 68.0f argument of MoveBar's SetupBar call stays a literal.
   - SetShade takes the colour object (g_feFade.colour, g_feColourSelected, g_feWhite; default g_feColourHighlight) instead of an index from g_feFade. FeShadeRef is gone.
   - SetPosX takes the sprite as `CFeSpriteDef *const &`.
   - C4C8PlaceValue (size.x) and C4C8SlideValueIn (size.x, pos.y) read the sprite again through m_lists[2][i].
2. harness/frontend/widgets/C_vt_003AB4C8.drv.cpp: g_feColourHighlight was undefined there (/FORCE:UNRESOLVED). Now defined and in the escape array. Without this the new source scores 73: the colour is loaded
   once and kept. That the object also escapes in the whole-program link is assumed, not checked (no relink).

NEW RULES (docs/research/ltcg-matching.md "n6x", one line in docs/RULES.md)
1. Home of a float literal: the first NAMED const float whose load C2 folds becomes the home of that value for the whole program (0x107CDE3A..0x107CDE8D, 0x108114E0). Sign: a literal read from outside 0x3B1684..0x3B2354.
2. Compare of two variables that both live in memory: the one whose range is dropped to memory first is the memory operand, the other is loaded into a scratch register. Traced for 0xEFF90 only.
3. Reading a list element again instead of through a named pointer shifts the numbers of the later address temporaries and so turns `base + offset` sums.

BEHAVIOUR
No change intended. The shades are now read from the named objects at the same addresses as the indexed ones: 0x557880, 0x557890, 0x5578A0, 0x557990. In a build that places these globals elsewhere, the named
objects are read instead of memory behind g_feFade.

CHECKS
Done, for this one TU: progress.py (11/12, --no-map), tuscore --cmp (0 lost, 0 gained, only 0xEFF90 changed), annbind (0 rows), switchcheck (no rows), argroles (12 functions, 59 call sites, 0 rows),
fieldcheck (1 function, 0 flagged). xcuvals --operands printed "0 TUs", so it checked nothing. difftest 0xEFF90: SAME, 309 of 318 runs ok, 62% of the code covered; the 9 others were not
looked at (a first run died with a broken process pool, this is the second). gate.py n6x: 0 errors, 0 warnings, 9 info.
Not done: any relink (no new MATCH; 0 of 2 used), so the whole-program score of 0xEFF90 and the home of 68.0 there are unknown. If another file needs a 68.0 literal in memory first, the home can differ.

MERGE ITEMS
1. include/frontend/C_vt_003AB4C8.h (shared, not edited): `void Func_EF450(int item, int firstWord, bool selected);` -> `void Func_EF450(int item, float firstWord, bool selected);` (the PS2 map has
   PrepareItem(int, float, bool)). In a scratch build with it 0xEFF90 is also 1, with a named box pointer in case 2. The callers at 0xEF060 and 0xF0D30 need floats then; other files that include the header were not scored.
2. The move of multi.py / mul.py / calleeshape.py to tools/ was NOT done (no turns left). build/agent_n6x/nf.py covers members, free functions, header copies and edits outside the function and could be the base.
   Also useful there: tw.py (one compare followed through register allocation), xs.py (expression table), gs.py / ch.py (symbols by number).

LEADS
- 0xEFF90, last row: game `mov edx,[esp+0x1c] (keep); cmp [esp+0x18] (i),edx`. Needs `i != keep` in the source and i dropped to memory before keep. In ours i has a reload of its own in the compare's block
  (web 120), keep has not. About 100 forms (order of the test, references, copies, volatile reads, equal arms, scope and initialiser of keep) give 1 or 2 at best. Nine matched functions have the game's form, e.g.
  0xD0D80 +0x4E3, 0xCC440 +0x60F, and 0x8BFF0, which has both forms.
- 0x1C340: the first key loop's sum is t#468 > t#42f (right), the second t#4b4 > t#468 (the game: t#468 first). By the key formula it turns when 0x69 to 0xB4 fewer symbols come before it. `const unsigned char &key =
  e->keys[k]` in UnlockByKeys takes 0x2D away at the same score of 23. Getters for database, count and elements change nothing. Three classes: guard with g = 0 behind it 23, one volatile read of g_vehicleDb 43, plain for 170.
- 0x5F0A0: forms with the car compared first scored 156 to 218 in the copy (its control 130). Build the forms with the driver's own callers before trusting any score.
- 0x1BB6B0: with m_players[i] in both loops (74, older note) only the first loop's test is left; it wants an address of its own for the test, not shared with the row pointer.
- 0x195DD0: inline functions the PS2 map lists first there: CGtV2d::GetSquaredLength, DotProduct, GetLength, operator*=(float), operator+, operator*(float), operator-.

SPLIT CORRECTIONS
none

PROPOSED config/symbols.csv ROWS
none

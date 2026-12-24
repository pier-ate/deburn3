m2b (Opus): scoring and rendering, rule search. Worktree D:/Projects/b3-alloc. STATUS: complete.

Totals: 2 new MATCH, 3 lowered, 0 lost; 18 functions of the owned folders attempted.

va | size/name | result | builds | note
0x41EC0 | FeViewPassB (water.cpp) | MATCH, 62 -> 0 | 9 | q[2][4] split into qa[4], qb[4] (one frame object more)
0x41480 | FeViewPassA (water.cpp) | MATCH, 9 -> 0 | 18 | the three quad blocks are one struct (frame objects fewer)
0xF31E0 | DrawGlobe (fe3d.cpp) | NONMATCHING 1391 -> 1287 | 37 | flat position in one expression, GlobeVertex's d one function-scope vector (frame 0x334, the game's is 0x374: 0x40 too small)
0x195DD0 | DetectNormalNearMiss (score.cpp) | NONMATCHING 407 -> 329 | 42 | rule 44: one boxMin for both cars (358); C before D, A before B, C scaled whole
0x459C0 | BlurSetup (render_022.cpp) | NONMATCHING 114 -> 106 | ~75 (over the 60 cap) | rule 44 on a vector; 27 reachable with equal-arm ternaries / volatile, forms in the note, not in src
0x33740 | FlushFlareC | NONMATCHING 128 | ~60 | 91 reachable with volatile channel reads, forms in the note, not in src; best lead left here
0x367C0 | DrawLightTrails | NONMATCHING 12 | 32 | no move
0x4D310 | MessagesUpdate | NONMATCHING 16 | 12 | no move
0x4A470 | BoostFlameSide3 | NONMATCHING 106 | 12 | no move
0x488A0 | BoostFlameFrame | NONMATCHING 62 | 12 | no move
0x48C00 | BoostFlameEdge | NONMATCHING 463 | 9 | no move
0x34130 | CStreak::DrawList | NONMATCHING 42 | 11 | no move
0x33130 | FlushFlareA | NONMATCHING 19 | 10 | no move (42 at best)
0x2EF90 | InitBlurEffects | NONMATCHING 22 | 9 | no move
0x453F0 | DrawScrapes | NONMATCHING 2 | 10 | no move
0x1935F0 | ScoreUpdate | NONMATCHING 3 | 10 | no move
0x194A80 | DetectNonSlamTakedowns | NONMATCHING 8 | 12 | no move
0x2F650 | RenderLoadingFrame | NONMATCHING 74 | 29 | no move
Read only (no build): 0xF2010 6, 0xF59B0 31, 0x461C0 59, 0x192EA0 7 and 0x198E60 9 (31 and ~95 forms in m1b), 0x4B4D0 161, 0x4A740 329.
Not attempted: 0x365D0 68, 0x32020 107, 0xF9CE0 262, 0x3C8A0 1.

NEW RULE (proposed 45)
The NUMBER of aggregate locals (arrays / structs = frame objects) decides how VC orders the stack slots of scalars with equal reference counts.
When only slot order is left, split an array (q[2][4] -> qa[4], qb[4]) or merge arrays into one struct with reference names.
Evidence: 0x41EC0 62 -> 0 (one object more), 0x41480 9 -> 0 (objects fewer); c[2][4] for c0 / c1 alone gave 49.
No move on 0x367C0, 0x4D310, 0x4A470 (122-178), 0x48C00 (732-738) and, in scratch, 0x2C640, 0xA4220, 0xED530. Only 2 cases support it.

RULE 44 ADDITIONS
- It also holds for vectors: one CVec4 for two uses in separate places (0x459C0), one CVec2 for two boxes (0x195DD0 407 -> 358).
- Slots of two products: `CVec2 s(a, b)` evaluates b first; it gave 0x33740 the game's halfW / halfH slots where swapping the two statements swapped them.
- Equal-arm ternary on a product stops the factoring of a*h + h into (a+1)*h (0x459C0, scratch only).

RULE 44 SEARCH over all unmatched functions (build/agent_m2b/r44.py, output r44.txt): 13 hits
0x41EC0 0xDB4E0 0xF31E0 0x459C0 0xC6720 0x11D460 0x18F060 0x16D420 0x9CB60 0x1A20F0 0x57FA0 0x195DD0 0x19F560
Built: the four in owned folders (0x41EC0, 0xF31E0, 0x459C0, 0x195DD0). The other nine were NOT built; they are leads for their owners, no change / score pair available.
Rule 45 tried in scratch for other folders: 0x2C640 4 (10 forms, 42-556), 0xA4220 18 (9 forms, 18-57), 0xED530 4 (5 forms, 112-127): nothing to apply.

RULE 43: nothing to do. The CONV_EXPOSE lines still in code of the owned folders (score.cpp 0x1959A0, fe3d.cpp 0xF5D50, render_004.cpp, render_005.cpp) are all in functions that already match.

BEHAVIOUR: no difference found. constset and argroles: 0 rows for the five changed functions. branchmap --slack 0: 0 rows for 0x41480, 0x41EC0, 0x459C0.
0xF31E0 has 3 rows: `jns` for the game's `jg` after cmp -1 (read: the same loop, cnt >= 0 against cnt > -1; writing it as > -1 scores 1293), two branch targets not traced.
0x195DD0 has 3 rows, PLACE only (return false label 5 bytes later).
Both of these are still far from matching (81% / 78% aligned), so these tools see them only in part.

CHECKS: the nine changed TUs rebuilt with progress.py --force after the last edit, tuscore --cmp against the start: 2 gained, 0 lost. annbind clean.
Relink of ltcgfull_i14 (two used): m2b (water, render_022, fe3d) 4018 -> 4020, gained 0x41480 and 0x41EC0, lost 0;
m2b2 (the same + score.cpp) 4018 -> 4021, lost 0. The third gain there, 0x1987A0, is m1b's match already in this worktree, not m2b's.
Only comments changed after m2b2 started compiling (notes in six files).

FILES CHANGED: src/render/water.cpp, src/render/render_022.cpp, src/frontend/render/fe3d.cpp, src/score/score.cpp (code);
src/render/C_vt_003AB368.cpp, radialblur.cpp, render_006.cpp, render_007.cpp, sparks.cpp (notes only). No header or harness file.
MERGE ITEMS: none. SPLIT CORRECTIONS: none. SYMBOLS: none.

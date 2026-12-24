m3p (Opus escalation, wave i): physics, online menu screens, debug, last EA function
STATUS: finished.
RELINK (build/relink/m3p_a, on ltcgfull_i15 with only the two changed files replaced): 0x9CB60 gained; 0x12B390 337 -> 334 there too.
The tool lists 0x458C0 as lost. It is a rename: the source is now `??_0CVec4` (commit 9ca405e1c), the i15 object still calls it
DivideInPlace ("not emitted" under the new name). Scored under the old name with dllcmp it is score 0 in this link, so nothing was lost.
Assigned 24, built for 14, matched 1. The other 10 were only diffed (0 builds) and are open, not exhausted.
"builds" = hand-chosen forms compiled in this batch.

va | harness score before -> now | status | builds | note
0x9CB60 | 55 -> 0 | MATCH | ~55 | caption arm as helpers ListCaptionText / ListCaption / ListCaptionPanel, and one equal-arm argument `sprite ? font : font` (rule below)
0x12B390 | 337 -> 334 | NONMATCHING | 20 | plain C++, in src: one `pos` for both loops. c in its arm 337, B in the loop 337, mp for pos 349, dir reused for c 359. `moved` local before dmg: 489; with ternaries on damage / mp / model type 490-491, on partBase 379; Normalise in both arms 542 (frame 0x284). The game's EBX/0x294 pair did not appear in any of these.
0x12D640 | 70 | NONMATCHING | 30 | first random step. `(float)rng->Int()` (no unsigned cast) gives the game's `fild [ebx]`, but the step then ends in `add eax,ecx; mov [ebx+4],eax; mov eax,[ebx]` (game: add ecx,eax): 93. Same 93 through a CRandom* / CRandom& / member struct / field statements; multiplications in one expression 100; step written with locals 114-130. Cutting the rest of the function off at 7 places leaves that step unchanged, so its form is decided locally, not by function length.
0x1ADD60 | 110 | NONMATCHING | 11 | equal-arm ternaries testing index / j / i: 109 (graphics flag tested through index; not in src: a ternary form below 0), others 110-244
0x1AB820 | 183 | NONMATCHING | 11 | AddNearTri: load order, ternary on a or b 183-191; subtraction order 208; Vec4Sub 266; struct copies 209
0xB1EA0 | 14 | NONMATCHING | 12 | row addresses walked by hand (for-increment or end of body) 195-213; ternaries on texts / cells 14-28
0x9C910 | 16 | NONMATCHING | 12 | ternaries, volatile reads or stores, const int & on (i, j): 16. `players` through a volatile local 15 (not in src: a volatile form that does not reach 0)
0x213280 | 212 | NONMATCHING | 9 | EA: pre-increment, walkers for q / destination / tail 274-386, '~' arm last 293
0x130C80 | 22 | NONMATCHING | 8 | 0.05 literal placement, SubDirect, named vectors, bool: 22; negated && 46
0xA4220 | 18 | NONMATCHING | 11 | half / sum as locals 18; at outside 34; volatile or CVec2-built product 34-40; shared scaled 168; ternary 361
0xA9D10 | 19 | NONMATCHING | 7 | ternaries in the caption arm of the header (scratch header): 19; the difference starts at the clamp
0xB0AC0 | 32 | NONMATCHING | 21 | ternaries on count / list / index 32 (175-188 for two), named dst 32, i declared first 80
0x95190 | 39 | NONMATCHING | 20 | goto end block 42, swapped arms 39, ternaries on strings / bank 188-305, strings set in both arms 68
0x131F60 | 59 | NONMATCHING | 11 | q as pointer / volatile 59, set in both arms 192, statement orders 109-132, ternary 322
0x1AE340 | 89 | not built | 0 | diff read: `and esp,-8` + sub 0x10 in the game, sub 0x14 in ours; one register row (0x1AE615 EDI / ECX)
0x12A210 2, 0x12C860 4, 0x12FEE0 6, 0x90FC0 16, 0x9C360 10, 0x97520 9, 0x9BF20 2, 0xA3460 2 | not built | 0 | diffs read only
0xA76D0 3 | not built | 0 | left as told (blocked by the clamp)

NEW RULE (evidence: 0x9CB60, one function; not yet confirmed on a second)
  A constant zero kept in a callee-saved register competes with the pointers for it, by use count. If the game keeps a pointer in EDI
  where ours keeps the zero, one more use of that pointer can turn it: an equal-arm argument `sprite ? font : font` on ONE argument of
  the inlined helper. Only `font` worked; the same form on colour, text, height, anchor, pivot or style changed nothing.
  To find the block: in scratch builds replace single zeros by 1 and see which one moves the allocation.
  Negative evidence: the same lever moved nothing on 0x9C910, 0xA9D10, 0xB1EA0 and only one row on 0x1ADD60.

SPLIT CORRECTIONS: none.
MERGE ITEMS: none.
SYMBOLS.CSV ROWS: none.
BEHAVIOUR DIFFERENCES FOUND: none.

FILES CHANGED: src/frontend/online/C_vt_003ABE7C.cpp, src/physics/physics_002.cpp. Every other modified file in the tree belongs to other agents.
CHECKS (both files): progress.py --force ok; tuscore --cmp: ABE7C 1 gained 0 lost, physics_002 1 better 0 lost; switchcheck, argroles,
constset, constset --tunables, branchmap --slack 0 --matches: no rows for either function; fieldcheck: no rows for 0x12B390 (it does not check
MATCHes, so 0x9CB60 is not covered by it); annbind clean. Whole-tree gate and full progress were not run (other agents were editing).

i3b (Opus): render, fx, frontend/render (after i2b). STATUS: complete (2 new MATCH, 0 lost in the harness; relink: see LINK)

va | size | status (harness old -> new) | attempts | note
0x2DF00 | 487 insns | MATCH, 13 -> 0 | ~1,100 builds | Get() on every spr->size.x/.y (13 -> 6), then the logo size as a CVec2 product + AddVec2 at the two far corners (rule 1)
0xF2570 | -- | MATCH, 6 -> 0 | ~490 builds | rule 1: AddVec2 at the four `c[1] =` sums, first static as a CVec2 product
0xF6DC0 | -- | NONMATCHING, 2 | ~1,000 builds | the CVec2 product forms move the wrong rows (12-20); q6/q7 with 3 dead locals 6. The one pair left is size.x * invX
0x40820 | -- | NONMATCHING, 6 | 45 of 88 planned builds | 4 product forms x dead-local counts: 6, one 44
0xF59B0 | -- | NONMATCHING, 31 | ~120 builds | the game reads where->z twice; forms that reproduce the two loads score 54-69 (y0,x1,x0,y1 order best)
0x3AAD0 | -- | NONMATCHING, 101 | ~530 builds | best 100 (lighting sum with the y term named first), not applied. The game keeps M.row[3] in XMM2 across the joins and reloads it after the hasMatrix arm and after FrustumTest; no form reproduces it
0x488A0 | -- | NONMATCHING, 62 | 41 builds | left: XMM roles and load order of corners[2..3]
0x4D310 | -- | NONMATCHING, 16 | 13-71 builds | dead-local probe only: 16/51
0xF9850 0x35A80 0x453F0 0xF2010 0x393C0 0x367C0 0x33130 0x49FD0 0x4AE40 | -- | NONMATCHING, unchanged | 13-71 builds each | dead-local probe only, no reaction. Not read for structure
0x48C00 0x17C170 0x365D0 0x461C0 0x459C0 | -- | NONMATCHING, unchanged | 0 builds | code read only, no form built
0x4A470 0xF5D50 0x3C8A0 0x41EC0 0xF31E0 0x41480 | -- | not attempted | 0 | budget used on rule 1

RULES
1. (0xF2570, 0x2DF00) Which operand is loaded first in an SSE product `[mem] op [mem]` can depend on the NUMBER of initialised
   locals / inlined-helper parameters / temporaries of the function (apparently VC's symbol numbering), not only on the source order.
   0x2DF00: products through operator*(CVec2, CVec2) (or an equivalent helper) match at N = 2, 3 or 4 extra int locals depending on
   the form; the hand-written `CVec2(k * Get(x), ..)` never does, at any N of 0..64. 0xF2570: N = 22, 30, 54, 62.
   Method: probe with N `int u = 0;` locals (uninitialised ones do not count); write the product as a CVec2 operator first; if some
   N gives 0, sweep natural forms that change the count (wrapper inlines with reference parameters, a named temporary).
   Honest limit: AddVec2 was picked by that search because it gives the right count. It is behaviour-neutral, but it is not
   evidence that the original had such a helper.
   Functions that react to N: 0x1C2D90 0x4D310 0xBEC10 0x4E450 0x121560 0xC8F10 0xED530 0x10A490, and 0x1807C0 (a MATCH that breaks).

LEADS (other owners)
0x1C2D90 (cg1/render2d/render2d_005): 9 -> 6 with 4, 12, 20 or 28 extra int locals; the row that moves is the frac product
([esp+40] * [eax]), the rest is [ebx+8] * [esi]. Not applied: dead locals are not a source form.
Sweep of dead-local counts over other owners' functions stopped after ~32 functions: no new MATCH.

FILES: src/render/eatrax.cpp, src/frontend/render/render_001.cpp. No header or harness changes. No unsafe code.
MERGE ITEMS: none. SPLIT CORRECTIONS: none. SYMBOLS: none. BEHAVIOUR BUGS: none found.
CHECKS: progress --force + tuscore --cmp on both TUs: eatrax 5/5, render_001 4/5, 2 gained, 0 lost; switchcheck, argroles, constset, clean.
LINK: build/relink/i3b (snapshot build/ltcgfull_i2, both TUs replaced): gained 3, lost 0: 0x2DF00, 0xF2570, and 0x66C40
(flow_004.cpp, not touched here). No null relink was run, so 0x66C40 is not shown to come from this batch; i3s reports the
same function as matching in the link again.

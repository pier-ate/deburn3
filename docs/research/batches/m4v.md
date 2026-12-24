m4v (Opus): exchanged base / index registers as a class, then vehicles and coronas
STATUS: done. 1 new MATCH applied (0x18CBC0), 3 more MATCHes ready as merge items (0x453F0, 0x1C6850, 0xEAC60); all four also match in the
whole-program relink m4v_a. 0 MATCH lost.

va | size | status | before -> now | builds | note
0x18CBC0 | 347 insns | MATCH (harness and link) | 2 -> 0 | ~115, OVER the limit of 60 (the rule was worked out here) | SStreamArena::AllocBytes: `align ? p + n : p + n`, n widened after the align store
0x1C6850 | 35 insns | MATCH in scratch and link, NOT applied (cg1/render2d) | 2 -> 0 | 2 | CFeTexDict::Alloc, open since the first months; merge item 1
0x453F0 | 281 insns | MATCH in scratch and link, NOT applied (render/) | 2 -> 0 | 39 | merge item 2
0xEAC60 | 683 insns | MATCH in scratch and link, NOT applied (frontend/widgets) | 1 -> 0 | 20 | merge item 3
0x1A4710 | 913 insns | NONMATCHING, NOT applied (world/) | 5 -> 1 in scratch | 60 | volatile read of the two LOD globals; left: [k + ids] order at +0xCA8
0x1935F0 | 663 insns | NONMATCHING (score/) | 3 | 34 | 3-306; see rule 4
0x3C8A0 | - | done by m3b meanwhile | 1 | 6 | ternaries 1-179
0x10FCE0 | 371 insns | NONMATCHING | 89 | 36 (m3v had ~77 already) | m3v's lead with the first dot written out: 99-138 with 371 instructions (src has 367); best `d1.y * w.y + d1.x * w.x`: only x / y roles of the registers are mirrored (99). Not in src: no lower score
0x115130 | 878 insns | NONMATCHING | link 109 | 17 sublinks | my position / pos copied by words 153-158, nd and nc in one struct 322, nd as a vector / other order / walker, fall and f in other steps, names of the arm vectors: all 109
0x183140 | - | NONMATCHING | 6 | 12 | rule 2's changes: 6, the rest 29-122 (the two XMM reloads do not follow the rule)
0x1CC910 | - | NONMATCHING | 17 | 12 | the same: 17-127
0x11C7C0 | 609 insns | NONMATCHING | 599 | 15 | 599-772 (l3v had ~230 builds)
0x10AC20 | 426 insns | NONMATCHING | 36 | 2 | m3b's lead (order of the two arguments of 0x10B210) is not in its rows: stack slots only. namesearch.py: the seven pointer locals' names change nothing
0x105BD0, 0x11D460 | - | not attempted | 51, 602 | 0 |

RULES (scratch cases build/agent_m4v/e1..e19.py: 20-250 small functions per build, under 1 s)
1. The order inside [a+b] comes from the compiler's numbering of the two values, not from how the address is written. In straight-line
   code it follows the parameter order (`this` counts as the LAST parameter) and even the offset of the loaded field (e5.py: the order
   flips once, at one offset). In loops it flips with things far away: one more loop in front flips it, two flip it back (e17.py:
   p K p K ..), and so do an `if` BEHIND the loop, a `switch`, `(x > 3) != 0`, a bool local. Dead locals, extra statements, inline
   helpers and every spelling of the address itself change nothing. This explains rules 37, 48, 50, 55 and esc560 as cases of one thing.
2. So with only such rows left, leave the row alone. Try about ten neutral changes of the BLOCKS elsewhere in the function, one at a time:
   `if (n > 0)` in front of a for loop (0x453F0), a do-while, `(a < b) != 0`, a bool local for a test, an equal-arm ternary, a
   reference index or walker in an earlier loop (0x3C8A0, 0xEAC60). About one in three flips it in the scratch cases; in the real
   functions 1 of 12 (0x453F0), 1 of 20 (0xEAC60), 0 of 34 (0x1935F0), 0 of 40 (0x1A4710).
3. Straight-line code: the equal-arm ternary with the index itself as condition, `a[i ? i : i]` (0x1C6850), or a member as condition
   around the sum (0x18CBC0). `p ? ..` on a pointer the compiler knows to be non-null changes nothing. On a loop counter `i ? i : i`
   breaks the loop (134-179).
4. `lea r,[ptr + k]` with k = -(this + const), a counter rebuilt from a walking pointer (0x1935F0): it flips when the same k exists
   anywhere else in the function, also behind the loop (e13.py, e15.py): the second of two such loops is always flipped. In the game
   both of 0x1935F0's loops are, so a third use of p[0x55E + i] is missing in our source. None found that leaves no instruction.
5. An equal-arm ternary on a value that is widened (byte to int) moves the spill of the wide value in front of the statements before
   it; widen it into a local at the place where the game stores it (0x18CBC0 6 -> 0).
6. For GPR address order only: two exchanged XMM loads (0x183140, 0x1CC910) did not react.

BEHAVIOUR
0x18CBC0: argroles checked it (6 call sites, no rows). branchmap, fieldcheck, constset and switchcheck had nothing to say: they skip MATCH
functions or it has no switch ("0 functions checked"). No behaviour difference found elsewhere. The merge items below change no value or branch (the three are plain C++, equal arms / a guard the loop tests anyway).

RELINKS (1 of 2): m4v_a on ltcgfull_i15 with vehiclemodel.cpp and scratch copies of the three merge items: gained 0x18CBC0, 0x453F0, 0x1C6850,
0xEAC60, and 0x1C59A0 (not mine: render2d_006.cpp's current source). Its one `lost`, 0x458C0, is not a loss: the snapshot's object still
has the old name DivideInPlace, the source is operator/= since m3b, so the tool reports `not emitted`; render_022 was not replaced.
(The 4095 it prints counts replaced files twice.) Sublinks for 0x115130 used a copy of i15's objects, deleted again.

MERGE ITEMS (each scored on the whole file: no other function moves)
1. src/cg1/render2d/render2d_006.cpp, CFeTexDict::Alloc 0x1C6850 2 -> 0: `FeMoveBlock(&m_layers[layer].blocks)` ->
   `FeMoveBlock(&m_layers[layer ? layer : layer].blocks)`. No parameter swap at the ~384 call sites needed.
2. src/render/sparks.cpp, DrawScrapes 0x453F0 2 -> 0: `if (count > 0)` in front of `for (int i = 0; i < count; i++, list++) {`.
3. src/frontend/widgets/widgets_007.cpp, FeListScroll 0xEAC60 1 -> 0: above ListCell add
     static __forceinline void WStrCpyRef(UTF16 *dst, const UTF16 *src)
     { const UTF16 *const &s = src; *dst = *s; while (*s != 0) { src++; dst++; *dst = *s; } }
   and in mode 1 write `WStrCpyRef(ListCell(this, k), (const UTF16 *)L"$ -");` (that call only; the L"-" call behind it stays WStrCpy).
4. src/world/trafficmodels.cpp, RenderTraffic 0x1A4710, NOTE ONLY (volatile, no MATCH): `LodDist2(*(MATCH_VOLATILE float *)&g_trafficLodNear)`,
   the same for g_trafficLodFar: 5 -> 1.
5. docs/research/ltcg-matching.md and docs/RULES.md: rules 1-3.
The scratch copies of 1-3 are build/agent_m4v/rl/*.cpp (made from the sources of this evening; apply the edits, don't copy the files).

UNSAFE FORMS: none. No volatile added. AllocBytes's equal-arm ternary is plain C++ and commented.

CHECKS: progress.py --force + tuscore --cmp on vehicle/vehiclemodel.cpp: 1 gained, 0 lost. annbind: no rows. gate.py m4v:
0 errors, 0 warnings. The full progress.py was not run (one TU changed, no header or harness file).

FILES: src/vehicle/vehiclemodel.cpp
SPLIT CORRECTIONS / SYMBOLS: none

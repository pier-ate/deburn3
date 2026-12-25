n5x (Opus): 0x4B4D0, 0x4A470, 0x1AB820 (2026-12-26)

va       | before -> after | status                          | builds              | note
0x4B4D0  | 153 -> 0        | MATCH (harness evidence)        | 30 + 3 of the file  | DrawBoostGlow, plain C++, in src
0x4A470  | 106 -> 106      | NONMATCHING, src unchanged      | 2                   | BoostFlameSide3; source order of the vertices read off the game's code, colouring condition computed, see LEADS
0x1AB820 | 183 -> 183      | NONMATCHING, src unchanged      | 0                   | GatherWalls; differences read, search prepared, see LEADS

What stopped the last two: from about 01:35 the machine had 0.8 to 1.4 GB free, below the 1.8 GB that a link needs, for more than an hour. No link was run below the limit.

HOW 0x4B4D0 WAS SOLVED (steps with the score each left)
1. The halves are formed twice, once for the plate's place (pip) and once for the half size (h), and each pair is scaled in place: 153 -> 89 -> 50. The game has two `halfH * scale.y` products.
2. `step` is begun before both (`g_bf454 - 6.0f`) and scaled last; `CVec2 p = h` stands behind both pointers of the loop.
3. pip, sprd and p change only through small inlined functions (FlipX, AddX, ScaleBy) and operators: 50 -> 41, and all 549 instructions stand. This is the new rule below.
4. col.w in two statements in front of `at`: 6.
5. The text's last corner is looked up again behind the glyph loop: 0.

NEW RULES (written up in docs/research/ltcg-matching.md "n5x", one line in docs/RULES.md)
A. Symbol numbers of a local vector's components. A component that the function's own text names (`pip.x`) is numbered early, with the locals; one that only inlined functions or operators touch is
   numbered when those are expanded, 200h and up. The numbers order the operands of every sum and product. So an opsort.py scan that wants a number 200h higher means: the source has a setter, an accessor
   or an operator there, at ALL places of that component. Evidence: 0x4B4D0 (pip.x #12b against #216).
B. Products of a shared half stay apart when each pair is scaled in place behind its own constructor.
C. `x = a; x *= b;` fixes which of two loads comes first where the order of the factors in one product does not.
D. Reloads behind a loop follow the numbers of the values: a pointer looked up again behind the loop has a later number than one kept over it.

LEADS
0x4A470 (read from the game's code and from traces of three forms; not proved by a build unless it says so)
- Vertices are written in pairs: pts[i], pts[i+1], uvs[i], uvs[i+1], cols[i], cols[i+1]. Reason: stores without a successor leave the scheduler in source order; only those whose register is needed again
  move up. In the first block and in the long arm the rest stands as pts, pts, uvs, uvs, cols, cols. The tail fits the same order. Per-vertex bodies (324 forms, one link) score 175 or more.
- Order of the head: c, clear, xs, xEnd, fade, yT, yB, uScale. Reason: values that share a register keep their order (XMM0: colour load, clear, xs; XMM2: fade, yB; XMM4: g_bf430, 1.0f;
  XMM3: uScale's sum, clear's reload, len), and fade's own piece takes XMM2, so xs and xEnd stand before it.
- Colouring: xs 0, xEnd 1, yB 2, uScale's sum 3, then something takes XMM4 before zero 5, yT 6, c 7. The only value seen in XMM4 long enough is the tail's u. In the offline model (km.py, which gives the traced
  order of the present form) u needs a raw count of 16 where the three traced forms have 12, and 15 or 16 values in the head block (traced: 14; the model itself counts one too many there); block borders in the head (up to three, all orders) never do it. So look for a source
  that names u once or twice more: a by-value parameter that the pair helper changes itself (`u = (u - xs) * uScale;`), `float u = x; u -= xs; u *= uScale;`.
- Ready to run: build/agent_n5x/a3.py (14,080 forms with pair helpers) and a2.py (15,400 without), `multi.py a3.py --quick --sm --top=60`; its last column shows the registers of c / zero / yT (goal: c7 z5 y6).
0x1AB820
- In the game the loop looks the node up again behind the quad (`rn = &rs->m_track->m_nodes[nd]`; 0x1AC3FD `lea ecx,[edx+esi]` with nd * 10 kept in ESI since 0x1AC1B3), as behind the first quad, so GatherQuad returns nothing.
  Known since l1w to give those rows but 244 in all, because the EAX / ECX / EDX turn is one or two steps off from 0x1ABD74 on.
- The opsort.py --scan that the task asks for first was NOT run (it links too). Rule A may be what m53x's "+200h" stands for here; not tested.
- The second point is loaded and stored (into q1 and q3) before the first is loaded; the near triangle forms b - a before c - a.
- Ready to run: build/agent_n5x/w1.py through multim.py (many forms of a MEMBER function in one link): 7 point orders x 8 triangle bodies, then node access x flags x return.
- `python build/agent_n5x/qrun.py 90` runs both searches, one link at a time, each only with 1.95 GB free (summary in q.log).
  None of these forms has been built yet: a compile error in one of them is possible.

CHECKS (src/render/C_vt_003AB368.cpp, the only source file changed)
 progress.py --no-map: built, whole tree 4239 of 4254 matched, EA 432 of 433 (includes other agents' work; one of the new ones is mine). The file was not changed after that build.
 tuscore.py --cmp against the baseline from before my first edit: 0x4B4D0 153 -> 0, 25 of 27 at 0, 1 gained, 0 lost (open: 0x4A470, 0x4A740).
 difftest 0x4B4D0: cover 99%, ok 180 of 180, class WEAK: the only differences come from trials in which the game itself read or wrote through a null or wild pointer. I did not pin an object and repeat it.
 fieldcheck 0x4B4D0 0 flagged (it only reads NONMATCHING functions); argroles 27 functions, 75 call sites, no rows; switchcheck and xcuvals --operands no rows; annbind no hits; gate.py n5x 0 errors, 0 warnings.
 datacheck --report ran; no row for 0x4B4D0 in datawrong.tsv.
 NOT DONE: the whole-program relink for 0x4B4D0 (0 of 2 used; not enough free memory). Whether it also matches there is open. No full progress.py run.

BEHAVIOUR: no change intended. In 0x4B4D0 the second flip of the shadow offset is written `0.0f - x` instead of `-x`: only the sign of a zero could differ, and the game's code is the subtraction.
FILES CHANGED: src/render/C_vt_003AB368.cpp (0x4B4D0 and the helpers FlipX, AddX, ScaleBy in front of it); docs/research/ltcg-matching.md (section "n5x"), docs/RULES.md (one line).
MERGE ITEMS: none for shared headers. SPLIT CORRECTIONS: none. SYMBOLS: none.

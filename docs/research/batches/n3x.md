Batch n3x (escalation, Opus). Continues docs/research/batches/m59x.md. 3 of 3 functions MATCH in the harness, all in plain C++, all in src/.
Scratch: build/agent_n3x/ (cp.py = many source forms of one function in one harness build; specs d4_*.py, d3_*.py, d9_*.py; notes.md).

va | size | before -> after | status | builds | note
0x000D4C80 | 0x4FD | 12 -> 0 | MATCH | 11 of 60 | src/frontend/widgets/C_vt_003AB5D0.cpp. The slot's text sprite is the local `hint` in both arms; EndsBeyond builds each edge up in a local; RoomBefore (m59x's helper with a dead null test) removed
0x00032020 | 0x3A1 | 40 -> 18 -> 0 | MATCH | 20 of 60 | src/render/render_004.cpp. Rim radius 1.0 as a double; the dome's sizes and factors as named values; the TU's harness links the real D3D library now
0x000F9CE0 | 0x7FC | 167 -> 31 -> 0 | MATCH | 8 of 60 | src/frontend/render/render_010.cpp (the task names C_vt_003C3EB4.cpp, which does not exist). SetXY helper, second group of edge colours written out, flat arm's colours through references with hi first, shadow constant first

NEW RULES

1. (0xD4C80, sets d4_f .. d4_k) A pointer that the game reads again from its slot at every site need not be read again in the source: a local whose web is split is
   loaded again from its slot at each piece, right in front of the piece's first use. Test the plain local first, at every subset of the sites (12 -> 6), then a read-again helper.
2. (0xD4C80) The order of the two sums of a float compare: a sum through a pointer that is live already comes before a sum through a pointer loaded in the same block,
   whichever side it is written on; both of one kind: the left operand first. No symbol number counts there. A float built up in a named local
   (`edge = s->size.x; edge += s->pos.x;`) keeps its statement's place (24 -> 0), if the arm behind the test does not use the same expression.
3. (0x32020, sets d3_a, d3_b) One more reference to the slot of an x87 result (cosine / sine) without code: `x = (float)(cosf(angle) * 1.0)`, a DOUBLE factor 1.0 (`1.0 *`, `+ 0.0`,
   `- 0.0`, `/ 1.0` do the same). It makes `fstp [c]; fld [c]; fstp [x]`, which the peephole turns into `fst [c]; fstp [x]`. Slots are ranked by reference count, so this moves the slot
   (40 -> 18). No effect: a FLOAT factor 1.0f, `(float)(double)x`, by-value or reference helpers; `-(-x)` gives the slots but two fchs.
4. (0x32020, sets d3_c .. d3_p) `lea r,[a + j]` against `[j + a]` in a loop: at the last operand sort the counter j is an optimiser temporary t#N (key N * 40h mod 10000h) against the
   named a (v#M, key M * 20h). Which one is first hangs on HOW MANY values the function has in front of the loop: here j's number has to pass 400h, where the key wraps to 0.
   Natural lever: give the function's constants names (plain, not const, locals: `int points = 8; int segments = points - 1; float pi = ..; float toTurn = 1.0f / (2.0f * pi);`).
   They are all folded, but each name and each arithmetic step takes a number. 24 of the 84 texts tried with such names match (d3_p), with literals none; so it is no question of one
   spelling. Inlined helpers that only forward their parameters add no numbers. When a row like this is all that is left: scan dead named locals first (d3_l: 6 to 17 blocks of 8 match)
   to see whether the number is the cause at all, then look for the natural names.
5. (0x32020) A function with an inlined D3DVertexBuffer_Lock needs the REAL d3d8ltcg.lib in its harness: with the stand-ins 6 rows (slots of y0 / v, `xor ebp,ebp` against
   `mov [eax],41710h`) differ that are right in the whole-program link. Two things make the library faithful: `// HARNESS-LINK: xgraphicsltcg.lib d3d8ltcg.lib ..` in THIS order (d3d8ltcg's globals.obj
   is then the last CIL module, so D3D::MakeRequestedSpace keeps stdcall, f41d; the other order costs 19 rows), and the address of each library function that RenderWare calls in the
   driver (`void *volatile g_d3dNativeRefs[] = { (void *)&D3DDevice_SetStreamSource };`, else DrawEffectStrip 0x32580 0 -> 36). The library must replace ALL D3D stand-ins of the TU
   (one left over: LNK1169).
6. (0xF9CE0, set d9_a) `movaps r2,r1` of a value that goes straight into a store of a CVec2's y (0xF9EC7 for r[2].y, 0xFA084 for pts[2].y) = an inlined `Set(x, y)`: its parameters are
   values of their own. `q.x = a; q.y = b;` gives no copy. The form raised the score at first (167 -> 277, registers turned) although it was right: judge such a form by the
   rows it is about (the head's rows were all right but for register names), not by the total.
7. (0xF9CE0, sets d9_b .. d9_e, build/agent_n3x/cnum.py) The operand order of sums with a component of a GLOBAL struct (`r[0].y + b.y`, r in g_2dScratch): the global's components are symbols
   g#N, the locals' components v#N, larger number first. The game can have x sums with the local first and y sums with the global first: the global's components then straddle the end of
   a chunk of 32 numbers (here r3.y r0.x r1.x in the first, r1.y r0.y r3.x in a later one). The place in the chunk hangs only on the other fields of the same global that the function names:
   dead ints or dead CVec2 values do not move it; a colour group written out instead of a loop, and each SetXY on the scratch points, do (loop -> written out moved r3.y from 297h to
   2BFh, two SetXY two back). So: read the numbers (cnum.py), then try loop / written out and Set / member writes in the OTHER parts of the function: 277 -> 103.
8. (0xF9CE0, sets d9_f, d9_g) `d1 = G * c; d2 = G * c; ..` with a global CVec4 G: VC merges equal products. Through `const CVec4 &flat = G;` it does not. If the game computes all of them and loads G
   again for each, G has no register: the destination that is alive over the others (hi, XMM2) is written FIRST in the source, although its mulps stands behind them in the game.
   (lo, mid1, hi, mid: 31; hi, lo, mid1, mid: 6; with the second operand through a reference too: 0.)

DEAD ENDS (do not repeat)
0xD4C80: 7 places for the text variable 30-613; the edges as floats at 0xA0 12-45; the 0x9C sprite in a local at 6 places 25-184; `hint` in the anchor lines / the last block 141-275.
0x32020: `for` index loops 30, unsigned counter 22-24, short counter 154, int a / b 79, u through a helper 161, rr written out 104, a reference or pointer to the vertex 263, one strip helper with a and b as parameters 52-69,
corner values in locals 98-142; a double constant local for the rim 95 (gets a slot).
0xF9CE0: r[1] / r[2] assigned as CVec2(x, y) 478 (m1b); y stored first in Set 199 / 355; edge colours as an array or `(&hi)[i]` 334-630 (dword copies); pos in a local 490; the second colour group as one loop with the
first's shape 262-284.

MERGE ITEMS
- include/core/vec2.h: the local helper SetXY(CVec2 &q, float x, float y) of render_010.cpp is what a member `void CVec2::Set(float x, float y)` would be. Not measured as a member (other folders' header).
- docs/RULES.md / ltcg-matching.md: rules 3, 4, 5, 6, 7 and 8 above are new; 6 confirms rule 337.
- The long history notes at 0x32020 and 0xF9CE0 can be cut now (both start with `The rest of this note is history`).

SPLIT CORRECTIONS: none.   SYMBOLS.CSV ROWS: none.

- harness/render/radialblur.psconst.cpp line 2 names render_004.shaderconst.cpp as its model; that file is empty now (comment only, radialblur still 28/28).

BEHAVIOUR: no difference from the game known in any of the three (difftest SAME). Against our own source before: 0xD4C80 lost the RoomBefore helper with its dead null test, the game has none;
0x32020 and 0xF9CE0 compute the same values as before.

CHECKS
- Harness: tree 4241 / 4254 (includes other agents' work). tuscore against the state before: C_vt_003AB5D0 12/12, render_004 5/5, render_010 2/2, 0 lost.
- Whole-program relink n3x_a on build/ltcgfull_i26 (1 of 2 relinks used): 4220 -> 4221; gained 0x32020, 0xD4C80, 0xF9CE0; lost 0xBDD90 and 0x1A6070, the two that always show there because of renames.
- gate n3x 0 errors 0 warnings; annbind 0; switchcheck SAME; argroles no row; xcuvals --operands no row for the three files; datacheck no wrong operand in the three;
  difftest 200 of 200 trials SAME for each (coverage 98 / 99 / 100 %). fieldcheck has nothing to check (it reads NONMATCHING functions only).
- Slip: waitmem gave up at 1.25 GB free before the last harness run (radialblur) and the command went on; the run was fine, but it was under the 1.8 GB limit.
- NOT done: no full progress run, no fresh whole-program link of the current tree, no PC build.

FILES CHANGED
src/frontend/widgets/C_vt_003AB5D0.cpp, src/render/render_004.cpp, src/frontend/render/render_010.cpp,
harness/render/render_004.drv.cpp (link line, SetStreamSource address), harness/render/render_004.d3d.cpp and render_004.shaderconst.cpp (stand-ins removed, comment only)

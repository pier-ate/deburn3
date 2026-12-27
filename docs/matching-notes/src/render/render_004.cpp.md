# Matching notes: src/render/render_004.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

`SDomeVert() {}`
(q33x) puts the array into LTCG's block of start-up objects, as in the game

## 0x00032020 BuildEffectDome

FUNCTION: 0x00032020 (MATCH n3x 40 -> 18 -> 0, 20 builds, plain C++: rim radius 1.0 as a double (one more reference to the slots of cosine and sine without code), and the dome's sizes and factors as named values (the index loops' `[a + j]` order hangs on how many values the function has in front of them). The harness links the real D3D library now. The rest of this note is history. m59x 80 -> 40, 70 builds, plain C++: the high end of v and its range are ONE variable (`vRange -= vLo` behind inv: the copy takes k's dead XMM2, and in inv * y0 * vRange the value that appears first stands last); k and vLo need no copies (set in both arms and spilled = stored in each arm, the two stores are merged behind the join); u's value stands behind the colour store, so it shares XMM1 with y0; the inner x is written before y's value. Left: the slots of cosine and sine have 3 references in the game, 2 here (`slotorder.py --what` with both + 1 gives the game's order but for y0 / v), y0 reloaded in front of v, [a + j] in the index loops. Tried on the 40: cosine / sine named, through references or a helper 65-120 (the cosine then stays in XMM7 over the inner loop), volatile 202-216; y0 written out 81; one counter per index loop no change (j is v#140 there, a#19 and b#1b lose: opsort.py); a / b written out at each use 103-166 (b folds onto a). Before: s3x 87 -> 80, 47 builds: the loops used copies of k and vLo made after the join, the game's `movss [24h],xmm2` / `[38h],xmm3`.
Left, from regorder.py: 1.0f must beat `inv` for XMM4 (keys 159 and 166; 10 values alive after the join, not 12). k2 as memory (volatile) does that: 80, 42 other rows;
with `vHi, k, vLo` as the arms' order vHi / k / vLo are in the game's XMM0 / 2 / 3: 90, 37 other rows, the slots then left. The game's sine has 3 references, vLo 2. m14r 95 -> 87, 50 forms: `k *= one` after the join gives the game's single store of k and 2.0f in XMM6; y0 as a local after it. Without y0 105 (222 instructions); v as one value before the loop 97 (fewest masked rows, 50); k, y0 in front of angle 96; c / sn locals 113-155; the inner stores in another order 176-191; block scopes round the loop no change. Left: 14 stack slots (game: inner count, sine, ring count, k, cosine, vLo, y0, u, range, v), [base+j] in the index loops. m12r unchanged, 56 forms: equal arms on j in the first store of each index loop 91; `(k + zero) * -0.25f` gives the game's head but 173; a block border anywhere 101-181.m4b unchanged, 12 forms: k through a reference or copied 95, as an int sign 130, k * -0.25f in a local 118.m3b 107 -> 95: `j = 0` between a and b in front of a do-while. ~67 forms: unsigned j gives [base + j] in the second index loop only (101); the inner vertex in struct order 190, x in front of diffuse 100-101; a second variable for k after the join is copied away. l3b: 107 holds, 20 forms: k assigned once after the join (volatile store) gives the game's single slot store and 2.0f in XMM6 but 144-177, equal-arm ternaries 169-212. l1b 126 -> 107: vertex 0 written in the struct's order x, y, z, diffuse, u, v (all six pointer registers are the game's now). Left: k gets its stack slot inside the two arms, the game keeps it in XMM2 to the join; x stored last in the inner loop; [base+j] against [j+base] in the index loops (16 forms of a / b / j, all the same code). j1b 130 -> 126 (masked 67 -> 54): the first ring's start in its own short, so the second index base keeps a register. i6b 184 -> 130: the cosine, the sine, `k * -0.25f`, `a * a` and u are written out at each use instead of through the named locals c, sn, y0 (VC still computes each once); this gives the 0xABC frame. Left: 2.0f in XMM6, where u sits in a slot, and the first index loop's b folded onto a. Specs build/agent_i6b/unn.py, s32b.py. Older: h11b 319 -> 186: the vertices are ONE flat global array indexed by ONE running `int vert` (vert++ after vertex 0 and after every inner vertex): VC then makes the game's six induction pointers and its single inner cursor by itself. A short index, a cast of the ring array or walked pointers score 408-420 / 319. range, inv and y0 are locals. The pointers' registers follow the source order of the stores backwards. Left: the game keeps 2.0f in XMM6 and u in a slot, frame 0xABC vs 0xAB8, and the first index loop's b is not folded onto a. ~700 climber builds. w60f 405 -> 319: six `float *`/`unsigned *` field pointers (py, pv, pu, pd, pz, px = &g_domeRings[0].v[0].<field>) walked a vertex at a time (+= 8 floats after vertex 0 and after every inner vertex, the inner loop stores through *py / *pz / ... and pu[2] / pv[2] (u2 / v2; [1] until 2026-11-25 wrote v and u2: a behaviour bug, score unchanged)) and a 33-down ring counter: VC then keeps six IVs with the game's absolute starts and emission order (declare y, v, u, d, z, x; the register of each pointer does not follow the declaration order); still open: the game's inner loop uses ONE cursor (eax = copy of the y pointer, [eax-4] .. [eax+0x18], the other five advanced by 0x20 + 0xE0 outside the loop) and spills the v pointer to [esp+0x14], ours keeps six pointer increments in the inner loop (tried: inner `SDomeVert *p = (SDomeVert *)(py - 1)` / `float *q = py` copy with `+= 56` after the loop: all six registers match the game but p is `lea eax,[ecx-4]` + a v spill, 322; py itself as the cursor with py[-1] .. py[6] and the others += 56: 315 but needs casts); w60c: the game's six pointers start at the ABSOLUTE addresses 0x4D7060 / 64 / 68 / 6C / 70 / 74 (x, y, z, diffuse, u, v of g_domeRings[0].v[0]) with no base register, each +0x20 per vertex and +0xE0 after the inner loop (`add 0x20` then `add 0xE0` before the inner loop, the vertex-0 stores use [reg-0x100]), the rings counted down in [esp+0x2c] = 0x21: so every field is indexed straight off the global array (a constant start per field, hence one IV each) and `ring` is never an index, whereas ours addresses through a register base (`r` / `p` pointer) and merges the fields into one IV; w49g 422 -> 405: the ring's 7 inner vertices walk a vertex pointer `p++` with a counted `n = 7 .. 0` (the game's inner loop is eax += 0x20 plus a separate down-counter, not an index j; 422 -> 414), and the index loops write two triangles of three per j with `n += 3` after each (the game adds 3 twice and reuses the b + j / a + 1 + j registers; 414 -> 405; the second index loop now has the game's shape); tried, no gain: six float/unsigned pointers walked per ring (+64 floats each, 430), one vertex pointer for the whole ring loop (skeleton diff 121 -> 102 but score 425), `SDomeRing *r` walked with a 33-down counter (421), b computed before a / (ring + 1) * 8 (the first index loop keeps b = a + 8 folded, game computes both leas from base; the same text compiles identically); the game's six IVs + 0x21 down-counter + inner counter in [esp+0x1c] and pass compared from memory are the same cause (no free registers) and are still open; w27c: the ring's cosine and sine are the compiler intrinsics (cosf / sinf),
not maths.h's __asm Cos / Sin: the game stores ST0 twice, `fst [local]; fstp [vertex.x]`, which only the intrinsic
gives (ours had fstp to a temporary and an SSE copy). Those rows now agree; the score went 417 -> 422 because the
frame grew 4 bytes against a function whose slots all differ anyway. A running vertex index (`verts[n]`, n++ per
vertex, `j < 7`) compiles to the same code as the ring/vertex form: still one pointer, not the game's six
(y, v, u, diffuse, x, z, each +0x20 after the first vertex and +0xE0 after the inner loop, rings counted down
from 0x21, inner count 7 in a stack slot). Earlier notes: the inlined vertex-buffer lock + push-buffer reserve and the vertex copy match (the index copy was 0x540 bytes, half the list, until mvp_loop28; now 0xA80 like the game's 0x2A0-dword rep movsd); the game strides six separate vertex pointers (+0x20/+0xE0) through the ring loop and has a 0xABC frame (ours indexes g_domeRings from one counter, 0xAA8 frame); esc441: conv now SAME (pass on the stack: two driver sites + CONV_STACK(pass), 419 -> 417); tried: `g_domeRings[ring].v[..]` at every use and a flat SDomeVert[ring * 8] index instead of the `r` pointer (no change: ours still one IV + end compare, the game six IVs + a 0x21 down-counter))
Builds the 33 x 8 vertex dome for the effect (pass 0 and 1 differ in the mirror sign k, the v range and
the index/vertex offsets), uploads the vertices into the locked vertex buffer and the 1344 indices
into the index memory.

`float vRange, k, vLo;`
m59x: vRange is the high end of v first, then (`vRange -= vLo`) the length of v's range

n3x: the dome's sizes and factors by name; all of them are folded. Written as literals the index loops load `[j + a]` for the game's `[a + j]` (18 -> 0):
the counter's temporary needs a higher symbol number there. 24 of 84 texts with names match (build/agent_n3x/d3_p.py), so it is no question of one spelling.

the sine, the cosine and u are written out at each use (VC computes them once), i6b
x, y, z, diffuse, u, v: this order also gives the six walking pointers the game's registers (l1b)

`g_domeVerts[vert].x = (float)(cosf(angle) * 1.0);`
n3x: rim radius 1.0 as a double: no code, the slots' order (40 -> 18)

`int j = 0;`
between a and b, as the game sets them up (m3b 107 -> 95)

## 0x00032810 PushEffectTarget

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

(q34x) `= 0` written out: LTCG keeps such globals in a block of their own (0x4A1C70-0x4A1F70), files in link order, not with the plain ones.

`D3DVertexBuffer *g_effectVB = 0;`
0x004A1CF8 (q34x: these four from debug/entitymgr.cpp)

`SDomeVert g_domeVerts[33 * 8 - 1];`
0x004D7060 (q33x: from core/zerodata.cpp)

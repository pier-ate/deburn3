# Matching notes: src/frontend/render/fe3d.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const float g_k39922C    = 0.875f;`
0x0039922C the globe's points stop short of the poles, as a share of 90 degrees (q37x: the copy all code reads)

## 0x000F31B0 CSprite::SetScale

`unsigned short pitch;`
+0x0C 0..65535 -> 0..180 degrees

`unsigned short yaw;`
+0x0E 0..65535 -> 0..360 degrees

One vertex of the grid: the direction vertex is moved by the latitude offset, lerped to its up vector, put in
view space through the globe matrix and lerped (by `flat`) towards its flat-map position.
The scratch vectors every vertex expansion shares (one stack slot each in the game).
Four SEPARATE function-scope vectors (tp, tq, ts, tr), not members of one struct: the game's frame ranks them one
by one (p, q low, the spill slots, then s, r; a struct kept them adjacent: DrawGlobe 1708 -> 1490, w46a). A
struct of references to them is not resolved by VC (1689), so they travel as four reference parameters.

m67x: the mesh as the game indexes it, 33 rows of latitude by 65 columns of longitude (CGlobeMesh in fe3d.h has the
same three tables as flat arrays). With two-dimensional arrays and references to their elements the loops below get
the game's pointers: 1287 -> 1007 -> 956.

`tq = Lerp(Vec4Add(dir, lat), up, 1.0f);`
m67x: the moved direction is an unnamed temporary (4 references, not 8)

`ts = Vec4Add(Vec4Add(Vec4Add(flatPos, lat), lon) * 100.0f, m.row[3]);`
one expression (m2b 1391 -> 1326)

`D3DDevice_SetVertexShaderConstant(94, g_2dVSConst, 2);`
(b4x) d3d8ltcg's body expands here: shadow copy, then 0x34F9A0

AssignRef: only these forms keep the game's store order (core/assign.h; 0xF5D50 375 -> 130)

## 0x000F31E0 DrawGlobe

(history: n2x 110 -> MATCH, 0 in the whole-program link too: one variable for the sprite's alpha, the lines' brightness and the
share of the flattened position; no local for the last flush's count; the driver has the real BindShadowTexture (spots 2 and 3
below came from its stand-in). m67x 1287 -> 110, plain C++, frame 0x374 = the game's: the mesh tables are [33][65] arrays and GlobeVertex takes const references to their elements, natural loops (1287 -> 1004); count = 0 right after render state 0x3D gives the EBX zero; the moved direction is an unnamed temporary and the four loops share one counter i (956 -> 120); the angles as two statements each with a plain 1/65535. Left, four spots: (1) `pitchDeg * keep` 0xF33F2, the game loads pitchDeg first; (2) render states 0x40 / 0x97 before the loops, 0xF3664-0xF36CC: the game stores three immediate 1s and keeps the dirty count in EAX, ours keeps 1 in EAX; (3) three padding rows behind that; (4) one load one row later. Notes: build/agent_m67x/notes.md, docs/research/batches/m67x.md | m2b 1391 -> 1287: the flat position is one expression (1326, frame still 0x374) and the moved direction d is one function-scope vector (1287, but the frame is then 0x334, four vectors too small). cB as tq / ts / cA with d local: 1307-1314; with td 1345-1420. The game's slot 0x220 holds cB and the product temporaries of the texture strips, 0xA0 / 0xB0 the first / second vertex's d of all six loops. k1b 1356 -> 1391: render state 0x97 is set to 1 before the grid (0xF36CC), this source had 0; the score rises because zero then stays in EDX as in the game but the frame moves. Driver: its five batch-draw stand-ins unfolded (-8). About 35 forms of the angles, the cap loops and the long-lines index: 1388 at best. w48l 1490 -> 1368 (skeleton diff 463 -> 151, 2075 insns vs the game's 2094, frame 0x374 = the game's: cA is ONE function-scope CVec4 reused for the billboard strip colour (`cA = g_feFade.m_selected` in place of a block-scope `sel`; the game's 0x2B0 slot holds both, ranked low and not shared with the Lerp temporaries) 1490 -> 1427; the V coordinate `float v = (float)cnt * k;` computed BEFORE the first vertex of each pair in the texture-strip loop and the three billboard loops (the game's cvtsi2ss + mulss sit at the top of the iteration and v stays in a register) 1427 -> 1379; `count >= 0x40` for the long-lines flush (game `cmp 0x40; jl`) -3; tried, no gain: cB at function scope (same score), alpha computed after `cA = spr->colour` (+2); left: cB game 0x220 shared with the vertex `d` temporaries (ours 0x90), loop IVs of the long-lines / texture loops anchor as pointers in ours (game: integer index IV, `lea esi,[edx+ecx-0x860]; shl esi,4`), the `d` slots of the first loops game 0xA0/0xB0 vs ours 0x1F0/0x210) | w46a 1708 -> 1490 (stack-slot rows 683 -> 515, skeleton diff 485 -> 463: the four per-vertex scratch vectors are SEPARATE function-scope CVec4 locals tp, tq, ts, tr passed as reference parameters, not members of one GlobeTemps struct: the game's frame has p 0x10, q 0x20, five spill slots, s 0x50, r 0x60, a struct kept them adjacent and the spill slots below; a struct of references to separate locals is not resolved (1689); left: frame 0x364 vs 0x374 (the game's lat/lon CVec4 sit at 0xA0/0xB0 next to the spill slots, ours at 0x1F0/0x210; cA/cB game 0x2B0/0x220 ours 0x90/0xA0; one 16-byte object at the top), the billboard loops take ONE `lea` of &tq and &m for both vertices where ours takes two (tq/m lea counts game 13, ours 16; a pair helper GlobeUpPair did not change it: 1502, reverted), c in a local slot [0x84] in the game and a spill slot in ours, slotrefs.py mis-attributes slots read after a call with pushed args still on the stack) | w39a 2347 -> 1708 (skeleton diff 848 -> 485, 2081 insns vs the game's 2094; 683 stack-slot rows, 408 moved, 150 operand, 48 regalloc left): THE BIG ONE was the long-lines loop's row index hoisted into a local, `int row = r * 65;` before the inner c loop and `i = row + c` (2286 -> 1711: count moves into EBX as the game's, the mesh is loaded per outer iteration, 12-instruction insert/delete pairs vanish; `r * 65 + c` inside the loop left count in a stack slot and the mesh in EBX); GlobeTemps member order p, q, s, r (-3); the same `col = k + 1` hoist in the texture loop: no change; cA/cB at function scope: no change. Earlier stages: the three billboard loops `cnt > -1; cnt--, r++` (the game: dec, add row, `cmp -1; jg`; `cnt >= 0` gives jns, `cnt >= 0` with `cnt--, r++` gives jge cmp 0) 2347 -> 2331; texture strip flush `count >= 3` (game cmp 3; jl) -> 2329; `phase < 0xFF` compute-first rowLim arm (game jae to the zero arm) -> 2317; the tail flush reads g_2dBatchCount once into a local (`pending`, the game keeps it in EBX and passes it to RwXbDrawWithState) -> 2286. Tried: escaping g_globeMesh in the driver again: 2693 (count then lands in EBX as in the game, but every vertex store reloads the global, the game's IV pointers vanish). Left: stack-slot order (the game's p/q temporaries sit at 0x10/0x20, s/r at 0x50/0x60 with the int spill slots 0x3C..0x4C between; ours p/q 0x30/0x40; frame 0x364 vs 0x374; cA/cB game 0x2B0/0x220), 408 moved rows (scheduling of the Lerp/Transform expansions), the lat-loop 16-byte slot packing; the texture loop's k IV anchors on pos (cmp 0x11030) where the game anchors on dir (cmp 0x410). w13c 2514 -> 2347, 2120 instructions vs the game's 2094: `switch (signed char mode)` with the cases in the game's physical order 2, 1, 0; vertex stores as `float *pos = &quad[vi].x` (x, y, z) + `quad[vi].colour` + `float *uv = &quad[vi].u` (u, v), which gives the game's three induction pointers (EAX x, EDX colour, ECX uv; three plain `.x/.y/.z` members give four); the second vertex of a pair indexed `(3 + k) * 65 + c` so the loop IV anchors on the first vertex (cmp 0x11850 / 0x18A10 as the game, `i + 65` gave 0x11C60 / 0x18E20); the texture strip loop `cnt >= 0` (cmp -1; jg); Flush2D expanded in place at the tail (TU-local Flush2DInline + harness stand-ins). Left: count lives in a stack slot and the mesh in EBX over the polar / texture / mode loops (the game keeps count in EBX and reloads `g_globeMesh` at each outer iteration and each flush; it started when the stores went through `quad[vi]`: `&quad[count++]` pointers kept count in EBX but gave one pointer), the long-lines loop anchors on dir (cmp 0x861) where the game anchors on pos (0x1923), frame 0x364 vs 0x374 and the slot order of cA/cB (game 0x2B0 / 0x220, ours low), the mode loops are 2-4 instructions longer, texture strip loop 5 shorter. Tried without gain: escaping g_globeMesh in the driver (2753: DrawGlobeQuads/Backdrop reload per store), `r * 65 + (c + 1)` for the long-lines second vertex, esc495 2524 -> 2514: 1/65535 read from the .rdata object g_k3B1EBC (constset: the literal, even through a float local, folded `pitch * 180 * k` / `yaw * 360 * k` into 0.0027466 / 0.0054932, which the game's pool lacks; the game keeps k in XMM1 from 0xF32D4); ours has ~100 fewer instructions than the game in this build (1997 vs 2094); esc433: latScale = `0.0f - latK` with the product named first (one expression folded to * -1.1428572f), 2535 -> 2524; first full body, 2093 instructions = the game's count; frame 0x364 vs the game's 0x374, ctx in EBX (game EDI, with the zero kept in EBX), the per-vertex 16-byte temporaries pack differently (the game's `d` slots differ per loop), the game inlines Flush2D at the tail (ours calls it), scalar set-up scheduled differently; tried: function-scope shared temps (GlobeTemps q/p/s/r: frame 0x434 -> 0x364), cA/cB block-scoped and cC = t.r (no change), CVec4 assignment copies)
FUNCTION: 0x000f31e0 ?DrawGlobe@@YAXPAUCFeSpriteDef@@PAX@Z

n2x: one variable for the sprite's alpha, the grid lines' brightness and (below) the globe's share of the flattened
position: numbered before pitchDeg, so `pitchDeg * weight` loads pitchDeg first (0xF33F2)

`weight = weight * 0.75f + 0.25f;`
m67x: in place (the game multiplies XMM0, 0xF326F; a new variable loads 0.75 first)

esc495: the game loads 1/65535 once (XMM1, 0xF32D4) and multiplies by 180/360 first, unfolded. One expression
folds into one constant (0.0054932, not in the game's pool); m67x: two statements do not.

`CMatrix my, mx;`
m67x: equal reference counts, so the declaration order is the slot order

`int count = 0;`
m67x: here (its zero is the EBX that all the zero tests below use, 0xF333E)

`float latScale = 0.0f - latK;`
esc433: one expression folds to latDeg * -1.1428572f (not in the game's pool)

`RwXbSetRenderState(0x97, 1);`
on for the globe's lines (0xF36CC stores 1; this source had 0 until k1b)

m67x: the four loops share ONE counter that is tested against lim / rowLim (one stack slot in the game, 956 -> 120):
i is the column in the three line loops and the row in the textured strips, j the other index.
p3x: both numbered before lineColour (a local's number follows its first use): the order of the reloads behind a line vertex
depends on the symbol numbers modulo 64 (tools/padscan.py), and this order is right at more of the 64 pads.

`if (g_2dBatchCount > 0)`
n2x: no local for the count (three reloads at 0xF49B7 in the game's order)

## 0x000F59B0 DrawGlobeQuads

m63x: ScaledExtent takes the scale by reference and reads it twice, so each axis keeps a pointer of its own whose number mod 8 orders the
product's operands (x: 3, z first; y: 0, size first); `left2` is a variable of its own, not `left` again (register keys of both bands).
h14b / h8p: one mesh pointer per strip, DrawGlobeQuad reads the mesh again, the colour is stored through AssignRef.
FUNCTION: 0x000f59b0 DrawGlobeQuads (m63x 31 -> 0, plain C++, the CONV_STACK pin dropped: `where` lives in EBX, which an aligned caller passes on the stack)
Draws the globe's backdrop as three triangle strips of black quads: the top and bottom bands of the
view (scaled 0.704 / -0.717 of its height) and a band around `where` (x, y, scale in z).

The bottom band (m63x: with a left edge of its own).

## 0x000F5D50 IN_OBJECT

FUNCTION: 0x000f5d50 ?DrawGlobeBackdrop@@YAXPBUCVec4@@IM@Z (j1b 130 -> 0: the uv rectangle is two CVec2 (8-aligned slot in the game, 110), t per quad (102), the driver calls DrawGlobe from an aligned provider (18: the early `add esp,4` after Rotation; the link had it already), y per quad (8: the scale / y slots), the colour's address exposed and its value copied after the texture bind (0). Older notes. h18b: 130 holds: Rotation called in both arms 220, m copy-initialised 226, rows copied one by one 143, the angle as if or ternary 138 / 130, m at function level 130. h8p 375 -> 130: the vertex helper reads the mesh
once into a local and stores x, y and the colour through AssignRef (the quad address is no longer hoisted and the store
order is the game's); scale, size and uv are declared before they are assigned, t before p. One cause is left: the game
pops Rotation's pushed slot (`add esp,4`) before the first TransformPoint, ours at the end of the quad, which moves every
[esp+n] of the first quarter by 4; Rotation in a scope, a switch, an inline helper or `for (;;) { .. break; }`,
TransformPoint + where in a helper: all 130. Older notes: w51b (375, no change: conv lines SAME; the game does not hoist mesh+0x19230 above a quad's vertex stores (`add esi,0x19230; push esi` after the shader constant call), ours does and spills it across the TransformPoint calls; tried the argument as &quad[0] / a local SGlobeVertex *, u-colour-v store order 381, size before scale 434, size after BindShadowTexture 415, size as const CVec2 & 489, scale after Bind 446) | w19d (375, no change; the draft is the game's shape, 499 vs 502 instructions): the 78 stack-slot rows come from one swap, game scale at ebp-slot 0x50 below size at 0x58 (ours size 0x50, scale 0x58), plus the MakeUvRect temporary at 0x10 (ours 0x20); computing the last block's y before x moved the score to 398 (not kept); the game loads the mesh once per quad and stores the colour between the u load and u store, ours stores it first through eax and keeps `lea esi,[eax+0x19230]` for the push; 85.8%: instructions, corners and uvs follow the
game; scale is computed before size is copied (that order gives the game's `size.x` load, `mulss [where+8]`); the uv
rect is built in MakeUvRect's local and copied out, as the game does. Left: the game doesn't CSE the quad base
(stores [esi+0x19230..], then `add esi,0x19230; push esi`), ours keeps mesh+0x19230 from the first vertex and spills
it; the game pops the Rotation push before the first TransformPoint (ours defers it); scale/size/x/y slots and the
colour load/store schedule differ; esc442 (375): the game's slots after the Rotation push are x 0x4C, scale 0x50,
y 0x54, size 0x58 (ours scale 0x58, size 0x50); `CVec2 size;` declared before scale and assigned after: no change
(375); no look-alike; a slot/scheduling case for the permuter)
DrawGlobeQuads' textured twin: the quad around `where` is split into four quarters (half extents hw, hh scaled by
500 / where->z); when `angle` >= 180 the two left quarters are built through a rotation of (angle - 270) degrees
(0 from 270 on) about Y, the right quarters are always flat. Every vertex is offset by `where`.

(b4x) The unit axes, static bytes in the game (core/vec4init.h).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`CGlobeMesh *g_globeMesh = 0;`
0x004A1D80 (q33x: from C_vt_003AB530.cpp, by its place in the block)

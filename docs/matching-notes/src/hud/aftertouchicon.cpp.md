# Matching notes: src/hud/aftertouchicon.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`static CVec2 s_boostVerts[7] =`
0x003FCF38 (dp1: with constructors, by their block)

`CVec2(0.0f, 0.0f), CVec2(0.5f, 0.0f), CVec2(1.0f, 0.0f), CVec2(0.5f, 0.45f),`
a literal: with krBoostMiddle the rest becomes start-up code (q25x)

`static CVec4F s_boostTint(0.2764706f, 0.3627451f, 0.5f, 1.0f);`
0x003FCF70 (dp1: objects of a class with a constructor, by their block)

## 0x0004FCA0 HudDrawBoostIcon

FUNCTION: 0x0004fca0  (MATCH m50x 7 -> 0, 8 builds, plain C++: the polygon read as s_boostPolys[k][j] behind the rows, the second loop's uv row in a local, see the loops. The rest is history. m9h 7 unchanged, 16 forms: equal-arm call arguments 7 (no effect), a float store in equal arms 128-146, uvs / w in named locals 31. k1p 12 -> 7: the fade kept in fade[k] and pos[k] in a local, both needed. Left: EDI / ESI for the
stepped row offset at the first loop's end, ECX / EDX for the fade pointer at the second's. h7d 122 -> 12. The harness was at fault (184 / 122 there, 52 in the whole-program link):
the real batch2d.cpp now stands for the 2D draws and hud_standins.h is gone. Then: one CVec4 `colour` and one `k` for both
loops (52 -> 34, the game's shared slot), the uv row and the second loop's corner row each in a pointer local, pos / uv
declared at the top (-> 12). Left: the first loop's fade pointer and row offset sit in each other's spill slot ([esp+0x18] /
[esp+0x1c]), and ECX / EDX swap where the fade pointer is stepped; ~2,000 variants of the loop heads, the fade
statements, the declarations and the draw arguments: nothing below 12. Notes below are from the wrong harness.
h5h 130 -> 122: the poly's vertex index is a byte offset into both tables. No gain: every
position of t / f / pulse among the reads (122-185), pulse from an inline or in a block, glow in a block of its own (215),
colour declared then assigned (148). Older: w49af 189 -> 130: the two GetPlayerCar(0) reads (right, left) come BEFORE the
fraction f and pulse in the source (the game's first player-count test precedes cvttss2si; f, pulse sit between the
two tests); left: pulse is spilled at [esp+0x7c] next to fade[] in the game (ours XMM3 + [esp+0x58]; its 1.0 constant is
loaded after f*f, ours before), lit/dim/glow slots (the game's lit 0x20, dim 0x30, and the Lerp result / glow
sharing one CVec4 slot at 0x50: a single function-scope `colour` used for both costs 205, a reference alias 223;
lit/dim declaration order and a function-scope glow change nothing); w22d 207 -> 189: the vertex table is read through a `const CVec2 *vp` into
s_boostVerts (`verts[i] = vp[i] * spr->size`): the game's const-first x / size-first y multiply operand order
now matches (indexing `s_boostVerts[i]` gives size-first on both whichever way the product is written, and
the explicit .x/.y forms flip y); tried: struct `st[5]` holding pulse before fade (256: pulse stays in memory
in the game, [esp+0x7c] next to fade, but the rest moves), `const CVec2 *` locals in the poly loop (213),
`unsigned v` (same), none of them give the game's `shl ecx,3` + [ecx+disp] byte-offset form;
esc451: 562 -> 207: both vertex loops are do-whiles with walking pointers
(the game has no n == 0 test and does not unroll the mirror loop), the tint/glow statics are __m128 (the game
multiplies straight from 0x3FCF70/0x3FCF80, no `mov eax,addr`), verts[i] = size * vert (CVec2 operator: int
copy-out), pulse computed after the steering reads, and the harness's Set2DMode (mode=ESI) / Flush2D (opaque
call) stand-ins made faithful in aftertouchicon.standins.cpp. Left: frame 0x1c4 vs 0x1d4 and slots, vertex 0's x
product operand order, the poly index `shl ecx,3` byte offset (ours scales in the SIB), pulse spilled to
[esp+0x7c] next to fade (ours keeps it in XMM3; CONV_EXPOSE(pulse) puts it at the frame bottom: 295))

`verts[i] = vp[i] * spr->size;`
w22d: through a pointer into the table (operand order of the products)

m50x: the order of the LAST uses of [k] in the body (rows, polygon, fade) is the order in which the three pointers step at its end

`CVec2 *uvs = uv[k];`
m50x: as above; uv[k] in the call would be the last use

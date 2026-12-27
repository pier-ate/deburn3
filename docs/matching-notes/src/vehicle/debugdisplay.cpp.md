# Matching notes: src/vehicle/debugdisplay.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#define OWN_g_fxContactCount`
(b6x) config/inobject_keep.txt

Contacts: g_fxContacts (0x00731FC4, the +4 view of g_fxContactTable 0x00731FC0) and g_fxContactCount
(0x00734FA0), both from fx/fxtypes.h (one definition for the final link; esc564/esc566).

`SDebugVert() {}`
(q34x) puts the array into LTCG's block of start-up objects

0x0034F8F0 d3d8ltcg (reg=ECX, data=EDX; d3d8.h). esc230: was declared as SetVSConstant4, a name with no body
outside B3_MVP (a trap in the final link).

## 0x00115FC0 CEntityTable::ResetRacerSlot

FUNCTION: 0x00115fc0 ?ResetRacerSlot@CEntityTable@@
esc560: 2 -> MATCH (permuter --gen mix, dp mutator: `(a && b && c) != 0`; the bool local is the same code). Earlier
sessions tried ~25 address forms of the second loop's state read, all 2: the SIB order there follows the FIRST
loop's condition shape (esc46_sib's branch context), not the address form.
Table on the stack (ret 4), slot index in EAX.

matching (esc560): the test as a bool value (a `bool` local, or `(..) != 0`) gives the second loop's
`[ecx+eax+0x4b2]` (counter as SIB base); the plain `if (a && b && c)` swaps it

## 0x00116310 DrawEntityBoxes

`__declspec(align(16)) CColourF colour;`
escapes (&colour): every store is kept, even g = 0 before the loop (esc21)

A queued vertex's position from a vector (f38r: the two callbacks' vertex stores are this setter, called
after the three in-place 0.0254 lifts; written out field by field in any order they scored 29 / 43).

The callbacks' working copy of a triangle's corners (one aggregate: esc373 / esc425).
(f39e: at file scope. As a local struct of each callback its constructor's symbol carried the callback's whole
decorated name, so ltcgfull's name lookup found two symbols for 0x116520 and scored it "ambiguous".)

## 0x00116520 StreamDebugCallbackLines

WalkMesh callback of the streamed-mesh debug pass (mode = DrawStreamDebug's i14): queues a
triangle in a colour picked from the surface type (mode 3: from its attribute bits) and, like
StreamDebugCallbackTris, flushes past 61 vertices; then draws the triangle's normal as a line.
FUNCTION: 0x00116520 ?StreamDebugCallbackLines@@YA_NPAUSDebugTri@@H@Z
f38r 29 -> MATCH: the vertex positions go through the SetDebugVertPos(SDebugVert &, const CVec4 &) setter
(x, y, z in order) after three plain in-place lifts `a.y += 0.0254f; ..`, count read after the lifts. The
setter's reference parameter is what loads b.x before a.x is stored and flushes the b/c adds early; the
same nine stores written out in the function never did (29-56 in 40+ orders). History:
esc425 88 -> 71: the three copies as one aggregate (`struct STri3 { CVec4 a, b, c; } p;`, the
sibling 0x116A10's esc373 form): the copies now sit at the game's +0x40/+0x50/+0x60. Left: the
game stores V[n].y before a.y's stack write-back and adds b.y/c.y after V[n].z (scheduling); tried
b/c adds moved after the V[n].z store (86, worse).
f10a 71 -> 29: (1) `type` read from surf->flags BEFORE the `flags` local (the surface pointer as a named
local): one more temp ahead of the switch, which shifts the EAX/ECX/EDX rotation of every later temp
(the table index and all the &k leas) onto the game's; (2) the lifted y's as named floats stored to the
vertex first and written back to the copies after (a at once, b/c before V[n+2].y); (3) the line's two
scales as two block-scoped floats (one shared `k` CSEs the second `lea` into `mov eax, edx`).
Left (13 rows): the game adds the b/c lifts right after the V[n].z store and loads a.x (XMM3) after b.x;
tried 30 orders of the nine stores / three write-backs, x,y,z order, bx/cx locals, count read early.
f16a (29, no change): the sibling 0x116A10's game code has the SAME schedule (b.x loaded into XMM0, then the
b/c adds, then a.x into XMM3), so it is not an effect of the copies being read again below: the plain
`a.y += K; b.y += K; c.y += K;` form scores 41 here (adds lazy, write-backs before the vertex stores), and
it stays lazy when the centroid reads tri->v0..v2 instead of the copies. The game's adds are flushed because
a.x needs XMM3 while b.x already sits in XMM0: the open question is what loads b.x (and c.x before the
V[n+1].y store) one statement early.

## 0x00116A10 StreamDebugCallbackTris

FUNCTION: 0x00116a10 (h16v 6 -> 0 with no source change: the driver no longer escapes g_debugVertCount. History: f38u (6, no change): a LiftVec(CVec4 &) inline for the three lifts, an index-taking setter, the constant as a static const float, `a.y = a.y + K` / `K + a.y`, the count through an `int &`, `float k` above the lifts, the count read between the b and c lifts; worse: unsigned n 9, the count read at the function top 12, `if ((g_debugVertCount = n + 3) > 0x3D)` 14, the lift inside the setter 68, lifts in c,b,a / b,c,a order 58; f38r 43 -> 6:the nine vertex stores are the SetDebugVertPos setter (the sibling 0x116520's fix, MATCH there); left: 2 moved rows, the game loads the 0.0254 constant before the count (`movss xmm3,[K]; mov ebx,[count]`), ours the count first; same 6 with the count read before the copies / after the first copy / after the first lift, a `lift` local, `float k` declared first, `g_debugVertCount = n += 3`; worse: a vertex pointer local 35, the count re-read from the global 26-29, `n + 3` twice / a second count local / the tail compare on the global 14; best score 6. History: w60g: the function-wide inline_depth(0) of both callbacks is replaced by the SetColourOutOfLine wrapper (CRGBA::Set stays a call), identical scores (0x116A10 43, 0x116520 29); close: same instruction mix, but the game keeps three CVec4 copies at [esp+0x20..0x40] distinct from the colour temp at [esp+0x10] (frame 0x44, ours 0x34: our a copy takes [esp+0x10], the colour temp's slot, so a/b/c are not live together with col) and hoists 0.0254 into XMM3 for the three y additions with a different store order; tried: separate col local first, col declared before/after a,b,c, col per-use blocks (90, worse), a,b,c in an inner block, a,b,c copy-assign `a = tri->v0` (148, worse), CVec4 p[3] array (worse), local vertex count, hoisted lift constant, forceinline/macro for the random step; suspect: the game's a/b/c copies are live across the colour sets, our allocator frees a's slot early; best score 84; esc373 84 -> 57: the sibling 0x116520's statement order (`y += 0.0254f` in place, stores y,z,x / x,z,y / x,z,y: 67) and the three copies as members of ONE local aggregate (`struct STri3 { CVec4 a, b, c; } p;`): MSVC packs separate CVec4 locals by liveness (col reused a's slot), an aggregate is one unit, so col gets its own slot and the frame is the game's 0x44 (57); a `CVec4 p[3]` array also gives 0x44 but calls the vector constructor iterator (126); col in an inner block: neutral (kept, as the sibling); left: the x87 fmul of the colour scale scheduled before the add/add pair (game after) and the b/c lift adds scheduled later than the game's; esc530 57 -> 43: each colour as two statements `r = (float)rand * scale; colour = r * k` (the 0.41667 fmul now sits after the next random's adds, as the game's); left: the b.y/c.y adds (game: right after V[n].z, before a.x is loaded into XMM3) and the count load after the 0.0254 load; tried esc530: count read after the adds / after a.y, b/c adds after the V[n].z store (worse), the lift as a store expression (worse), a `lift` local (same), other add orders (worse), an unsigned temp for the random (same))
WalkMesh callback of the streamed-mesh debug pass: queues one triangle lifted 0.0254 above the
surface, in a random colour per surface id, and flushes the queue past 61 vertices.

## 0x00116CB0 DrawStreamDebug

==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
address order; .bss in predicted name-hash order (docs/research/bss-order.md).
==== end datadefs ====

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

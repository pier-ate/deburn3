# Matching notes: src/vehicle/hullcollision.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

HAND-ASM: Criterion's SSE point transform (render/trailend's TransformPointsSSE 0x38C00 body) written inline
in CollideHulls: it names locals, which is what puts the function's pointers in an EBP frame.
(w62a: core/matrix.h's TransformPointsInline in its place, plain or through a __forceinline wrapper, scores
CollideHulls 0x10AC20 414 -> 855: the asm has to sit in the function body itself.)

`#include "core/anglebetween.h"`
AngleBetween 0x000FF160 (a header inline, COMDAT; esc229)

## 0x0010AC20 CollideHulls

h9v 257 -> 186: the previous matrices and both row 3s read through `pair` (no pointer locals), `total` counts first and
n1 is a copy of it, the contact centre in hull A's space goes back into `axis` (one slot, [ebp-0x40] in the game).
Left: frame 0x1008 vs 0xff8; the game also stores each hull's first dword to a slot it never reads. A struct copy of
the hull's head keeps the struct in memory (215-299).
i1v 132 -> 115: both plane indices named (nearA, nearB) and hull B's count read in the call; either index alone is worse
(156 / 128). Loading the hulls' first dword into pinned locals changes nothing (the loads are deleted).
i7v 213 -> 48 (425 -> 426 insns, the game's frame): TransformPointsSSE as a COMDAT in the driver (213 -> 115: the caller spills across
it; needs `extern inline` in render_008.cpp for the link), the two unused first dwords read into volatile locals (in this
order), matB formed after the first product, the first world direction in a vector of its own. Left: stack slots only (the
unused pair + planesB, vertsB against planesA, tmpA / tmpB / centre) and one `lea esi` a row early. Tried there without
effect: about 1,700 builds of declaration order, names, scopes, copy-init, operand forms.
m8v (36 unchanged, 40 forms): `tmpB = pair->hullB->planes[nearB]` puts the planesB / vertsB+iA / iB slots right but adds a reload (38);
`matB->row[3]` at both places puts the matB / heads pair right (53); tmpA / tmpB split 62-137, one head variable 116.
FUNCTION: 0x0010ac20 (MATCH, m11v 36 -> 0: a variable with two jobs split (`axis` / `posA`, they share one slot anyway) and tmpB at function
scope, both at once. History: m5v unchanged, 24 forms:declaration order of the hull pointers, vectors and head
words does not move a slot (36), pointer copies for the transform loops 126-213, tmpA in a block 96. i8p 48 -> 36: callees without pins, tmpB in a block of its own; only stack slots differ. 213 with the real TransformPointsSSE in the driver (i5v), the same as in the whole-program link;
the 115 below was measured against a stand-in. Climbed from 213 for 1,800 s: 200 at best, noise edits, not kept; h10v 186 -> 132: the first world direction is named, matrix A has no pointer local; older: h7v 414 -> 257: declaration order of the hull / matrix pointers (vertsA, prevA, planesB, vertsB, matB, matA, planesA, prevB), of the point buffers and of the asm operands (count, dst, matrix), both products through the matrix pointers, tmpA / tmpB in blocks of their own with the plane index not named, `> 0` tests. Left: stack slots and register homes; about 740 climb builds. Older: structure and ops agree (4 asm-named locals, out-of-line CMatrix*, TransformPoint, Normalise, ClipSegmentsToPlanes, 2x TransformPointsSSE, ClipRayToPlanes x2) but our frame is 0xfd8 vs 0xff8, the hull/matrix pointer locals are loaded in a different order and CMatrix products land directly in relA/relB where the game builds a temp at [ebp-0x130] and copies it with 4 movaps; tried: inline_depth(0) (calls CVec4 ctor/operator= out of line, wrong), copy-init vs assign for matrices, raw float buffers for the arrays, asm loops as __forceinline helper (not inlined) vs in-body asm; esc444 487 -> 473: each product through a block-scoped named `CMatrix t = a * b; relA = t;` gives the game's temp + 4-movaps copy (plain `relA = a * b` assignment 488, same with `{}`); but the frame is now 0x1018 (+__chkstk) vs the game's 0xff8: every array sits 0x20 lower, so two more CVec4 locals than the game somewhere in the small-local area (game uses -0x10..-0x1b0); the game also loads both hulls' +0x00 (tris) into a dead slot [ebp-0x2c] (unused `int trisA = hullA->pad00` locals are deleted in ours); w22c: tmpA/tmpB are real in the game (copies at [ebp-0x70]/[ebp-0xa0] before FindClosestPlane, then the plane copy; passing &r1/&r2 and the plane directly gives frame 0xfe8 = 0x10 short, score unchanged 473), so the 0x20 excess is not there; the game's arrays are edges -0xff0, clipped -0x870, xvA -0x470, xvB -0x310, ours sit 0x20 lower)
w49c: 473 -> 414: the hull pointers are no longer locals (`pair->hullA->numPlanes` at each use; the game keeps only
the planes/verts pointers in slots, loads verts before planes for hull A: 427 insns vs 426). Left: frame 0x1018 vs
0xff8 = 3 compiler temps (row 3 of A, row 3 of B, prevB: ours -0x94/-0x64/-0x44) sit in the vector area where the
game has one (-0x74) and keeps the other two in its scalar area (-0x2c, -0x30; the dead pad00 stores share -0x2c).
Tried: named `CVec4 *posA = &matA->row[3]` locals (422, same frame).
w59b (414 unchanged): the large arrays sit 0x20 lower in ours (edges -0x1010 vs the game's -0xff0, xvA -0x490 vs -0x470, xvB
-0x330 vs -0x310, clipped -0x890 vs -0x870); the game's small area holds the pointers hullA/hullB tris/planes/verts
(-0x2c dead pad00 shared with the later row pointers, -0x18/-0xc/-0x1c/-0x14), and its row-3 pointer temps
pair+0x160 -> [ebp-4], pair+0x150 -> [ebp-0x2c] (shared slot), pair+0x60 -> [ebp-0x74] (the only one in the vector
area), where ours has -0x44/-0x64/-0x94 all three. Not tried again: named row pointers (422, w49c).
Hull-vs-hull contact search: clips each hull's silhouette edges against the other's planes, then picks
the closest planes of both hulls and moves the matrices' translation rows apart by the penetration.
The two point-transform loops are Criterion's inline-asm TransformPointsSSE expanded in place.

## 0x0010B400 HullPointsBounds

FUNCTION: 0x0010b400
i8p: outputs first, no pins. CONV_STACK(centre) made BuildContactManifold's vectors escape (0x10B500 112 -> 6).

esc468: the game calls CVec4::operator*= (0x115C0) out of line for the last scale of 0x10B500 only; the helper
is compiled with inline_depth(0) so its own call stays a call while the helper itself inlines.

## 0x0010B500 BuildContactManifold

FUNCTION: 0x0010b500
i8p 114 -> MATCH: the face word in a one-member struct (97), the push direction apart from the ray (`dir`, `d2`), HullPointsBounds
without pins and with its outputs first (6), ClipPolyToPlanes (src, dst, ..) (4), the bounds named cmin / cmax (0).
Older notes: (114; h10v 119 -> 114: `used` cleared between the sums; older: h7v 417 -> 125: the plane list is an array of 4 (0x20 bytes: a large object, which gives the game's frame 0x3e8), hull A's planes read once before the scratch stores, no count local, one d2 for the ray and the push direction, most vectors declared at function level. Left: stack slots only (one lea pair and two moved rows apart). Older: esc463 874 -> 456: rewritten from the game's disassembly as its vector code (TransformPointsInline with literal 3, matrix.h asm TransformDirection/TransformPoint, operator- asm, Vec4Min/Vec4Max asm, operator+=/*= by value, a count-1 TransformDirectionsInline for the fixed axis, `unsigned n > 0` = jbe, `!(LengthSq < K)` = ja, `d2 = TransformDirection(..)` assigned, info kept in a local and stored at the end, used==0 sharing the count<=0 tail) and the real ClipPolyToPlanes/ClipPolyPlane bodies linked (harness hullcollision.clip.cpp; the stand-in had src in ECX); left: frame 0x3c8 vs 0x3e8 (the game gives each inlined asm result its own slot: TD r -0x190, neg r -0x180, min r -0x160, max r -0x100), ours hoists `list.planes = planesA` out of the loop (the game stores it from [ebp-0x104] every iteration; list at function scope: same), the last `sumPush *= len*0.5f` is inlined in ours, a call to 0x115C0 in the game (tsweep: T56 best, 40/48/64/80 all worse); behaviour of the old draft checked: same; best score 456; esc468 456 -> 439: the last scale goes through ScaleOutOfLine, a forceinline helper compiled under inline_depth(0), so operator*= is called (0x115C0, eax = return slot, ecx = sumPush) as the game; tried: `d2.v = TD(..).v` (439, frame 0x3b8 either way: ours now 0x30 SMALLER than the game's 0x3e8, the game keeps TD's temp -0xF0 apart from d2 -0x100), aggregate-initialised list (439, planes still hoisted))
w18a: re-examined at 439 (478 insns vs the game's 482), no change kept: the rows left are the 0x30 frame gap
(-0x3e8 vs -0x3b8) and the per-iteration `list.planes` store; the frame temporaries' slot numbers all shift with it.
w49c: 439 -> 423: `list.planes = pair->hullA->planes;` per face (a hoisted `planesA` local made ours store the
planes once before the loop; the game stores both list fields every face, from a spilled [ebp-0x104] copy of the
planes pointer, and places `list` at -0x1e0 right above `clipped`; ours puts it at -0xfc). Left: frame 0x3b8 vs
0x3e8 and every slot after it. `T x; x = TransformDirection()` / `away = -normal` (declare, then assign): no change.
w59b: 423 -> 417: `list` as `__declspec(align(16)) CPlaneList` (frame 0x3b8 -> 0x3c8, corners at -0x1c0 as the game). The
game's list sits in the large-object area at -0x1e0 between `clipped` (-0x3e0) and corners (-0x1c0), a 0x20-byte slot;
ours keeps the 8-byte struct in the small area (-0x110). A 32-byte padded struct (`CPlaneList` + a CVec4 member) puts it
there (frame 0x3d8) but scores 422: the game's remaining 0x10 is one more vector slot in the small area (it has
-0x100/-0xf0/-0xe0/-0xd0/-0xc0 where ours has -0xf0/-0xe0/-0xd0/-0xb0). Not found: what makes the game's list a large object.
Builds the contact manifold of a pair: walks the faces of hull B, clips each against hull A's planes and sums the
clipped centres, face normals and penetration depths into the contact point, normal and push vector.
pair and scratch on the stack, caller-pop; the frame is realigned by hand (ebx holds the entry esp).

## 0x0010C0D0 ClipSegmentsToPlanes

FUNCTION: 0x0010c0d0
(esc244: matches once its callee ClipSegmentsByPlane takes plane=ECX/count=EDX; ddc's while loop and out[kept].)
Clips the segment list `src` (count vertices) against the planes in turn, then copies the surviving
vertices to `out`, dropping any within 1e-7 of one already kept. Returns how many were kept.
src in EAX, count in EDX; out, planes and numPlanes on the stack (caller-pop).

## 0x0010C220 ClipSegmentsByPlane

FUNCTION: 0x0010c220
(esc244, ddc body: CONV_STACK_ASM on dst/src instead of CONV_STACK, an indexed i += 2 loop and dst[n++] stores;
that gives the game's plane=ECX, count=EDX. Earlier: CONV_STACK homed plane in EAX, 160 in five decl orders.)

==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
address order; .bss in predicted name-hash order (docs/research/bss-order.md).

`CVec4 g_contactScratch[0x139];`
0x005A62D0 (q34x: a CManifoldWork, 0x1390 bytes up to the next object; it was one vector, and the manifold wrote over 5 KB behind it)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

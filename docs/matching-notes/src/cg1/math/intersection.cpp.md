# Matching notes: src/cg1/math/intersection.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001AF980 CCollMesh::Query

FUNCTION: 0x001af980 ?Query@CCollMesh@@QAEHPBXPAX@Z (t3x 15 -> 0: SlabClip a plain function, RecipExtent 0x162350 the inline copy; history: m9v unchanged, 14 forms: volatile dead copies per axis in ClipAxis 74-126. m5v unchanged, 14 forms: volatile reads of single
ClipAxis operands and box references 15, the box values in locals 63-71, tMax before tMin 43. h15a 50 -> 15: `result |= call` in each arm instead of
one `int r` (the slots of result / tMin / from / dir are then the game's), the early exits leave a `do { } while (0)` by `break` (the
game's `mov eax,esi`; `return result` 23, goto 44), the leaf casts take (seg, mesh, out), as CastSegmentMesh 0x1B26F0 does (the game
adds up the mesh address before it pushes seg), `to` read into a local in ClipAxis. Left: the order of the three copies in the first
two ClipAxis blocks (~500 climbed forms of the helper). h9a 90 -> 50: the axis is read as `nodes[n].child[0].axis` from an
int index BEFORE the node pointer is taken, which gives the nodes their EBX home and lets `start` = from[ax] be a named float
(XMM3); the stack's first entry is filled through `e`, then `e++`. Left: the slots of the clip copies and of from / dir
(~430 climbed forms of the front, 100 parameter orders of ClipAxis: 49 at best). h8a 261 -> 90, frame 0x358 = the game's: `to` by value
as a one-float struct and from / hi / lo as float params of an inlined ClipAxis (the game's three int copies per axis);
one condition with one `return result` for the three axes; the axis scaled once to a byte offset (`shl ecx,2`); `from` copied before
the subtraction; the pushed entry's times assigned memory to memory (`e->tA = e[-1].tA`) after its child. Left: the order
of the three copies and the stack slots of the front locals (they follow the reference counts), from[ax] kept in XMM3
(a named float loses the EBX home of the nodes: 146). Older: w51i 302 -> 261: the leaf index is read ONCE into an `unsigned short leaf` before the m_quant branch (the game: `mov ax, word [eax+4]` before the `je`, `movzx eax, ax` in each arm); with it the by-value ClipAxisX wrapper reaches the game's frame 0x358 and the back half's slots (+0xd9..) but scores 282 (`to` still straight from seg), so the direct SlabClip calls stay; `float f = from[ax]` 265 (the game's `shl ecx,2` pre-shifted index for dir/from/invDir is still missing: `unsigned ax` the same); older notes: the kd walk (pop, node descent, split push, leaf dispatch, result |=) is in the game's shape, but (before esc134 matched SlabClip 0x1B0330: 319 -> 304, re-check) the SlabClip callee had tMax/tMin in EAX/ECX (game ECX/EDX), so the three clip call sites, the frame (0x348 vs 0x358) and every slot differ; the game also keeps `result` in ESI for the early returns and passes lo/hi through int moves; tried: nothing beyond the first build (callee convention blocks it; fix SlabClip first); esc436 (304, SlabClip conv SAME now): the game stores seg->to.c, box.a.c and box.b.c to three stack slots with int moves before each SlabClip call and loads XMM0 (p1) from the copy (from.c straight into XMM3), slots shuffled between axis 1 and axes 2/3; block-scoped float locals to/lo/hi per axis give the game's frame 0x358 but score 310 (lo/hi copied, `to` still loaded straight from seg); an inline ClipAxis(float *, float *, float to, const float &from / float from, float lo, float hi) wrapper 311/313; `float f = from[ax]` in the walk 312 (the game loads from[ax] once into XMM3 and indexes with a pre-shifted `shl ecx,2`); w49k (302, unchanged): a `__forceinline` by-value wrapper `ClipAxisX(tMin, tMax, to, from, lo, hi)` (any parameter order; `const float &` params; a LdF(const float &) float-returning helper on to/lo/hi) reproduces the game's lo/hi copies (`mov [slot],reg` + push from the register), the frame 0x358 and 218 insns (game 222), but `to` still loads straight from seg (`movss xmm0,[ebx+0x10]`): the game loads it as an int, stores it to a slot and reloads XMM0 from the slot like lo/hi, while `from` goes straight to XMM3; the three slots (P+0x10/0x18/0x1c) are shared between the axes; every variant scored 322-324 (worse), reverted; CShotTree::Cast 0x1AFC90 has the same three-call shape))
Casts the segment against the kd-tree, visiting the cells it crosses in order, and keeps the nearest hit
in out (out->t starts at 1). Returns whether any leaf mesh was hit.

## 0x001AFC90 CShotTree::Cast

FUNCTION: 0x001afc90 ?Cast@CShotTree@@QAEXPBUCVec4@@P6A_NPAUCShotPick@@PAM@Z2@Z (t3x 10 -> 0, as 0x1AF980; history: m16v: 10 parameter orders of SlabClip change nothing here or in 0x1AF980; m9v unchanged, 22 forms: blocks, declarations, equal arms and a box reference 10, `end` as a reference 12, `to` in equal arms 40-102. m6v unchanged, 24 forms: own locals, by-value structs, references and equal arms for one box value of the
first or third ClipAxis 10-148. h15a 30 -> 10: CastSegmentFloatMesh takes (seg, mesh, cb, user) like
CastSegmentMesh (30 -> 12), `to` read into a local in ClipAxis (12 -> 10). h9a 68 -> 30: the changes of Query
0x1AF980 above; left: the copy order of the first and third ClipAxis. h8a 220 -> 68: the changes of Query 0x1AF980
above, frame 0x358. Left: `from` and `dir` in each other's slot and from[ax] kept in XMM3: a named float for it gives both
but then the nodes lose EBX (72-101 over ~1000 generated forms). Older: w51i 274 -> 220: `unsigned short leaf = e->child->index` read once before the m_quant branch, as in Query)
Walk logic copied from CCollMesh::Query (same kd-tree shape). First build only: frame 0x348 vs 0x358, the
three SlabClip calls pass their args differently (game: stack copies + SlabClip's EAX/ECX/EDX convention,
which the NONMATCHING SlabClip 0x1B0330 callee blocks), XMM constants hoisted differently (game xmm4 = eps
loaded after RecipExtent, ours xmm5/xmm6). tried: nothing beyond the first build (callee blocks it).
esc429 (284): SlabClip's convention is SAME now (esc134), so the callee no longer blocks; the game copies
seg->to and the two box values of each axis into four stack floats with int moves (frame 0x10 bigger) and
loads XMM0 from the copy, seg->from straight into XMM3; float locals sTo/sFrom/hi/lo reassigned per axis
scored 289 (reverted).
The callback twin of CCollMesh::Query: walks the kd-tree along the segment (clipped to the tree's box first)
and hands every leaf mesh the segment crosses to CastSegmentMesh / CastSegmentFloatMesh with cb and the
caller's `range` as the user pointer (this=EDI, seg/cb/range on the stack, ret 0xC).

## 0x001AFF70 WalkMesh

FUNCTION: 0x001aff70 (MATCH w26d 328 -> 0: no goto: `for (;;)` with the leaf (`first = child->index; n = 1`) and walk-all (`n = right->index - first + 1`) arms each `break`ing to ONE walk loop; first/n are `unsigned short` (the game keeps them in ax/cx), the loop copies them (`unsigned short leafNo = first; int count = n`: `mov edi,eax`, count spilled) and calls with the leaf address written in each arm; the guard is `if (n <= 0) continue` (jbe; `== 0` gives je); `unsigned char ax` (byte load, movzx at use); `a >= b` for the split tests (comiss a,b / jb); `e = stack + 1` after `stack[0].mask` (frees ESI for a flag))
Calls cb for every triangle of every leaf mesh of the kd-tree that the sphere (xyz centre, w radius)
can touch. The flags word of a stack entry tells which sides of the sphere's box are still undecided;
with none left, the whole leaf range below an inner node is walked without testing the splits.

## 0x001B0330 __declspec

FUNCTION: 0x001b0330 ?SlabClip@@YG_NPAM0MMMM@Z
esc134: declared (tMin, tMax) and the result held in `bool hit = <test>; if (hit) {...} return hit;`: the
live result keeps EAX out of the parameter set (tMax=ECX, tMin=EDX as in the game) and sets AL before the stores.
t3x: not `inline`: its callers know that it keeps EDX (the place of the box copies in 0x1AF980 / 0x1AFC90).

## 0x001B09C0 ClipPolyAxis

FUNCTION: 0x001b09c0
Clips a polygon against the slab lo..hi on one axis (Sutherland-Hodgman); returns the output vertex count.
(esc245, ddc's form: dst indexed by the count instead of walked, the count declared before lastCoord.)

## 0x001B0C80 ClipPolyPlane

FUNCTION: 0x001b0c80
(f42b 51 -> MATCH: the loop is indexed, `cur = src[i]` and `dst[count++] = ..`, not walked by explicit pointers:
the game's walk registers are the compiler's own strength-reduced induction variables, set up in the loop
preheader AFTER the `n - 1 > 0` guard (`mov edx,[ebp+0xc]` behind the jle), which an explicit `out = dst` /
`s = src` before the loop can never give (51 -> 6); then the carry statements in the game's order inPrev, dPrev,
prev (6 -> 0). History: esc394 123 -> 51: the tail reads src[i] with the loop's own i (the game falls into it with i = 0 from `xor edx,edx` when n <= 1 and reloads n-1 from [esp+0x2c] otherwise), written out with dst[count++] instead of a second ClipEdge; inside/outside as `(d > w) ? 0 : 1` (the game's fallthrough is the 0 arm); src walked by an explicit `s++` pointer (76 -> 51); left: the walk pointer and inLast swap slots ([esp+0x10]/[esp+0x14]), ours spills the walk pointer before the jle and reloads it at the loop top (the game keeps EDI in the loop and spills at the bottom), i-exit EDI vs the game's EDX; tried esc394: inLast declared before dLast (76), s declared before out (81); earlier: plain loop with dst[count++], ClipEdge returning count, pl copy of plane, cur declared outside the loop, pointer walking loop, tail with dst[count++])

## 0x001B0FE0 __declspec

FUNCTION: 0x001b0fe0
esc516: `extern inline` (COMDAT): callers spill across it (2 of 3 sites); neutral in the harness.

esc678: vec4.h's LengthSq as a TU-local __forceinline copy. The game expands all three uses in
TriangleBoxTest; with the header `inline` the whole-program link called the out-of-line copy 0x38BC0 for one
of them (the harness expanded all three).

## 0x001B1050 TriangleBoxTest

`CONV_STACK(c);`
no pin on out: it made the callers' normal escape (h4e: 0x1073E0)

HAND-ASM: the same a + (b - a) * t as core/vec4.h's Lerp, with the reference parameters named directly in
the asm (as hud/stylisedtext2d.cpp's LerpDirect). esc379: CastSegmentMesh reads `a` (seg->from, offset 0) from
seg's own parameter slot ([ebp+8]) and spills only b's address; vec4.h's pointer-local Lerp spills both,
one more dword slot that pushed the aligned frame from 0xe4 to 0xf4.

## 0x001B1370 CastSegmentFloatMeshNearest

FUNCTION: 0x001b1370
f13c MATCH (190 -> 0, harness). The "slot layout" was block scope: the triangle vectors are declared where
they are used (tri0-2 in the loop body, q0-2 in the quad `if`, na/nb/nc in EACH normal arm), so VC packs the
three sets on the same slots and every scalar sits below the vectors (190 -> 163 with the normal arms written
out, each with its own TriangleNormal call, as the game's `lea; push` of &nc inside each arm shows; -> 38
with the block scopes). Then statement order: bestT / bestIndices initialised before the mesh reads,
`bestV = v` last in both hit blocks, the out stores as indices, verts, triIndex, v (0x1B24A0's order).
History (esc379, esc424): LerpDirect, declaration orders at function scope, memcpy for out->point.
Casts the segment against every triangle of a float-vertex mesh (a quad's second triangle is p2 p1 p3) and
keeps the nearest hit closer than the best so far: out receives the point, the normal, t/u/v, the index
record, whether it is the second triangle and the vertex array. mesh=ECX, seg and out on the stack.

esc484: CastSegmentFloatMesh expands TriangleNormal (and its Normalise) in both arms (0x1B19B2, 0x1B1C6A: no
call to 0x1B0FE0 or 0x11640), while the out-of-line copy calls Normalise: a local forceinline copy.

CVec4::Normalise 0x11640 written out (esc678: as `n.Normalise()` the whole-program link called the
out-of-line copy here; the harness expanded it).

`__m128 inv = _mm_div_ss(NormaliseOne(), len);`
q27x

## 0x001B1780 CastSegmentFloatMesh

FUNCTION: 0x001b1780
esc484 459 -> MATCH: TriangleNormal expanded through TriangleNormalInline (the frame/slot "layout problem" of
esc379 was the missing inline code), then stride declared after verts (slots [esp+0x1c]/[esp+0x20]).
Casts the segment against a float-vertex mesh, calling cb for every triangle hit (CShotTree_Cast's leaf walk).

## 0x001B1F90 SphereBoxClass

FUNCTION: 0x001b1f90
h1g MATCH (108 -> 0): the two factors of each square are read into small CVec4 arrays before the asm helpers.
VC does not copy-propagate through array elements, so the game's four register copies (XMM2-5) stay; named copies
are propagated away (108) and squares of the locals reload them from the stack (139-163). Then `sum += q1 * q0 *
step` (second element first: 15 -> 6) and the last test as `distSq < w * w` instead of `r * r > distSq` with a
named r (6 -> 0).
Sphere (xyz centre, w radius) against a box: 0 when they don't touch, 2 when the sphere lies fully inside,
1 otherwise. (sphere=EAX, box=ECX; the only caller is CEnvSlot::Update 0x17C170.) The box distance is
the squared per-axis overshoot, built with the 0/1 step trick (|x| * FLT_MAX clamped to 1) of the inline asm helpers.

The game calls the out-of-line CVec4::Dot (0x13C60) for the last product only; the other three
dot products are expanded inline. esc548: only the forwarding wrapper of the last product sits under
inline_depth(0); the function uses CVec4::Dot and Vec4Cross (core/vec4.h) normally.

## 0x001B2230 IntersectSegmentTriangle

FUNCTION: 0x001b2230
esc548 34 -> MATCH: the function-wide inline_depth(0) (with SEG_DOT/SEG_CROSS macros written out by hand) is
replaced by a forwarding wrapper of the last, out-of-line Dot; CVec4::Dot / Vec4Cross / Vec4Sub are used normally
(34 -> 9), and e1 is computed before e2 (9 -> 0). Earlier tries under depth 0 (best 34): e1 before the d/cross,
v1/a2 load order, inline v1->v/v2->v operands, lo/hi order, eps local, split compares.
Moller-Trumbore: the segment seg[0]..seg[1] against the triangle v0 v1 v2; *t, *u, *v are the
fractions along the segment and the barycentric coordinates. seg=EAX, v0=ECX, the rest on the stack.

## 0x001B24A0 CastSegmentMeshNearest

FUNCTION: 0x001b24a0 (MATCH m6v 46 -> 0: verts, then the stride in a local, both in front of everything else (46 -> 20: loads, stores and
slots right), and the step to the next quad through a local used as `n ? n : n`, which takes that load out of the EAX/ECX/EDX rotation.
Older notes: h15a: parameters (seg, mesh, out), same code; 1080 more climbed declaration orders 46; h7a 82 -> 46: end / t / u / v / second / bestT declared after the vectors, tail stores t, indices, verts, triIndex, u, v; left: the game loads m_verts first and stores it at once (verts declared first 84) and the EAX/ECX/EDX rotation behind it, 2158 climbed forms; h1g (82 unchanged, about 155 forms): verts / count / end order, 0x1B1370's order, vectors declared first, a for loop, block-scoped tri[], CONV_EXPOSE on second / bestIndices / bestSecond / verts / bestT / bestU / bestV and pairs (82-98), AssignRef on every subset of up to 3 initial stores, extra reads of verts; left: verts in slot 0x34 (game 0x30), m_verts loaded first and out->t after the zero stores, and the EAX/ECX/EDX rotation behind it; f11c 94 -> 82: the game stores bestV last in the update block (after bestIndices / bestSecond) and out->verts before out->triIndex with out->v last in the tail; written in that order the bestV slot is the game's 0x3c and both store runs agree. Left: verts' slot (game 0x30 below bestU 0x34, ours 0x34 above bestU 0x30: by w6a the game's verts has one more reference or an earlier last use), the prologue (the game loads m_verts first and out->t after the zero stores; verts / end / count+stride declaration orders: 84) and the EAX/ECX/EDX rotation of the IntersectSegmentTriangle pushes that follows from it; `out->verts = mesh->m_verts` up front: 144; verts first in the tail: 83-87. esc537: `end` declared after bestT (the game computes end after the zero stores and the out->t load) builds the same (94); esc386: ours loads out->t (seg+0x50 slot) above the pushes, the game after the zero stores; tried (esc386): verts declared first / after bestV (96), t/u/v declared before bestU/bestV (94), bestT initialised just before the loop (94), verts first + bestT late (96). esc379 105 -> 94 with LerpDirect; memcpy for out->point no change. Older note: instruction stream and vertex slots match; only the scalar spill-slot layout differs (game: second 0x18, bestT 0x1c, v 0x20, u 0x24, bestIdx 0x28, bestSecond 0x2c, verts 0x30, bestU 0x34, t 0x38, bestV 0x3c) plus resulting store/load order and the prologue schedule; tried: separate a/b/c locals vs arrays, stride local vs mesh->m_dimA re-read, bestT init order)
Casts the segment against every triangle of a quantised mesh and keeps the nearest hit closer than
out->t (the caller's initial limit): out receives the point, the normal, t/u/v, the triangle's index
record, whether it is the quad's second triangle and the vertex array. mesh=EAX, seg and out on the stack.

## 0x001B26F0 CastSegmentMesh

FUNCTION: 0x001b26f0
esc379: Lerp with the operands named in the asm (LerpDirect: frame 0xe4, a read from seg's slot) and the point
copied into the hit block with memcpy (the game's four dword moves). esc530 55 -> MATCH: the memcpy right after
the Lerp (before the cross product: the dword loads interleave with it), the two edges as named locals, and
`hit` declared above p (the game zeroes ECX before the stride/end spills).
Casts the segment against every triangle of a quantised mesh (a quad's second triangle is p2 p1 p3,
reusing the vertices of the first); calls cb for every hit with the hit point and the unit normal.

## 0x001B2A90 ClipPolyToPlanes

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

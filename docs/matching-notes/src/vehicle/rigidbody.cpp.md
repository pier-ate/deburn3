# Matching notes: src/vehicle/rigidbody.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

(dp1) The row's five vectors: the header's three axes and these two. (matrixaxes.h leaves no vectors in this file of the game, but the .bss order of
the constants behind it counts its eight numbers: open.)

## 0x001066A0 CPlayerCar::VelocityAt

FUNCTION: 0x001066a0
esc516: `extern inline` (esc514's COMDAT form): callers spill XMM values across it (0x1125A3 / 0x1125B0; 6 of 28
sites spill). Harness stand-ins are `extern inline __declspec(noinline)` to match.

## 0x00106720 Func_106720

FUNCTION: 0x00106720
w14d: `extern inline` (esc514's COMDAT form): the game's caller 0x1073E0 keeps nothing in XMM across the call (it reloads
`v` from its slot) while with a plain body ours held v in XMM6 across Func_106720 / ApplyForce: 0x1073E0 124 -> 74, 0x109EA0 146 -> 139.
Collision impulse along normal at `point` for a closing velocity `vel`: out = normal * |-(e + 1) (n.vel) /
(1/m + n.((I^-1 (r x n)) x r))|, r = point - position (car=EAX, normal=ECX, the rest on the stack, ret 0x10).

## 0x00106D00 CVtCar::Func_106D00

`((CVehicleBaseView *)this)->CVehicleBaseView::Func_109560(dt);`
the base's slot 0 (esc681)

## 0x001072A0 CVtCar::Func_1072A0

`((CVehicleBaseView *)this)->CVehicleBaseView::Func_109EA0();`
the base's slot 4 (esc681)

## 0x001073E0 Func_1073E0

FUNCTION: 0x001073e0
h4e: 72 -> MATCH. What did it: TriangleBoxTest 0x1B1050 declared (box, c, b, a, out) (7 -> 0), no CONV_STACK(out) in the harness copy of TriangleBoxTest (the pin made n escape: 43), touch as its own vector (9), the
two sums and hits cleared before the car's fields (the game's `xor edx,edx` before the byte store).
Superseded notes: h3e, 16 more forms: imp declared next to v, a depth / off / base local, n through a
pointer, touch and depth as inline helpers 72, both h1e swaps together 77, no list local 163; h1e, 21 forms, no real move: `n.Dot(Vec4Sub(..))` operand swap 70, `touch = n * k;
touch += pos; sumP += touch` 69 (both only shift the same rows); scope / order of imp and v, addend order (84), v by
constructor (113), n at function top (99), `off` before (112). Left: n in XMM1 and the imp / v slots 0x70 / 0x60. w14d 124 -> 72: Func_106720 as a COMDAT (`extern inline`, ours kept v in XMM6 across it; 74) and `m_198 = 0` before `m_hit = false` (the byte store takes dl; 72); left: the game keeps the hit-arm normal in XMM1 (ours XMM2, then reloads it after the dot product's shuffle temporaries), TriangleBoxTest's `push eax` after the register leas, frame slots (game: v = sumP/-up slot 0x60, imp = n slot 0x70; ours imp 0x60, v and the VelocityAt return temp 0x70); tried: off/depth locals (72), sumP before sumN (101); esc225: the TriangleBoxTest stand-in now has the game's b=ECX/a=EDX/box=EDI convention (was EAX/EDX/ESI) and the car is in EBX, list in ESI like the game (287 -> 235); a row-3 reference for the position copy (`add eax,0x30`) 229; left: the game keeps list->count in ECX for both the early return and the loop guard (ours re-reads it) with the entry zero in EDX for the byte stores, the triangle walk by a byte offset at [esp+0x1C] and XMM numbering in the hit arm; tried before: separate zero stores, list reload placement, loop condition through car->m_contacts, per-use list->tris[i] expressions vs a triangle pointer, CONV_STACK; esc225: do-while under a count guard (333); best score 229)
Sphere-vs-contact-triangle response: accumulates the touching triangles, then pushes the car out
and applies the impulse along the averaged normal.

## 0x00107E90 Func_107E90

FUNCTION: 0x00107e90
Projects an oriented box onto `axis` and returns the covered interval [*outMin, *outMax].
n4x: the box is read through the parameter itself. With a local copy of it (`const CBoxView *view = (const CBoxView *)box;`) VC takes
the pointer as handed on, and every call of 0x107FD0 then counts as a write of both boxes in 0x1084E0 (56 there, 0 like this).

## 0x00108080 Func_108080

The pool's -0.001f, read through an incomplete array (esc240; esc245): as a literal LTCG hoists -2 and
2.0 and reloads -0.001 per axis (score 69); 2.0f and 0.001f through arrays too are worse (88).

## 0x00108240 Func_108240

0x0040A5B0: the unit axes box C takes (read with movaps at 0x1085F8..) are kXAxis, kYAxis and kZAxis of core/consts/worldaxes.h (dp1; the file has no others).

## 0x001084E0 Func_1084E0

n4x (56 -> MATCH, 7 builds): the cause was in 0x107E90 (see there): with its copy of the box pointer every test call counted as a write of both
boxes. Now their fields stay values over the 15 calls, as in the game (axes 0-3 in XMM5/6/7/4, `subps xmm0,[B.centre]` at 0x108B88), and
the set-up and the tests are plain. The x product goes into the sum as a value: `a->row[0] * p.x` there gives rows 0 and 2 each other's register (11).
esc486: the 15 tests are written out (15 call sites); from the 6th axis on VC's inline budget is used up, in the game too.
FUNCTION: 0x001084e0 ?Func_1084E0@@
Separating-axis test of box B (corners b, placed by matrix a) against box C (corners c, identity axes): the
three face axes of each (in the order 0, 2, 1) and the nine edge cross products (0x107FD0 per axis, any gap
returns false). With pt given, the axis of least overlap (per unit length) is the contact normal, pointing
from C to B; the contact point is C's deepest corner (a B face), B's deepest corner (a C face) or the closest
point of the two edges, and *depth gets the overlap.

esc486: past this point the game calls CVec4::operator= 0x116A0 (and *=, unary -, Dot) out of line:
the compiler's inline budget for this body is used up (ours runs out at the same place). Each arm
has its own result stores and return (0x108C69, 0x108CFF, 0x108EEF).

esc225: the box test is called through a forceinline wrapper with no aligned object (esc44): called
straight from this aligned body (the prod copy) it got two register params (R11), the game has three.
The wrapper needs depth 1 to inline; the transforms and the matrix product stay out of line at depth 1.

## 0x00108EF0 Func_108EF0

FUNCTION: 0x00108ef0
esc225: MATCH once 0x1084E0 got its three register params (SatTest wrapper above) and its declaration
order (a, b, c) (game sets up ECX=c, EDX=b, EAX=a: R9).

## 0x00108F90 __declspec

FUNCTION: 0x00108f90 Mat3Transpose
esc280: an out-of-line copy of an inline helper (COMDAT) like Mat3Mul: the game's callers re-lea the
argument after the call (0x109210) although the body keeps EAX; as a plain function LTCG reused EAX.

## 0x00109040 __declspec

FUNCTION: 0x00109040 Mat3Mul
b stays on the stack in the game (result slot EAX, a EDX): CONV_STACK_ASM(b) pins it.
esc225: an out-of-line copy of an inline helper (COMDAT): the game's callers keep no XMM value across
the call (0x109270 reloads its 0.0f/1.0f after it) although the body leaves XMM7 free; as a plain
function LTCG let the callers keep XMM7 live (0x109270 73 -> 19, 0x10A490 365 -> 339; R8/esc174).

`memcpy(out, &result, sizeof(CMat3));`
esc368: out-pointer form; the game copies the local out with rep movsd

One row of a 3x3 matrix from its components (f2c: the diagonal set-up of 0x109190 is three of these; the
stores through the row reference keep the m_basis load below them and the plain `this`-relative operands).

## 0x00109190 CVehicle::Func_109190

FUNCTION: 0x00109190 (f2c 2 -> MATCH: the diagonal rows written by three SetRow3(CVec4 &, x, y, z) calls
instead of nine member stores / the permuter's pointer copies; history of the earlier forms: w20a: already in the shape of its twin 0x121EB0 (lookalike 0.973); the one real difference is that the twin's m_local sits at +0 so it has no `lea edi,[esi+0x10]`: here the CSE'd edi base takes the row[2].x/.y zeros ([edi+0x20/0x24], game [esi+0x30/0x34]); nothing new tried in w20a beyond esc566's list; esc566 6 -> 2 (permuter): row[1].y = b written after the row[1].z zero hoists
`lea edi,[esi+0x10]` above the b store as in the game; left: the row[2].x/.y zeros use [edi+0x20/0x24] (game
[esi+0x30/0x34]); esc566 tried: those stores through v-> / a CMat3 &L / a CMat3 *L used only for Mat3Mul / one
through c0 (lea no longer hoisted: 15-24), an always-true `c0 && v` guard (25), an int index local (2), a
CVehicleTensor::SetTensor member with 0x121EB0's body (29); 2 more permuter runs (600 s each) stay at 2;
older: esc368 10 -> 6: Mat3Mul is an out-pointer API, one named t for both products read back through the returned pointer = the game's shared result slot and frame; left: `lea edi,[esi+0x10]` (Mat3Mul's a) scheduled before the b store (+0x24) in the game, after it here; esc368 tried: 0x121EB0's matching c0/c1/row2 copies over the CVehicleTensor pointer (8), over m_local.row (37: everything through edi), b via a CVec4* row pointer (4 but the following stores use edi), b through tmp8 (9), a CMat3 *loc for b and the Mat3Mul argument (6/8); esc280: 14 -> 10 by making Mat3Transpose a COMDAT (inline noinline: the re-lea after it now matches); left: the game shares one hidden result slot (esp+0x70) for both Mat3Mul calls (ours: a second 0x30 slot, frame 0xc8 vs 0x98) and stores b (+0x24) after `lea edi`; named t/t2 locals share the slot but are read from the stack, not [eax] (39); one reused t (33); nested call (10); static inline Mat3MulTo helper (18); plain/ref store forms (28-41); esc179:not a RandPointInRange site (the blockscan cluster is a shape match; this block is the Mat3Mul call after Mat3Transpose); tried Mat3Transpose returning CMat3* (the game's callee never touches EAX, yet both callers re-lea: no change, 31), named result temp t (54), CMat3 *w = &m_world (39), CMat3 *prt (31); the b store (+0x24) is scheduled after the c store instead of before the +0x30/+0x34 zeros, the original re-leas the rt address after the Mat3Transpose call (real callee keeps EAX) and shares one Mat3Mul result slot (0x74) for both products; same sibling as 0x121EB0; the m_basis load is hoisted above the diagonal stores (game: after); the Mat3Mul call set-up differs because our 0x109040 takes b=ECX/slot pushed where the game has slot=EAX, a=EDX, b pushed; tried: memory-order stores, zeros-first, b-first, construct order, row reference, forceinline SetDiag(CMat3&), CMat3* / float* store pointer, copy-construct r/rt, per-row basis copy; hk5_02 also tried: rt = *basis directly (55-86), Mat3Mul result temp t (49), rt/r declared rt-first (31), CMat3 *pt = &rt (31), CMat3 *pw = &m_world (39); the audit's return-slot read (game re-leas rt after Mat3Transpose) did not reproduce; suspect: Mat3Mul's declaration (maybe a CMat3 member taking b) or Mat3Transpose's clobber model fixes the call set-up; best score 31)

## 0x00109270 Func_109270

FUNCTION: 0x00109270
esc631 7 -> MATCH: m_1e0/m_1d0 written as `.v = zero4.v` (a CVec4::operator= store pins the epilogue pops below it).
History: esc626 14 -> 7: m_150 back in source order and m_20c/m_208 through `char *` / `int *` slots after it (esc622's int-slot rule; storescan --mode intfloat); left: `pop edi` after the m_1e0/m_1d0 stores (game before); esc225: 73 -> 14 by making Mat3Mul a COMDAT (`inline __declspec(noinline)`, the callers reload 0.0/1.0 after it like the game) and writing m_20c/m_208 before m_150; left: 4 moved rows, the m_150 movaps after the two integer stores and `pop edi` after the m_1e0/m_1d0 stores (game: source order, pop first); tried before: for-loop vs unrolled zero stores (loop became an int copy loop), local zero4 vector; esc225: m_208 before m_20c (19); best score 14

`s->m_1e0.v = zero4.v;`
esc631: a plain __m128 store; CVec4::operator= keeps `pop edi` below it

f2c tried Mat3Transposed(r) here (same score 6), but in ltcgfull it cost the MATCH of Mat3Transpose
0x108F90 (one more call site of the out-of-line helper): keep the transpose written out.

## 0x00109560 CVehicleBaseView::Func_109560

FUNCTION: 0x00109560 ?Func_109560@CVehicleBaseView@@UAEXM@Z
i4v 6 -> MATCH: Mat3Mul's parameter order is (out, rhs, lhs): with the right-hand matrix before the left one the
copy's address is taken first and pushed after the lhs address (`lea ecx; lea edx; push ecx`).
(older notes, superseded: esc579 SKIP CLASS (scheduler latency fill, RULES.md esc579): forceinline wrappers with (out,rhs,lhs)/(lhs,out,rhs)/(rhs,lhs,out) params, comma lhs, this-based lhs, const CMat3 * lhs, rt written in place from `CMat3 c(rt)`, `true && this`, by-value result read: all 6 (71 for the read); permuter 525 variants 6; body shape and call set-up agree through the whole step but the allocation differs: the game keeps this in EBX (ours EDI), stores the dt splat to [esp+0x80..] and pushes &force before building the force point, frame 0xE4 vs 0xD8 (the game keeps the g copy at [esp+0x30], s at [esp+0x20], the torque out at [esp+0x70], and the rotation temporaries at different slots); tried: CONV_STACK(dt), dt/s/g locals order; esc275: now score 8, only the first Mat3Mul's `push ecx` (game after `lea edx,[ebx+0x10]`, ours before); tried: named rt copy (8), lhs reference (8), result assigned straight into m_invInertia (71), copy-assign (172), a local Transposed() helper returning CMat3 (131-275); esc284: `const CMat3 &rc = CMat3(rt)` (8); the game's 13 other Mat3Mul sites all push first, only this one (copy-temp rhs) fills; esc325: the forceinline Mat3Transposed(r) return copy as the argument (8, same push), `rt = Mat3Mul(m_local, rt)` (235), a by-value CMat3 helper parameter is illegal (C2719 align 16); the game's copy source [esp+0x40] is also the result slot, so rt and t share one slot; esc335: the game reads 1.0 from 0x3B168C in all three places, so the `1.0f / Sqrt` is g_k3B168C[0] too (8 -> 6, foldaudit SPLIT row gone; only the push ecx left); f2c: the transpose is now the Mat3Transposed(r) helper's by-value result (same 6, no hand-built rt + CMat3(rt) copy); an out-pointer helper `*Mat3TransposeTo(&rt, r)` as the argument changes the whole allocation (170: this in EDI, a zero register in EBX); the game's order is `lea ecx,[tmp]; lea edx,[ebx+0x10]; push ecx`, so its lhs address is computed between taking the copy's address and pushing it)
One integration step of the rigid body: gravity and the accumulated impulses become force and torque,
the velocity (clamped to 120 m/s) and the angular velocity move the position and rotate the matrix rows,
the world inverse inertia R*I*R^T is rebuilt, and the matrix copy and the velocity are re-published.
esc681: the function is the rigid-body base's own virtual slot 0 (vehiclesim.h CVehicleBaseView); this is its
body, a forceinline member of the struct that has the fields.

## 0x00109BB0 CVehicle::Func_109BB0

FUNCTION: 0x00109bb0
esc390 (42 -> MATCH, the SetPartInertia 0x121F80 form): inv.x/inv.y in a CVec4 local, iz a float, squares
zz, yy, then xx after inv.x. The CVec4 member stores pin the a-first evaluation order that plain float
locals lose (esc332: those statements are canonicalised and LTCG computes the stack argument first).

`CVec4 inv;`
esc390: as SetPartInertia 0x121F80

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

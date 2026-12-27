# Matching notes: src/physics/physics_002.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "core/deadlocals.h"`
DEAD_LOCALS_64 (t1x)

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

PartBoxFit's vertex i, by value: the game re-reads ref->verts for every use and copies the record's
four dwords to a stack CVec4 (esc249, ported from decompdecomp's matching body).

## 0x00127CC0 PartBoxFromVerts

FUNCTION: 0x00127cc0 PartBoxFromVerts
f5a MATCH (32 -> 0): the helper RETURNS the x distance to the corner edge and the caller adds it to the
point's x (`c[8].x += EdgeDistX(..)`). With the store inside a void helper (FitBoxX(p, c0, c1, base):
`p->x = lerp + (c0->x - p->x) + base`) VC evaluated every division's denominator first (xmm1), the game the
numerator (xmm0); no form of the division itself moved that (num/den locals in both orders, t /= den,
InvLerp / Div / Dz sub-helpers by value or reference, AssignRef / returning the stored value: all 32).
Fits the twelve-point box of a part from sixteen vertices (stride 0x20): the box's top is the highest
y of the vertices and of the first eight corners; the last four points are the vertices 12..15 pulled
inside the corner pairs (z clamped 0.1 clear of the corners, x moved onto the corner edge).

## 0x001280C0 CPartHull::Func_1280C0

FUNCTION: 0x001280c0
True when point d is on the non-negative side of the plane through a, b and c: the scalar
triple product (a-d) x (b-d) . (c-d) is >= 0. The cross product is written out with its first
two shuffles before c-d, and c-d subtracts a loaded pts[d] (esc296: the Vec4Cross/Vec4Sub
forms scheduled the third pts[d] load early and swapped xmm2/xmm3).

## 0x00128180 BuildHull128180

FUNCTION: 0x00128180 ?BuildHull128180@@YAXPAUCPartHull@@PBUCVec4@@@Z
h9a 266 -> MATCH: every triangle advances the pointer first (the compiler's scheduler moves stores above the
`add eax,base`, which is why some groups looked like indexed stores with a dead add: 266 -> 158 together with
the shared corners 8 / 10 written in both arms), the edge pairs indexed as `e * 2` / `e * 2 + 1`, the block read
in the loop test kept for the plane store. History (w49l 266 (no change): the byte-constant register is chosen by use count: ours promotes 2 (the two `count - 2` subs count as uses, `mov bl,2; sub cl,bl`), the game promotes 0xa (`mov ebx,0xa` at the second group, also the pushed int argument) and leaves both subs as `sub cl,2`; `(unsigned char)` casts on the subs: same 266; w23c 281 -> 266: `if (!(K > n.Dot(n)))` gives the game's `comiss xmm3,[d]; ja` (266), numTris `unsigned char` (the game's `test cl,cl; jbe`), ea/eb/ec `int` (signed jge compares); left: the byte-constant register (bl = 2 in ours from the two `count - 2`, 0xa full ebx in the game: it is also the pushed int argument; `(char)((count-2)*2)` form changes nothing), the dead `add eax,base`, the edge counter `e` and the loop's i / 3i / 16i slots on the stack in the game (ours keeps e in ECX), eax (hull->m_arr) kept across the cross-product block in the game; convention (hull=EAX, src=EDX, caller-pop), the 12-point copy loop (2 x 6 movaps) and the Func_1280C0 call set-up match up to the first triangle group; differs: the game keeps a real `add eax,base` of the triangle pointer (dead after the stores in most groups, live in the 0x1e/0x21 style groups) which our compiler deletes, and the byte constant register is 0xa in the game (bl, first loaded after the first add) but 2 in ours, so every later store differs; edge/plane loop untested past that point; tried: stores through one pointer per group, trailing/leading pointer advance, shared tails after the convex tests; esc429: a __forceinline HullSetTri(p, base, a, b, c) returning the unused `p + base` (int-typed values) is folded the same, 281; the second group's `t += 3; t[1] = 10` shows it best: ours folds it into [eax+4], the game keeps `add eax,3; mov [eax+1],bl`; esc558: HULL_TRI/HULL_TRI_ADV as __forceinline helpers taking `unsigned char *&t` 295 (adds still folded))
Builds the twelve-point hull from the source points: copies them, writes the twenty triangle
corner triples (two pairs depend on which diagonal of a quad is convex, tested with
CPartHull::Func_1280C0), then the plane of each triangle and its edge list.

## 0x00128860 CPartFx::PartMatrix

h10a: x through a reference. The code is the same, but the callers then take PartMatrix as writing memory and
keep the calls whose result is not used (Func_12D640: 1021 -> 862, the game's 53 calls), also in the link.

## 0x001289B0 CPartFx::PartPos

`__m128 inv = _mm_div_ss(NormaliseLengthOne(), len);`
q27x

## 0x00128A20 CPartFx::NearestParts

FUNCTION: 0x00128a20 (h4e 26 -> MATCH: the two parts and the two distances as local arrays: an array of scalars shares
its slot with pa / len, plain scalars never do (26 -> 4); the normalise is NormaliseLength's body, length stored before
the division (0). History: h1e 70 -> 26: the *nearB re-read, and ta / tb as Vec4Sub(..).Dot(dir) with no
ra / rb locals (the game multiplies in pos's register). No effect on the slots: blocks around the loop and /
or the tail, the normalise as an inline helper or with __m128 locals, a DistSq helper, declaration orders. f43k: CONV_EXPOSE(rb) 70 -> 53 rejected: the game never stores the rb vector (`subps xmm3,xmm4` feeds `mulps` in a register, 0x128BA2); esc182: `CVec4 pa; pa = PartMatrix(*nearA).row[3];` reads row 3 through EAX and gives the game's dead `add eax,0x30`; esc50_slots: after the loop the game re-reads *nearA through ESI, copies row[3] straight from PartMatrix's result, and uses a second CMatrix temp at [esp+0x70] for PartMatrix(*nearB) (frame 0xa8 vs ours 0x68); tried: i!=6 loop, game-order `d1 <= d` branch (85/91), CMatrix temps in fn/block/loop scope (85/89/95), PartMatrix(a) without reload (98), nearB stored before nearA (75, kept), b declared first (75, kept); suspect: the second CMatrix temp and slot order of the loop; best score 75; esc533 75 -> 70: *nearA stored before *nearB (the game's a lives on the stack, b in EBX; `mov [eax],cl; mov [esi],bl`), both PartMatrix calls in ONE comma expression `pa = ..(*nearA).row[3], pb = ..(*nearB).row[3], dir = pa - pb` (two temps alive at once: the game's second CMatrix at [esp+0x70], frame 0xa8 now agrees; `_mm_sub_ps((pa = ..), (pb = ..))` calls nearB first, right-to-left), a/b declared before d1/d2; tried esc533: const CVec4 & / const CMatrix & bindings (88/85); left: the game re-reads *nearB after the first call (`movsx ecx,[esi]`, nearB in ESI) where ours forwards BL, and the loop scalar slots (game d 0xc, d1 0x10, d2 0x14, a 0x28))
Finds the two of parts 0..5 (6 is skipped) whose anchors are nearest pos, and where pos projects
onto the segment between them: *t = 1 past the nearest, 0 before the second, else the distance
along the segment.

MATCH_VOLATILE: the game re-reads *nearB after the first PartMatrix call; a plain read is forwarded from the
store above (70 -> 44), as with const CVec4 & / const CMatrix & bindings (85-88)

## 0x00128C30 CPartFxEnd::PartAnchor

FUNCTION: 0x00128c30
The anchor point of one end of the part chain (index 0 or 3, paired with part 6 or 7): the
pose (rows 2/3 of matrix 0x1C+idx: pose+0x720/0x730) or model row blended by the model's scale,
with y moved by a fraction of the pair's y gap.
Matching shape (esc200): no model/matrix pointer locals (every m_model / m_pose access is its own
expression from this, so the game's per-arm scale loads and post-join m_model reload appear), and the
y offset as one `+=` of a ternary (an if/else on d put v.y in a register before the copy-out).

The box of a part as (min, max): centred on the part's anchor, with half sizes scaled per part and
model type (the front and rear parts take theirs from the model's end anchors).
(The wear level 0x12EBA0 expands this body five times; the helper is shared.)
h7a: types 0 and 2 each have their own arm. VC merges the two copies, but only after it has counted the
uses of `part`, which is what puts part in ESI and this in EDI (0x128D40 33 -> MATCH, 0x12EBA0 208 -> 68).

w8d: the five expansions in 0x12EBA0 re-store the out pointer (and &max) before each asm block
(`mov [esp+0x14],ecx; mov [esp+0x1c],edx` twice per box), which shares the stack home with the scale temp.
f39f: each asm block in its own scope with its own pb / pa (pb first, as collisionhull.h's Vec4Min):
block-scoped pointers share their two stack homes in the game's order and leave the caller's other
4-byte slots where the game has them (0x12C860 34 -> 10, 0x12EBA0 243 -> 208). Function-scope o1 / o2
with one reassigned pa crossed the two homes.

## 0x00128D40 CPhysicsDebug::GetBox

FUNCTION: 0x00128D40
h7a 33 -> MATCH: GetBoxFrom's scale switch has one arm per model type (see there).
(formerly NONMATCHING esc200: ModelAnchor in PartAnchor's matched shape (no model pointer local, ternary y offset) 67 -> 35, and `CVec4 p; p = PartPos(part);` assigned into a local then passed fixes the frame (0x54 -> 0x44) 35 -> 33; left: only homes, part=ESI/this=EDI in the game (ours swapped) and pos XMM1/scale XMM0 (ours swapped); tried (esc200): `CVec4 p = PartPos()` initialised (58), a `fx` local (35), GetBoxFrom(part, self, ..) parameter order, a part copy, a self copy (33); hk3_33: `int idx = part` copy (33), `CPhysicsDebug *self = this` local (33), `part + 0` (33), `temp_pos` GetBoxFrom(.., PartPos(part), ..) (35), `CDebugBox b` then `*out = b` (154); the game's part=ESI/this=EDI is the reverse of ours (ours this=ESI), so the ESI pick is by use count after the call, not by the copies; best score 33. Earlier note: instruction stream, branch layout and min/max asm match; register homes differ: the game loads pos into xmm1 and the selected scale into xmm0 (we swap them), and copies the model pointer into EDX/EDI around the anchor sums (mov edx,eax; mov edi,eax) where we reuse EAX, which also permutes the tmp.x/y/z integer-move registers; tried: CVec4 vs __m128 scale, pos assign vs construct, open-coded vs helper PartAnchor, Vec4Add, ModelAnchor as a full PartAnchor copy re-reading e->m_model (no change); suspect: frame 0x54 vs 0x44 = GetBoxFrom's const CVec4 &anchor keeps the PartPos temporary live, the game shares that return slot with the anchor CVec4 a at esp+0x40: try anchor by value or GetBox's own body with pos = PartPos(part); best score 67)
f39f (33 holds, 12 more forms): the scale switch as an inline BoxScale helper (either parameter order, as a
local or inside the product), scale declared before pos, the non-split min / max blocks each in its own scope
with its own pa: 33; scoped blocks with a pb copy of out, or min / max through inline helpers with pb / pa
locals 97 (the game reads `out` from its own parameter home); helpers that use their parameters directly 33.

## 0x00129040 CPartFx::SetPartMatrix

FUNCTION: 0x00129040
(slots: one variable b holds the m_60 copy and then the other end's PartMatrix row, esc46 "one variable, two roles")
Stores a part's pose matrix. The head and tail parts (2, 3) are not stored: their two translations are
re-centred on the pair's midpoint, the adjoining pose axes are rescaled by the pair's distance ratio
and the four dependent part poses rebuilt (0x128FE0).

## 0x001292B0 ClampToBounds

FUNCTION: 0x001292b0
v clamped between bounds[1] (lower) and bounds[0] (upper), in SSE inline asm like the game's other
vector helpers (core/vec4.h Lerp): the computed pointers are spilled to a stack slot, the
parameters named in the asm stay in their stack homes.
HAND-ASM: 0x1292C1 spills the computed pointer to [esp+0xC] and reloads it into ESI at once
(`mov [esp+0xc],ecx; mov esi,[esp+0xc]`), then maxps/minps through [esi]/[edi].
(w61c: Vec4Max / Vec4Min from collisionhull.h scored 0 -> 26 here, MovePartClamped 0 -> 19: the header
helpers spill both operand pointers; the game's first block takes the bounds pointer from a computed value.)

## 0x001293D0 Func_1293D0

FUNCTION: 0x001293d0 ?Func_1293D0@@YGXHPAUCPartFx@@PBUCVec4@@@Z
esc294: matched once the harness's LookBasis stand-in got the real body (the old stand-in was homed
up=EAX, dir=ECX, the game dir=EAX), then origin read before up. esc232: LookBasis through the
forwarding LookBasisCall (slot in EBX, frame = game).
Re-aims part `part`'s pose matrix (mats[0x1C + part]) so its row 2 points from the part's origin
(row 3) at v, keeping the up row (row 1) and the original row lengths.

## 0x00129770 CPartDyn::Func_129770

esc249: decompdecomp's body for 0x1298B0, compiled outside inline_depth(0) (ClampF/MaxF/PartBox6 inline as
in the game; LTCG still calls CMatrix::operator* out of line). The old hand-expanded draft is kept below
under #if 0 for reference.
The index of the first part with type id `id`, or -1 (0x129FF0, 0x1298B0; esc249 from decompdecomp).

esc321: the two flap-height stores in an inline helper end an IR block, so the m_pose/m_model reloads after them
are CSE'd into the pose/model registers (the SIB rule: a CSE'd field reload is the base, a named local the index).

`#if 0`
esc249: the earlier hand-expanded draft of 0x1298B0 (best 313), superseded by the body above

## 0x001298B0 CPartFx::Func_1298B0

FUNCTION: 0x001298b0 ?Func_1298B0@CPartFx@@QAEXM@Z
(esc560: 2 -> MATCH: permuter --gen mix found an always-true branch on the multiply result's address after the
first block's matrix copy (`if (j >= 0 && &r)`); `if (&r) X else X` and `if (!&r) return;` also MATCH, while
`(void)&r`, `if (true)`, `if (&d)`, `&r ? 1 : 1`, MarkPart(0) (called out of line: 164) or a forceinline
MarkPart copy stay 2. History: esc249 ddc body outside inline_depth(0) 313 -> 87;
esc253 87 -> 5: pass level's bits as *(void **)&level - the old union { float f; void *p; } temporary was an extra
frame slot that shifted the whole layout (0x94 vs 0xa4). esc321 5 -> 2: first block's 0x4B2/0x2E4/0xC74 SIB order
fixed by reading m_pose/m_model (CSE'd reloads) after the SetFlapY block boundary, the 0xC74 store in SetPartH.
Was left (fixed by esc560): the 0x7B0 lea of both blocks, game [m_model + off], ours [off + m_model];
tried: reference locals for either operand, MulM/MulM2 inline helpers, 0x7B0 + off, an mm local, (i << 7) and a
CMatrix [i * 2] index (74: different allocation))
Opens the flap parts by t (0..1): parts 7 and 6 drop by t down to the part-6 box's lower corner, the flap
parts with type ids 0 and 1 follow by the ratio of that height, parts 7 and 6 are reposed, and the creak is
heard when t is positive.

matching (esc560): `&r` is never null; the extra (always-true) test is folded away but its
CFG edge gives both blocks' `lea ecx,[model + off + 0x7B0]` the game's base/index order

esc548: 0x129D00 is at the normal depth, so FindPartId and ClampF expand; CMatrix::operator* (0x116E0),
SignedAngleAbout, Func_129640 and MarkPart (0x128830) stay calls without any pragma. Forwarding wrappers for
them were not neutral: wrapping SignedAngleAbout moved its argument `lea` after the push (37 -> 43).

f4c: a matrix copy whose rows go through CVec4::operator= (which returns by value), not CMatrix::operator='s
`.v =` stores: with it VC keeps the destination's base+index address form for the first two row stores and
only then forms the pointer (`[ecx+edi]`, `[ecx+edi+0x10]`, `add ecx,edi`, `[ecx+0x20]`, `[ecx+0x30]`), as the
game does at both rotation stores of 0x129D00. The destination is evaluated after the source (a call).

## 0x00129D00 CPartFx::Func_129D00

FUNCTION: 0x00129d00
f4c 20 -> MATCH: the two rotation stores copy their rows through CVec4::operator= (CopyMatrixRows), which gives
the game's `[ecx+edi]`, `[ecx+edi+0x10]`, `add ecx,edi` address forms; a `const CMatrix &` or by-value local for
the call result does not (91). (formerly not matching: esc548 37 -> 20: out of the function-wide inline_depth(0) (FindPartId/ClampF called normally: same 37), then the 14D8A0 argument as `*(void **)&duration` (the game pushes the param's own slot; the union copy took [esp+0x10] and shifted i and the clamp slots: 20); `*(CMatrix *)dst = Func_129640(..)` for the two rotations (same code as PF_ROWS); left: the row stores' `add ecx,edi` one movaps later in the game (two sites), branch offsets follow; esc200: PF_ROWS evaluates its source (the 0x129640 call) before the destination pointer, so m_pose is reloaded after the call as in the game: 116 -> 37; left: the i / clamp lo,hi,x spill slots in another order (block-local declaration orders: no change) and the game's row-store address form ([ecx+edi], [ecx+edi+0x10], then add ecx,edi); best score 37. Earlier: convention (this=EAX, type/duration on the stack, intensity XMM1, ret 8), flow, constants, calls (SignedAngleAbout, 0x129640 x2, operator* x2, MarkPart, 14D8A0, 14EB00) and the hand-asm clamp match; differs: the swing/amount spill slots are swapped ([esp+0xc]/[esp+0x10]), the clamp locals sit in a different slot order, and the game's pose pointer is reloaded after each 0x129640 call while we hoist it before the call (movaps copies then use EAX/ECX differently); tried: CMatrix assignment (calls operator= under inline_depth(0)), per-row copies from a local vs from the call result, local declaration orders, clamp local order)
Rocks the hinge part of the given type (0: bonnet, 1: boot) by `intensity`: accumulates the swing
into the pose, re-derives the part's two rotated matrices clamped to +-20 degrees, rebuilds the two
dependent pose matrices and plays the creak when `duration` is positive.

## 0x00129FF0 CPartFx::Func_129FF0

FUNCTION: 0x00129FF0
esc249: decompdecomp's live body (early returns, a 3-arg FindPartIdN, g_k3B1684 pool reads, `-=` of a pivot
reference), compiled OUTSIDE the old inline_depth(0) region: the helper inlines while LTCG still calls
TransformPoint/Length out of line (ddcb6 tried this body under inline_depth(0): 297).
For the pair of parts (type 4 and type 2): the angle of the model's anchor about the vertical (angleOut),
the vertical gap between the two part midpoints, taken through their pose matrices relative to the
part's rest offset (zOut, with the head's scaled by 0.9 when flag), and the pair's length ratio.

The canonical records behind CPartFx's two view pointers (physics/cardamage.h). Macros on purpose: an inline taking the
CPartFx * moves 0x12A8B0's register homes (0 -> 176).

`float x = ((a * a - b * b) / c + c) * 0.5f;`
q13x: krPartHalf by value, the name exchanges two XMM registers in 0x12A210

a + b * s in one expression (t6x: the product must not be a named value; as a temporary it stays in b's register).

## 0x0012A210 CPartFx::Func_12A210

FUNCTION: 0x0012a210 (t6x 2 -> MATCH: AddScaled for the first product (57 alone: one XMM value fewer in the last block, which exchanges
the constants 0 and 1.0 far in front) and `end` copied once more before it is stored (puts the value back). Older: m13l, m4p, m1p
6 -> 2: the first product with the splat first; about 100 forms: volatile factor 18-22, copy then multiply 6,
accumulated sum 52-94, equal arms 2-141. Before: 6; h3e, 6 more forms of the last sum: CVec4 operators or keep0 assigned 6, the row
re-read 28, a named upper matrix / an inline end helper 50, chained store 169; h2e 284 -> 6: rewritten with the indexed PF_DAMAGE / PF_MODEL arrays, and both
triangle solves as one inline helper with out pointers (239 -> 141: it keeps the angle products at their definition and
gives the frame and every slot), the pose span through a named pointer to its first end, `end` assigned.
Left: keep0 in XMM3 and row 2 in XMM2 at the last sum (game XMM2 / XMM3); about 50 forms of that sum: 6, or
2 with the first product's factors exchanged (then mulps goes into the factor), others 30-166.
Superseded notes: w58c 287 -> 284 (`swing` pointer declared before `q`; neutral: `*swing = *swing + q`, a named `sw` read, the swing re-read through m_pose (287); the second half's `angA`/`angB` as `x = ATan2(..); x *= K` (287): the game multiplies by K at the definition (K once in xmm6, products stored at +0x20/+0x2c) and subtracts the spilled products at the Func_129640 calls, ours keeps the raw fpatan results in their slots and multiplies at the call arguments (`mulss xmm0,[K]; subss xmm0,[ang1]` after the ACosDeg call): the 10 missing / 9 extra rows); w51e 337 -> 287: the type-0 branch written as `if (len <= 0.0f) { else-arm } else { angle > 180 fix }` (the game lays the len <= 0 arm out first, falling through; 337 -> 304) and the second half's pose radii read/written through `((float *)((char *)m_pose + 0xF30))[i * 2 (+ 1)]` per use instead of a named `radii` pointer (the game re-reads m_pose and stores `[eax+ebx*8+0xf30]` directly; 304 -> 287). Left: the game loads the swing slot AFTER q (`mulss; movss [esp+0xc],q; addss xmm0,[swing]`: ours hoists the swing load above the multiply; `*swing += q` and the hoisted `one` constant did not change it), the second half's angA/angB products are computed eagerly in the game (stored at +0x34a/+0x378, K=57.29578 kept in xmm6, 1.0 in xmm7 and 0 in xmm3 across the call) and sunk to their use in ours (a named `rem2 = len - a2` as in the first half: no change), pose addressing `[eax+edi+..]` vs ours `[edi+eax+..]` (SIB order), stack slots 0xc/0x14/0x1c/0x20 rotated; esc440 (385, no change): the game's three Func_129640 result temps sit at esp+0x50 / 0xa0 / 0xe0 (the first one shared with the later operator* results); tried: named `CMatrix m1/m2/m3 = Func_129640(..)` per call and `const CMatrix &mN = ..` (both 465, frame still 0xa4: the copies fold away); esc200: PF_ROWS source-before-destination (as 0x129D00) 461 -> 385. Earlier: convention (this=EAX, three stack dwords, ret 0xc), the maths, call order and constants follow the game, but only one compare run was spent (batch budget): frame 0xa4 vs 0x114 (the game keeps three separate CMatrix result slots for the three 0x129640 calls and the two operator* results share one; ours reuses one slot), the part-search loop keeps i in a stack slot where the game walks `int *p` with i<=n checked inside the loop and an `if (-1 < i)` test after, the swing store and the length/Length spills differ; tried: nothing beyond the first transcription; not tried: pointer-walk search loop, named CMatrix locals per call, inline_depth(0))
Two-bone solve for the type-4 part: the swing is accumulated into the pose, the part's two segment
matrices are re-derived from the triangle formed by the pair's rest length and the pose's lengths
(law of cosines; the pair angle and gap from 0x129FF0), the angle clamped to +-25 degrees, and the
dependent pose matrices rebuilt; the creak is played when `duration` is positive.

`CVec4 out = end;`
t6x: the extra copy is needed for the match (see above)

## 0x0012A8B0 CPartFx::Func_12A8B0

FUNCTION: 0x0012a8b0
h2e 205 -> MATCH: rewritten at the normal inline depth (only Length is held out of line) with indexed
PF_DAMAGE / PF_MODEL arrays instead of byte offsets: the strength-reduced walks of the angle loop then come out as in
the game. The other pieces: g_frameTime escaped in the driver (the game reloads it per pass), CMatrix r as a named
product, the first difference with a copied right operand (CopyVec), the blend factor through its own float.
Superseded notes: w49ac (205, no change):the game's angle loop walks the POSE matrix offset itself, `edi = (i + 0x18) << 7` stepped by 0x40 (pose store [ecx+edi], model matrix at `lea eax,[edi+eax-0x990]`) and the angle as a byte offset in a stack slot (`[esp+0x18]`, += 4, pose re-read per pass); written as `o = (i + 0x18) << 7` with `m_model + o - 0x990` it scores 241 (206 insns), with the byte-offset angle too 226, byte-offset alone 215: the i/EDI-EBX homes then swap; the game also recomputes g_frameTime * 100 per pass, ours hoists it (g_frameTime is not defined by the TU's harness files: a driver `float g_frameTime;` is a duplicate symbol, so find where case5 defines it before escaping it); esc427 249 -> 205: each pair of PartMatrix/PartPos results in ONE full-expression `_mm_sub_ps(F(b).v, F(a).v)` (args evaluated right to left, so a is called first; the two return temps get their own slots: frame 0xa8 -> the game's 0xe8, 231 -> 210), the clamp's hi/lo declared (hi first) before the Length calls (the game stores 1.0/0.0 before them: 205); left: the swing add through a pointer (game: mov ecx,eax; addss; lea; store), PartPos(a) read first after the calls, the Length results' slots (game x 0x14, lo 0x18, hi 0x1c, t 0x20) and the i/a register homes; earlier: convention (this=ESI, five stack dwords, ret 0x14), frame (0xe8), callees and flow are as the game; differs: the game keeps the part index in EBX and param a in EDI (ours swapped), stores the (0,1,0) axis after the pushes (ours before the model load), and the first PartMatrix result's row3 is copied with movaps; ours is close but the index/a registers and the early scheduling differ; tried: PartMatrix(a).row[3] temporaries with Vec4Sub, named CMatrix m1/m2 with .v subs, axis before/after the search loop, Vec4Add/Vec4Sub/operator*(float) for the blend (out-of-line calls under inline_depth(0)); the game's blend takes t's address (spill + lea + movss + shufps = operator*(float) expanded) and reloads p0 for the add)
Swings the hinge part with type id `id` between parts a and b: accumulates `dt` into its swing, moves the two
rotation angles (+-20 degrees, by +-dt*100 depending on whether part == a), rebuilds its rotated matrices,
blends the second one's position towards the first by the parts' distance ratio, recomputes the two dependent
pose matrices and marks the part.

## 0x0012AD60 CPartEffects::PlayEffect

FUNCTION: 0x0012ad60 ?PlayEffect@CPartEffects@@QAEXPAUCCarEntity@@_KMM@Z
h3e 310 -> MATCH: the two part boxes are GetBoxFrom<true> with the part a constant (156), each box a local of
PlayEffect's own block instead of a helper's (31), and the push direction set through the pointer that is then
passed to MovePartClamped (0; stores through fx->m_150[] and a second address expression: 31).
Superseded notes: (w23c: unchanged 310; `sum *= 0.5f; Assign(.., sum)` calls CVec4::operator*= (0x115C0) out of line here (312, instruction count 302 = the game by accident); the game's order is s5 copy (table +0x14), s4 copy, addps, THEN the 0.5 load; esc550: the function-wide inline_depth(0) and its depth(1) islands lifted (only operator= through PeAssignOutOfLine), 310 -> 330; then the damage local dropped (`m_b = ..; if (!m_b)`, the 0x101B store through m_b: the game reloads [ebx+0x14]): car arrives in EAX as in the game (conv SAME), 330 -> 310; frame now 0x58 (game 0x88, was 0x28); left: the 0.5 constant is loaded before the s5/s4 copies and the add sinks to the mulps, s5/s4/half slots; tried: half by assignment / declared first, Vec4Add, sum declared first (310), s4/s5 by assignment (368); esc463 530 -> 310: PlayPart's bounds through collisionhull.h's asm Vec4Min/Vec4Max (bounds[0] = b, bounds[1] = q, mn/mx of (bounds[1], bounds[0]), stored back) puts `this` in EBX as the game has it (the asm takes ESI/EDI), and `CVec4 top = v` (the game copies v with integer moves and reads top.z); left: car arrives in ECX (game EAX: damage/def then swap EAX/ECX), s5/s4/half slots (game 0x10/0x30/0x20, ours 0x20/0x10/0x50), the game's slot-pos temp is a separate copy before `pp` (int copy then movaps load/store; `CVec4 slot = ..; pp.v = slot.v` is coalesced); older note: convention (car=EAX, four stack dwords, ret 0x10) and the body through the m_140 / m_150 setup, slot copies and the 0.06 / 0.012 constants are as the game in shape; differs: the game keeps this in EBX directly (ours arrives in ECX and is copied to EDI), keeps bounds/A/B/v in separate slots (frame 0x88 vs ours 0x28) and the CPartFx::MovePartClamped / PosePart call-site register set-up is unchecked past that; tried: CarDamage()/CarDef() written out (the inline_depth(0) pragma stops them inlining), CVec4 sum via intrinsics, forceinline PlayPart helper)
Plays the part-closing effect for the car: binds to its parts, opens the flaps by the intensity
and pushes the two end parts of the layout inwards between their box corners.

## 0x0012B280 CPartEffects::FlashPart

Each pointer is stored and then re-read from its member (the game's `mov eax,ecx` copy for
the 0x101C store is the forwarded m_b read, esc133).

`struct SSkinModel`
m27p: the skin tables of the part model (SCarPartModel, physics/cardamage.h)

After a hit has moved the part matrices (damage partResult[], +0x500), every part blends its rest basis through
up to two of them (bone indices at model +0xAE2 + 2i, weights at +0xB14 + 8i; the remainder weight keeps the
rest axes) and moves the part's position in the damage block (partBase[i].row[3], +0x1B0). Parts whose type is
2/3/6 and whose rest x (model +0xD30 + 0x40i) exceeds 0.1 are mirrored: the mirrored position (x negated,
through the pair bones g_partPairTable) is compared with the blended one, and the difference direction becomes
the part's basis (type 6: MakeBasis 0x121C00 with the old up row; kind 2: LookBasis about the cross product).
Unless the effects object is flagged (+0x47) the six wheels do the same from bodyRest[] (model +0xBB0) with the
weights at +0xB44 and the bones at +0xAEE, move body[k].row[3] (keeping y) and write the travel offset of
wheel k (car +0x894 + 0xC0k, the front pair adding car+0xCA0, the rear pair car+0xCB0).
l1v 372 -> 337: the scaled axes as vectors of their own (`t = axisX; t *= rest; A.row[0] += t;`), a separate weight sum in the wheel
loop, `wt` set after j. Lead, 243 with 9 masked rows, not kept because it is no match: the game loads fx->damage AFTER the mirrored
TransformPoint and still reads fx->damage again in the MakeBasis / LookBasis arms. That comes out with
    CVec4 tp = TransformPoint(B, mp);  SCarDamage *dmg = *(SCarDamage *MATCH_VOLATILE *)&fx->damage;  dir = Vec4Sub(dmg->.., tp);
(plain: the arms reuse dmg and fx moves to EDX, 491), so something in the original between the two reads counts as a store to fx.
With that form left: `addss sum,w` in the wheel loop adds in place, mp sits at 0x60 (game 0x110), the loop scalars below A.
m11l 306 -> 269 (59 forms, 269-530): the mirrored point in a local before fx->damage is read, one `pos` per loop: the frame is the game's 0x294.
Left: dmg in ESI (game ECX, spilled, with fx->damage read again in both arms), the slot order: A / B sit above the call temporaries (game below).
m12l, scratch 241 (only 12 rows by mnemonic, not applied: needs a volatile read): the wheel loop uses the part loop's A (slot 0x80 in the
game), dir and c declared where they are set, and both basis arms start from `pb = (const CMatrix *)(fx->damage read volatile) + i`,
used as pb[6].row[1] and, behind the call, pb[6].row[3]. Without the volatile read each of these is worse (288-346). Left there: slot order
(game: pos, 8 scalars, A, B, dir, mp, result, axes X Y Z O, ...), model / weight pointer in ESI / EDI exchanged in the wheel loop.
m14l 269 -> 210, plain C++: axes as one CMatrix, part and mirror matrix in one struct, direction and mirrored point in one struct,
r.row[3].v copies: every slot from 0x80 up is the game's except c / the Normalise temporary (0x170 / 0x180). Scratch 98 (14 rows with
slots masked, 57 builds): the same with `CVec4 pm[2]` for dm and m12l's pb read through volatile. Left there: the order of the scalar
slots 0x2c to 0x7c, `mov eax,[fx->damage]; lea esi,[eax+edx]` (ours add esi,edx), model / weight pointer ESI / EDI in the wheel loop.
m27p 97 -> 70 (11 rows once slots are masked): the matrix read through a second reference, partBase[i] written out. The slots left are objects of
EQUAL reference count: their order depends on the NUMBER of frame objects (one more, `CMatrix r;` in front of both arms, puts 0x2c-0x4c and
0x170 / 0x180 right, but copies r, 131; one less moves 0x60-0x7c). The object more is `dir`, apart from the mirrored point (s1x).
Left at m27p besides (all solved by s1x): wt / model in EDI / ESI, `cmp type,6` two rows late, the base / index order of the last three stores.
s1x: the part's rest position mirrored in x, through `m`. In a function of its own the point's lifetime ends here (6 counted
references instead of 8), which gives the game's stack slots.

## 0x0012B390 Func_12B390

FUNCTION: 0x0012b390 ?Func_12B390@@YGXPAX@Z (s1x 70 -> MATCH, plain C++, slots read from the compiler with tools/slotorder.py: direction and
mirrored point are two objects, not one (m14l), one `pos` and one `w` for both loops, `sum += w`, fx->damage read again in both arms. Older notes: m25p 194 -> 97: dmg a reference to fx->damage; left: slots of equal count (the scale temporaries), wt / model in EDI / ESI; m22p 210 -> 194: one part pointer per arm; m4p 334 -> 306: the part loop's A at function scope and the wheel loop's
sum started from the weight read again (`addss` into the loaded sum, as in the game). Left: 16 bytes of frame, the slot order that
follows from it, fx->damage loaded before the TransformPoint set-up (the point in a local first: 489). 25 forms. m3p: one `pos` for both loops, 337 -> 334; c in its arm 337, mp for pos 349, equal-arm ternaries on damage / model / mp with a `moved` local 379-542. i8p: four named vectors, 336 -> 372 in the harness but without the
constructor-iterator call in the whole-program link; raw buffer, __m128, struct and CMatrix forms 375-384, scopes of the locals nothing. i7p: 508 in the whole-program link, which calls the
vector constructor iterator for `CVec4 axes[4]` (the game does not); four named vectors `ax, ay, az, ao` assigned from the constants
score 376 there but 372 here (a struct or a CMatrix 375, declaration order nothing): not applied. i4p 349 -> 336 (11 rows once stack offsets are
masked, 26 before; ~700 forms): B at the top, the part position stored straight from TransformPoint, the wheel loop walks its weight
pointer and adds to sum before it reads the bone, `float &y` for the wheel height. Left: frame 0x294 against 0x2a4, fx->damage is loaded
just before the direction's subtraction in the game (before the TransformPoint set-up here), `sum` is added in place. i2p 372 -> 349: mp / dir / c declared at the top AND mp's x through GetX / SetX (either alone 372); h16a 389 -> 372: MakeBasis's real body in the driver, the old stand-in kept both argument pointers; h12a 389 unchanged, 13 forms: the basis as a CMatrix 427 (it removes the `??_H`
vector-constructor call the whole-program link makes for `CVec4 axes[4]`), as __m128[4] 433, one position local 408; h11a 842 -> 389 (~900 climbed forms): the bone matrix copied into one
local R for both sides (593 -> 494), the rest basis as one array, `sum` shared by both loops, the transformed point as a local
(403 -> 388), the damage pointer kept from the direction to the stores; `CMatrix R = ..` 922. Left: fx in EDX (game EBX), slots; w48a 862 -> 842: the part loop is counted against the field (`i < fx->def->model->numParts`, re-read at the bottom with movsx; the entry test `mov al,[..+0xc]; test al,al; jle` is the rotated guard) and the type is re-read at `== 6` and the kind tests (no `type`/`kind` locals there); tried, not kept: `wt = (float*)(model+0xB14+i*8)` / `bone = model+0xAE2+i*2` locals before the j loop (the game's reload of fx->model after the mirror block, `lea edi,[eax+edi*8+0xb14]; add eax,ecx` then appears and the skeleton falls 289 -> 256, but fx moves to EDX, two pointers spill and the score rises 853 -> 876; `*wt++` 875; bone alone 880); left: the game keeps only A.row[0..1] in XMM6/7 (rows 2,3 and all of B read-modify-write through memory, R rows loaded up front) where ours keeps four A rows + B.row[3] in registers; frame 0x294 vs ours 0x2a4. w36c 1296 -> 862 (skeleton 375 -> 294, insns 660 -> 599 of 597): no `m` / `d` locals, the game re-reads fx->model and fx->damage at every use (1164 -> 862); the four basis constants and the pos / mp / p rows are loaded with `.v =` (movaps) instead of CVec4 copies (dword moves: 1296 -> 1164); left: regalloc / slot order of the blend rows, the MakeBasis / LookBasis arms' temp slots; esc452: basis result copy-constructed then assigned (game rep movsd + 4 movaps) 1309 -> 1296. esc232: MakeBasisCall/LookBasisCall (slot in EBX) 1348 -> 1311. Older: first draft from the disassembly (0xB15 bytes, ret 4): flow, loops, bone/weight offsets and callees (MakeBasis, LookBasis, Normalise) follow the game; frame 0x234 vs 0x294, the game loads vX/vY/vZ/vO with movaps from .data and keeps the four blend rows as separate stack vectors while ours copies the constants through integer moves and keeps a CMatrix; iterated once)

`CMatrix axes;`
m14l: the rest basis is one object (four slots in a row, 0x130 to 0x160)

`CVec4 pos;`
s1x: one position and one weight for both loops (slot order and registers of the game)

`struct { CMatrix a, b; } ab;`
m14l: the blended matrix and its mirror are one object; the wheel loop uses ab.a again

`for (int i = 0; i < ((SCarPartModel *)fx->def->model)->numParts; i++) {`
w48a: the game re-reads def->model->numParts at the bottom

`CMatrix R;`
h11a: the bone matrix is copied whole, one local for both sides

l1v: each scaled axis is a vector of its own, scaled in place (the game copies the axis, then multiplies the copy).

`CVec4 moved = MirroredPoint(ab.b, fx->model->partBase[i].row[3]);`
m11l: first, as in the game (306 -> 283): fx->damage is loaded behind it and the frame is 0x294

m25p: a REFERENCE to the record's pointer: the stores below use one kept value of it, the two calls read it again,
as in the game (0x12B900 against 0x12B9FA / 0x12BACA). With the part's address below 194 -> 97.

`if (fx->model->partType[i] == 6) {`
w48a: the game re-reads the type here

m27p / s1x: fx->damage read again, partBase[i] written out in both reads (a pointer to the row 97)

`CMatrix rc = r;`
game: rep movsd copy-construct, then 4 movaps (esc452)

`float sum = 0.0f;`
l1v: a sum of its own (another stack slot than the part loop's)

`AddScaled(ab.a, axes, rest);`
m25p: the same code as four Vec4Add

`SCarBody *&car = (SCarBody *&)fx->m_01c;`
s1x: a reference (the game's base / index order in the last store)

The boxes are plain 4-aligned slots and the moved-test CVec4 lives in this forceinline helper (calls nothing): with a
CDebugBox / CVec4 object in 0x12BEB0's own body, LTCG re-homes 0x14ECB0's EBX pos on the stack for the matched
0x12AC70/0x12ACC0/0x12AD10 (esc43 rule 2, esc44).

## 0x0012BEB0 CPartDyn::Func_12BEB0

`struct { float f[8]; } box0, box1;`
CDebugBox layout, plain alignment (esc44)

## 0x0012C530 CPartDyn::Func_12C530

FUNCTION: 0x0012c530
Advances the part's wear by (random + 1) * t and raises the level byte (0 -> 1 -> 2, setting a
change flag on 2) when it crosses the thresholds; the thresholds depend on the +0x38 field.

matching (esc580): two ternaries, each re-reading the +0x38 field, written with the default first (`!x ? 0.1 :
g_lo`): VC merges them into one branch whose default arm sits after the first return like the game's.

## 0x0012C670 CPartDyn::Func_12C670

f32a: the car pointer is the member re-read at each use (the game keeps its second `test eax,eax; je` after
the kind test: a named local lets VC thread it away), and the model id is one 64-bit compare per value.

## 0x0012C860 CPartDyn::Func_12C860

m4p (4): accessor helpers, index-first spellings and volatile reads, 19 forms, 4-47.
m12l (4): 24 forms: a hand-stepped offset 109-202, a second counter 4-5, a self store 5-9, one reference per read 4-7.
m10l (4): the counter through the reference in other accesses 4-9, copied out with memcpy 5-10; 13 forms.
FUNCTION: 0x0012c860 ?Func_12C860@CPartDyn@@QAEXXZ (MATCH, t1x 4 -> 0: the order of base and index follows the number of
symbols in front of the loop (core/deadlocals.h; 192 to 320 dead locals all give 0, 0 give 10), so the plain statements are right: a `for` over
the owner's list, no named list pointer, no `const int &n`. Superseded notes: m2p 10 -> 4: `const int &n = i` as the index of the wear store in BOTH arms that
write it (either arm alone: no change). Left: the four offsets read once per pass (0xFD8, 0xFA8, the model id, the kind byte) still come out [offset + pointer];
57 forms: the reference on those reads (4-6) or on the first compare (9-14), typed arrays, equal-arm ternaries (4-326). Before: 10; f39f 34 -> 10: all 24 stack-slot rows gone with GetBoxFrom's Split min / max blocks each in its own scope with its own `pb = out; pa = &out->max` (pb first); the function-scope o1 / o2 + reassigned pa crossed the two pointer homes AND swapped the loop's matrix-offset / sign slots (+0x14 / +0x1C); other forms: one o and one pa assigned once = the game's slots but no re-store before the max block (38), one o assigned twice 61, `mov edi, out` directly 111-135, scoped pa-then-pb 22, min / max as inline helpers (collisionhull.h's Vec4Min / Vec4Max, or TU-local ones taking pointers, six identifier sets) 118: pointer and loop slots right but `pos = anchor` is merged away and +0x20 / +0x30 swap; the same scoped blocks outside `if (Split)` also 118. Left: the 10 `[ecx+esi-0x48]` rows below. f32a 443 -> 34,insns 405 of 405: (i) every pose access re-reads m_pose (POSE_F / POSE_STATE; no `char *pose` + float pointers): the game's reload of [this+0x14] per block, its re-read of the wear value at each compare and the +0xFD8 induction offset (443 -> 378); (ii) PartTimeScale re-reads the car member at each use (the game's second `test eax,eax; je` survives) and compares the model id as one unsigned __int64 (378 -> 307); (iii) the model search is a plain `for` with a found index, `idx = -1` before it and `idx >= 0` after (307 -> 172); (iv) PartSign(..) sits inside Func_129640's argument, no `float s` local: the game's 0xB4 frame (172 -> 34). Left, 34: 10 rows `[ecx+esi-0x48]` (game: pose pointer, offset) vs `[esi+ecx-0x48]`, NOT 0x123000's answer (r1: a source `off` inside the guard is 145-197 here, the other `K + i * 4` users get their own temps and the single-use load comes out pointer first; the game's offset is compiler-made). r1 reproduced the game's exact pattern in a toy only as the THIRD of three loops with this body in one function: the order of a compiler-made offset against a pointer follows the optimiser's history of earlier strength-reduced loops, not the statement (docs/research/batches/r1.md, build/agent_r1/lab8.cpp R5); the game also has `[edi+ecx+0xadc]` (i, load) where ours has (load, i), six spellings of the kind read: same; 24 slot rows: the matrix offset's stack home is +0x14 in the game and +0x1C in ours, the sign temporary the reverse, and the two Split pointer slots +0x14/+0x18 are crossed (PartSign as a pointer cast / copy: same 34; `unsigned u` result: 106). Earlier, w43d 1017 -> 443: (1) `this` was on the stack in ours: its caller Func_12E4D0 is an aligned body, so the call goes through a `static __forceinline MarkParts(this)` wrapper (esc105): this=EAX copied to EBX as the game; (2) the final box block is parts 0 and 1's GetBox expanded as in 0x12EBA0 (`GetBoxFrom<true>(dbg, k, anchors[g_partSlotTable[k]].b, &bk)`, the game's inlined CVec4 model-anchor maths and the Split min/max asm: the draft's hand-written loop was 117 instructions short), ratios read the pose value at each use; (3) f = PartTimeScale helper (early returns = the game's goto), the loop as `if (a > b) *f90 = 1000 else { if (v > fc0) {state 0/1 -> wear} else if (v > fa8 && state == 0) {..} }` (the game's arm order and branch directions), the axis pick as `switch (kind) {0, 1, default}`; left: (a) the game keeps a redundant `test eax,eax; je` of the car pointer after the kind test and lays the `lo == 0xA11A2000` arm inline (ours drops the test and moves the arm to the loop head: tried `car && ..` / `if (car)` forms, same); (b) the loop's induction pointer is &pose->fd8[i] (esi = 0xFD8) in the game, &f90[i] (0xF90) in ours whatever the first-read order (fd8 first, `lim = fd8 * f` first, swapped compare: no change), which moves the loop's register homes (i in EDI/ECX, pose in ECX/ESI) and 53 slot rows; earlier: re-enabled esc44 (no MATCH lost); first-draft translation of the Ghidra flow, compiles but not diffed beyond the call set-ups; real extent is 0x12c860-0x12cee6 (the start list false-cuts it at 0x12cdc0); known: the final box block uses the leaked loop index i (state[count]) as in the game; tried: one compile)
Per-part wear/flip update: advances each part's timer from its blend factor (by car kind), rotates
parts that pass their thresholds, and marks the 0xF90 slot when the tracked part leaves its box.

t1x: only for the match, no code (4 x 64; 3 and 5 match too): the original had about 750 more symbols in front of the loop.

f32a: every access goes through m_pose again (the game reloads [this+0x14] per block and re-reads
the wear value at each compare); a `char *pose` local with four float pointers kept one pointer for
the whole iteration and made +0xF90 the induction offset (the game's is +0xFD8).

f32a: the sign helper inside the argument (a named `float s` took its own slot and a
16-byte bigger frame; the game signs the value in the union's slot and multiplies).

f32a: a plain search with a found index (-1 = none); the game threads the not-found exit to its own epilogue
and keeps `test idx; jl` on the found path. The draft's while-with-returns form lost 130 points.

## 0x0012CEF0 CPartFxEnd::Func_12CEF0

l1v 8 -> MATCH: the pose indexed through `const int &part = n;` makes [pose + n*64] the game's base / index order, while the model
and the Vec4Cross lines keep n (all through part 2; `int part = n` 11-13).
FUNCTION: 0x0012cef0
(matched; earlier notes: 8; h15a: a member array at +0x700 (`link[n]`), `(&mats[0x1C])[n]`, `(mats + n)[0x1C]`, unsigned n: 8,
same code; h1e 111 -> 8: (1) the `d * ratio` product as a local before the ratio test
(111 -> 56, also puts XMM3/XMM4 right); (2) the model's y read inside the else arm before the call (MATCH_VOLATILE
below) and after the call in the first arm (56 -> 8). Left: 8 [pose + n*64] operands with base and index swapped
(game [edx+esi+0x730], ours [esi+edx+0x730]); no change from getters, char / int / row addressing, 0x1C + n vs
n + 0x1C, parentheses, loop shapes, test order; bool / != 0 arm test and an `int part = n` copy swap the model
operands instead (11). Older notes: esc545 168 -> 111: `float ey` read once at the loop top, used by both arms,
cannot be sunk into one arm past the call, so n=EBX and the frame 0x74 are right; left: the game loads ey inside the
arm (after the arm test, before the call) where ours hoists it above `test al,al`, XMM3/XMM4 swapped, and the
`ratio > 0.2f` product computed before the jbe in the game. Per-arm ey locals sink again (168). The probe below is
selective in the game: EdgeAnchor 0x12D460 keeps m_model in EDI across PartAnchor (probe: 26 -> 40), so PartAnchor is
not a whole-memory clobber there. esc543 lead: the cause is that PartAnchor 0x128C30 is memory-OPAQUE to this caller
in the game (ey/m_model loads stay above the call) but memory-clean in ours (they sink past it, n spills): a probe
volatile static store at PartAnchor's end gave 168 -> 70 with the frame and n=EBX right, but costs PartAnchor's
MATCH; the game's opacity cause (memlab case 3?) is open, so not applied. esc412 (168 unchanged): the 0x10 frame difference is the spilled n (ours `mov ebx,ecx; mov [esp+0x28],ebx`, then EBX reused for m_model), which shifts every 16-aligned slot; PartAnchor (same TU, real body) leaves XMM2 alone in both builds (xmmclobber: no pair differs), so the game's ey-before-the-call is the allocator's choice, not a clobber set; tried esc412: gap computed before d in the else arm (186), `d.y += <expr>` without a gap local (176), n declared after pos (no change); earlier: branch layout, loop shape, vector maths and calls match; differs: the game keeps n in EBX and loads m_pose/m_model (and the model-side ent.y in XMM2) before the second PartAnchor call in the first arm where we load after it and spill n; frame 0x74 vs ours 0x84 (first PartAnchor result is copied into pos in the game, slot +0x40); tried: ?: vs &&/|| arm test (|| form matches the branches), CVec4 pos = vs pos =, merged temporaries (a/e/u), ey local before the call)
Re-aims the two link parts of the chain end (index 1 or 4, then its pair): the part's row 0 is
pointed along the vector between the old anchor and the pose anchor (scaled by the stretch against
the model's own anchor), rows 1 and 2 are rebuilt orthogonal to it, then the part is re-posed.

`const int &part = n;`
l1v: a reference, not a copy (see above)

## 0x0012D460 CPartFxEnd::EdgeAnchor

FUNCTION: 0x0012d460
w1b MATCH (26 -> 0): a named row pointer `CVec4 *tmp0 = m_pose->mats[0x1F].row` used ONLY for the first
origin read (`d.x - tmp0[3].x`; the later reads stay m_pose->mats[0x1F]...) gives the game's m_pose-in-EAX
early and the late `mov edi,eax` copy; `unsigned int a` plus `wide = ..; b = ..` stored in that order in
case 0 give the case-arm moves, the result is returned through `diff` (the permuter, 12d460 best 10, found
the pointer and the case order; the pointer's use site was found by hand: using it for the later reads, or
for both, scores 10 / 34). Earlier: esc314 37 -> 26 (reference args to Vec4Sub), esc182 (PartAnchor(...) * 0.5f read
through EAX), esc200 (no `pose` local), tried: pose local before `s = d * t`, a CMatrix & to mats[0x1F], an origin-x local.
The point of the part chain's edge (a, b) nearest to the model's reference point (ent[3]),
with x blended by the pose's length scale, then moved by the end anchor: (p - pose origin) + anchor / 2.

m10l: the new seed is copied out with memcpy: VC does not know that it equals rng->a, so the sum goes into b's
register (`add ecx,eax`) and the conversion reads the field (`fild [ebx]`), as in the game (0x12D7AF, 0x12D801).

w36c: the game re-reads fx->model (and fx->damage at the uses) instead of keeping them in locals

Rotates part `part`'s pose matrix (and the chain part `link`) about the hit anchor by rot, the translation by
the half rotation, and clamps it to the part's box (the game expands this twice).
h10a: `r` is one matrix of the caller for all four moves, and the hinge part is read from fx at each use.
l3v: so are the two boxes; boxA is also the box of the first move (one stack slot in the game).

## 0x0012D640 Func_12D640

The hinge solve of one hit (called by the hit step 0x12E4D0 with the effects object in EBX). Moves the pair of
parts nearest the hit (fx->pairA / pairB) along the hit direction with a random wobble, then, for the hinged
parts (bonnet / boot: pairA 0, 1 wide; 4, 5 narrow), swings pairA and its link part about the anchor of the
hit edge by the signed angle the move produced (the smaller of the two measured at the two edges), and drags
the dependent pose matrices (the hinge input rows, the lamp/flap parts of the type, the free wheels) with half
that rotation.
m4p (70): 19 more forms of the two random steps (step in a local, field read back, reference, volatile, AssignRef) 70-131.
FUNCTION: 0x0012d640 ?Func_12D640@@YAXPAUSCarPartFx@@@Z (MATCH since m17s, 1 -> 0: the last loop's index and base under second names; history: m10l 70 -> 1, plain C++: PartFxRand copies the new seed out with
memcpy and makes both random steps, the four RotateAbout results are stored through CopyMatrixRows. Left: one base / index
order, game `mov cl,[edi+eax+0x4b2]` at 0x12E30C (partState[j] of the last loop), ours [eax+edi]; about 90 forms of that loop, of j, of the
damage pointer and of the blocks before it: 1 at best. m1p 126 -> 70:RotateAbout's parameter order is (m, b, origin);
left: the first PartFxRand's `fild [ebx]`, `add ecx,eax` in the second step, three base / index orders; 23 forms. Before: 126; l3v 211 -> 126, frame and every named slot as in the game: the
two hinge boxes are locals of this function, the first one being box0 (HingeApply's own box was the 0x20 missing from the frame),
and the second unused PartMatrix(c) is assigned to posC0 like the first. Left, 38 rows: PartFxRand's `fild [ebx]` / `add ecx,eax`
(ours converts from a temp), and &rotHalf is pushed after the origin's address in the partInput / partBase calls (ours before:
~20 forms with pointers, references and helpers, none). k3p 217 -> 211: PartFxRand's result in a local; no effect or worse: seed step forms, the row pointers of the partInput calls in a local, two boxes in HingeApply 342; i7p 257 -> 217, ~70 forms: PartFxRand steps a local seed (it
tests the register's sign, the fmul comes at once), posA0 is assigned again for the second measurement (esp+0xc0 for both in the
game), box0 is function-scope (frame 0x538, the game 0x558). Left: d1 / d2 still crossed (declaration order does nothing), HingeApply's
second box apart (two locals: 363 to 424), the matrix block 0x20 low. A by-value measuring helper owning d1 / d2 411. i4p 508 -> 257 (28 rows once stack offsets are
masked): AxisAngleBetween returns its axis by value (its result then shares the slot of the other hidden return values, esp+0x20 in the
game), called through a wrapper so that fx is in EBX, anchorA assigned instead of initialised, the first box in a block of its own, one box
for both halves of HingeApply, the wheel loop steps `first`, the last loop's FindListedPart reads types[k] first. ~1,300 forms. Left: frame
0x558 against 0x518; in the game posA0 / posA2 / axis2 share esp+0xc0 (one variable for posA0 and posA2: not better), HingeApply's two
boxes are apart (0x160, 0x240: two locals score worse here), d1 is 0x30 and d2 0x40 (ours crossed), PartFxRand's `add ecx,eax`, and the
two partInput calls compute the element address before pushing &rotHalf. h11a 513 -> 508: posA1 declared at the top, anchorA initialised (90 climbed
forms); h10a 1021 -> 513 (383 with fx in EBX as in the
game: here the aligned caller 0x12E4D0 puts fx on the stack; a __forceinline wrapper around that call restores EBX but
loses 0x12F820 (4) and 0x12FA40 (11) and takes 0x12E4D0 241 -> 327): PartMatrix 0x128860 changes its x
through a reference, so its unused calls stay (862); switch arms 0, 4, 1, 5, one d1 / d2 / posA1 for all measurements,
row copies as CVec4 assignments (705); HingeApply writes one matrix of this function and reads pairA from fx (473);
if (wide) FindPartType(4) else FindPartType(5) (383). Left: slot order, PartFxRand's seed update registers. Older:
w36c 1303 -> 1021 (skeleton 429 -> 303): c / s / t / wide / posA0 uninitialised like the game (the default arm jumps past the pose reads), fx->pairA / fx->damage / fx->model re-read at every use (FindPartType takes fx), ONE rotFull / rotHalf / rotHalfC / axis / angle / half set of variables assigned in both swings (the first rotHalfC is dead but its copy stays), `if (angle2 > angle3) {..} else {..}`, the wheel first/count as an if/else, `int types[2] = {0, 1}` for the last loop; the two unused PartMatrix(c) calls are STILL dropped: an opaque Length in PartMatrix brings them back (1214 -> 1063 at that stage, calls 51 -> 53) but loses PartMatrix's own MATCH and the whole-program link (ltcgfull_g23) drops them too, so the game's PartMatrix is not seen as side-effect-free by its callers for a reason not found; tried if (wide) Find(4) else Find(5): worse (1116); w32c 1393 -> 1303 (skeleton 449 -> 429): the game copies ma/mc (PartMatrix pairA / c) and reads posC0 right after the switch (its calls 1-4), then again after the move; a third (dead) half rotation in the first group, a dead posC2 read after posA1; the call list is still 51 of 53 (our PartMatrix stand-in is pure, so the unused `posC0/posC2 = PartMatrix(c).row[3]` calls the game keeps are dropped; the third Rotation of the first group is the other), 730 of 787 insns; left: ~300 moved rows (matrix copy order), 123 slot rows. Earlier: first draft from the disassembly and the Ghidra flow, 0xD40 bytes; fx=EBX)

w36c: c / s / t / wide / posA0 are set only by the switch arms (the game does not initialise them; the default arm
jumps straight past the pose reads), pairA and damage are re-read at every use

w32c: the game reads these first (its calls 1-4: the matrices are copied again, after the move, below)

`float wobble = PartFxRand(fx);`
k3p: the range scale is multiplied before m_150[1] (217 -> 211)

esc182: every PartMatrix/EdgeAnchor result here is read through EAX in the game (assigned, not initialised)

`posA0 = pf->PartMatrix(fx->pairA).row[3];`
i7p: the first measurement's variable again (esp+0xc0 for both in the game)

matching (m17s): index and base each under a second name (equal arms), the base last: `[state + j]` as in the game.
No instruction comes out. Same as fx->damage->partState[j].

## 0x0012E3A0 CPartFx::Func_12E3A0

FUNCTION: 0x0012e3a0
esc249: matched once 0x1293D0 became an unpinned `__stdcall (part, fx, v)` (LTCG gives part EDX from that
body; the old pinned __fastcall with a dummy ECX made this caller emit `xor ecx,ecx`).

## 0x0012E450 CPartDyn::Func_12E450

FUNCTION: 0x0012e450
True when the car is airborne-ish: not already handled (0x129770), sinking faster than -0.5 and
m_148 inside the band between the 25/75 mixes of the two model heights.
(permuter_tier2_1104 match, tidied by tools1104b; esc89/sv54/esc154 had the e8/1a8 loads swapped, best 16.)

p569 (esc58 group 2): this body keeps aligned locals; Func_12BEB0 reaches Func_12AD10 -> Func_14ECB0 (pos=EBX), so it is
called through a wrapper that holds no aligned object (esc44) and the subtree keeps its register parameters.

i4p: the same for Func_12D640 (fx=EBX in the game, on the stack when called straight from this aligned body).

w43d: Func_12C860's `this` (EAX in the game) is re-homed on the stack when it is called straight from this
aligned body (esc105); the wrapper holds no aligned object.

esc83: EdgeDots (a, b, c in EAX/ECX/EDX) called straight from this aligned body gets c on the stack (R11);
the same wrapper form keeps its three register parameters (0x12D280).

i6p: the same for CSkinData::Skin 0x156AB0 (this=EBX in the game, pushed when called straight from this body).

## 0x0012E4D0 fx

FUNCTION: 0x0012e4d0 ?Func_12E4D0@CPartDyn@@QAEXXZ
i7p 26 -> MATCH: the first HitEdgeDots writes r1 / r2 themselves (26 -> 12, also fixes the slots of sa / sb), no local copy of
`this` (12 -> 6), PartMeshRefit takes (probe, hull, src) (6 -> 0).
i6p 315 -> 26: SkinPoints gives Skin its EBX parameter, which moves `this` to EDI, s to EBX and ka to ESI (the harness links
Skin's real body; no stand-in took EBX).
Older notes: i4p 235 -> 315, taken on purpose: the
SolveHitHinge / RunHitStep wrappers give 0x12D640 its EBX parameter (508 -> 257) and put `this` in EBX here, where the game has EDI (s is
EBX and ka ESI in the game; ours ESI and EDI: nearly every row left is this rotation). h18a lead: a __forceinline wrapper round the
Func_12D640 call here plus one round both calls of this function (0x12F820, 0x12FA40; wrapping only one loses 0x12F820) gives
0x12D640 fx in EBX as in the game, 508 -> 444, with no match lost, but this function goes to 315 (305 with the twin part in a
local): `this` then sits in EBX where the game has EDI. h11a 241 -> 235: no named anchor pointer for the two HitEdgeDots calls (125 climbed forms); h9a 248 -> 241: the skinned model read through fx->def at
each use, no `m` local (the best of 165 one-step edits); h3e no change, 13 forms: the hinge call through a wrapper with fx or this, with or without a fx local: Func_12D640 gets EBX but `this` goes to the stack (329-333, and 0x12F820 / 0x12FA40 lose their MATCH); no fx local at all 244 (casts everywhere, not kept); CONV_EXPOSE(ka) 327, (kb) 248; the pair pointers named 248; h2e no change, 18 forms (248-350): named centre / along / across / pivot, one reused mid, one- and two-element local arrays, the perpendicular in its own scope. Frame 0x124 in the game, 0x114 ours: kb is spilled at esp+0x7c inside a 16-byte hole at 0x70, and p shares its slot (0x50) with down / perp (ours with d); ka is ESI, ours EBX. w49l 248 (no change): the game keeps ka in memory (one store at [esp+0x2c], four reloads) and kb as a spill in EBX at the end (stored once at [esp+0x7c], loaded once into EBX for PosePart(kb) and pair[kb]); ours keeps ka in EBX and reloads kb twice: the register pick follows NearestParts' &pairA/&pairB address registers (game ESI/EBX, ours EBX/ESI); a `static __forceinline SolveHinge(fx)` wrapper around Func_12D640 gives it fx=EBX like the game (conv SAME) but turns THIS function's `this` into a stack param (ret 4, score 333): not kept; esc449 654 -> 248: the hinge block in the game's vector-operator form (Vec4Add/Vec4Sub/operator*(float) expanded; operator=, operator+=, unary - and Normalise as out-of-line calls under statement-scoped inline_depth(0)), CMatrix rot assigned (Rotation temp + 4 movaps copy), fx->damage / fx->model re-read at each use, wide/r1/r2 uninitialised on the s == 8 path, `!(0.0f >= len)`; left: the game's frame is 0x10 bigger (kb spilled at esp+0x7c inside a 16-byte hole, every vector slot above v 0x10 higher), ka in EBX vs the game's ESI (NearestParts' pairA/pairB address registers swapped), Func_12D640 stand-in is stack cdecl vs the game's EBX. Earlier: MVP draft from the disassembly; this=EAX; tried: TransformDirection result read as `CVec4 r; r = f(); r.Normalise();` (kept, 666->654), direct store into partInput row then Normalise (707), copy-constructed temp then normalise (675); suspect: the body's block/local layout around the transform (game copies to esp+0x64 and normalises esp+0x60) and the 0x12E450/0x12E3A0 callee shapes; best score 654)
One hit on the car body: below 0.0002 nothing; a model without hinge data (+0xAC0) only scales the panels
(0x12C530). Otherwise, unless the hit is the airborne case (0x12E450: the flaps open, 0x1298B0), the two parts
nearest the hit point (NearestParts) pick a chain: kinds 4/5 -> hinge part 3 with the links 7/6 (wide), 1/2 ->
part 0 with 6/7; the edge distances of the hit anchor give two radii, the hinge solve 0x12D640 runs, and (+0x46)
the hinged part's row 2 is re-aimed at the circle intersection, rotated about X by the angle to (0,0,-1)
(part 3 also lifts its links). Then the pair projections 0x12E3A0, the chain end 0x12CEF0, the four poses
(PosePart), 0x12B390 and the part-load accumulation 0x12BEB0 (damage +0xF90, the part state 2 test of
0x123000). Skinned models re-skin their point set and refit the hull; always the flag latch 0x12C5F0, the
part marks 0x12C860 and the wear level 0x12EBA0.
matching: `this` read through the cast at every use; a local pointer swaps base and index of five partInput accesses.

`bool wide;`
esc449: wide, r1 and r2 are only set (and read) on the s != 8 paths

`#pragma inline_depth(0)`
esc449: the game calls CVec4::operator= (0x116A0) here

esc449: the game's vector operators: + - and *(float) expanded, operator=, operator+=,
unary - and Normalise called out of line (0x116A0, 0x13BD0, 0x11570, 0x11640).

## 0x0012EBA0 Func_12EBA0

FUNCTION: 0x0012eba0 ?Func_12EBA0@@YGXPAUSCarPartFx@@@Z
h7a 208 -> 68 with GetBoxFrom's one arm per model type, 68 -> MATCH with the boxes' names (their slots follow them).
(formerly NONMATCHING 208; h3e no change, 21 forms: anchors via ModelPartPos / PartPos / GetBox copies, literal pool vs named 1.4f, commuted sums, stretch helpers, named sizes 208; boxes and fractions in an inner block 222; fraction order 270-465; `pos.x - (ext.x - pos.x) * 1.4f` 334. Left: the game keeps 1.4 / 0.5 in XMM2 / XMM3 with temps in XMM1, and the box slots; f39f 243 -> 208: GetBoxFrom's Split min / max blocks scoped with their own pb / pa, see 0x12C860; LEAD (f39f, not applied): the 35 stack-slot rows follow the IDENTIFIERS of the five boxes, not their declaration order (esc669: their addresses go to an inlined asm helper): `python tools/namesearch.py physics/physics_002 0x12EBA0 --locals b0,b1,b4,b5,b6 --full-tu --no-solve` reaches 145 with random names (b0=pb2 b1=b11 b4=dkh b5=p22 b6=b6Hi; 1886 builds, never lower); 67 readable sets scored one by one give 159-214 (aabb_0.. / bndA.. / dbA.. / pbA.. 159, p0..p6 and boxA..boxE 166, frontL/frontR/rearL/rearR/roof 188; build/agent_f39f/nsets1.txt, nsets2.log), declaration orders 208: a readable set that reaches 145 is wanted before renaming; earlier 243; f23a: the 89 regalloc rows are one XMM choice repeated in the five boxes: the game loads 1.4 and 0.5 into XMM2/XMM3 at the top of the first box block (0x12EC35, while XMM1 still holds the anchor product) and both size temps use XMM1 (x stored at 0x12ECC0 before y starts); ours gives 1.4 XMM1 once the product is dead, the two temps XMM2/XMM3 and 0.5 XMM2 after the first; tried in GetBoxFrom (GetBox 0x128D40 shares it): pos.x before the part switch (408), y before x or x through a named float (304), named 1.4 / 0.5 float locals and `+=` forms (243); docs/research/batches/f23a.md; w10b 299 -> 243: `SCarDamage *dm = fx->damage` for the level/pending block (a byte store to level made fx->damage reload before the pending store), `level = 2` before `pending |= 1` (tools/stmtsweep.py); left (w10b): the slot order of the f spills and boxes follows the IL order of the f computations: computing f5..f1 in that source order gives the game's frame 0x118 and f1 private above the boxes (box order b5,b1,b0,b6,b4 vs the game's b5,b0,b1,b6,b4) but moves the asm (393), so no source-order lever; tried (all no gain or worse): ternary WearFrac (257), declaring lo/hi in another order (284), f1+f2+f5*3 (243, same), f5 and f1 swapped statement orders (393, 345). w8d 957 -> 299: no m/d/an/kind locals (the game re-reads fx->model/damage/m_038), inv computed twice, weighted sum as separate statements, MinF(w,1) store, float 1.0f flag stores, per-asm-block out/&max copies in GetBoxFrom<true> (out home shares the scale temp's slot); left: frame 0x128 vs 0x118 (f1's spill slot lands below the boxes in ours, above in the game; f4 shares the 0x14 slot in the game), box order b5,b0,b1,b6,b4 in the game vs b1,b4,b5,b0,b6 (names do not move it), the game hoists 0.4/1.4/0.5 into xmm4/xmm2/xmm3 (ours xmm4/xmm1/xmm2); the earlier note: first draft from the disassembly: the five GetBox 0x128D40 boxes inline (shared GetBoxFrom), the fractions, level and flag stores follow the game; frame 0x104 vs 0x118 and every box block differs in scheduling (the game copies the part position through integer moves and a stack movaps, ours loads it into xmm directly); esc200: each anchor copied into a block-local `CVec4 r` before GetBoxFrom gives the game's integer-move copy (`lea edx,[..+0xa0]; mov esi,[edx]; mov [esp+0x4c],esi ..; movaps`), 1137 -> 957; iterated once)

The five part boxes of GetBox 0x128D40 (parts 0, 1, 4, 5, 6), expanded inline. GetBox leaves the lane
minima in .max and the maxima in .min. The game re-reads fx->model / fx->damage / fx->m_038 at every use.
The letters are load-bearing: VC orders the boxes' stack slots by identifier (esc669), and this assignment is
one of two of the 120 that give the game's frame. Part 0 = A, 1 = E, 4 = B, 5 = D, 6 = C.

i4p: with Func_12D640 called through a wrapper (SolveHitHinge below), Func_12E4D0's `this` stays in EAX only if its own
two callers use one as well (h18a).

## 0x0012F8E0 CPartDyn::Func_12F8E0

FUNCTION: 0x0012f8e0
For the four part types with a pose/model slot: when the slot's pose-vs-model offset is at
least 0.01 and its sign differs from the sign of the current direction (+0x150), the direction
block is cleared. True when it was cleared.
MATCH_VOLATILE: the game runs both unit signs through one stack slot and compares register to
register; only a volatile union reused for both values gives that (esc180; esc116 tried 8 plain forms).

## 0x0012FA40 SpawnDebrisPiece

FUNCTION: 0x0012fa40 ?SpawnDebrisPiece@@YGXPAUCCarDamageView@@HPAXPAUCCarView@@PAUCCarDef@@_KHHPBUCVec4@@5M_N@Z (h1e 35 -> MATCH: the owner id is ONE 64-bit store after the car store, `*(CgsID *)fx->m_008 = owner`; two dword stores took the car's load early. History: f42j: `bool one2` in every declaration (37 -> 35); f42g: the last parameter is a bool in the game (`mov al,[ebp+0x30]; test al,al`; the 10 declarations in 5 TUs say int): testing it as `(char)one2` here scores 35 in the harness; not in, the type should change in all declarations together (the relink could not judge it: recompiling this TU into the f42 snapshot loses 0x12F9B0 with or without the change, relinks f42g_r1 / f42g_r2). The NormaliseLook stand-in is now the real 0xAB-byte body (ptrescape ESCAPES-OURS): neutral; for the car store no change or worse: an int-pointer slot 36, a block-scoped car local 35, AssignRef on m_01c 64, on m_17c 157, on both 201. Before: 58; f16a, no change:the whole diff hangs on the car copy: ours emits `mov eax,[car]; mov [esi+0x1c],eax` right after the +0xC store, while EAX is free; the game first loads the switch value (+0x38) into EAX, so the copy waits for EDX (after the +0x3C store) and every later EAX/ECX/EDX temp is one step on. Same code from: m_01c stored before m_17c, a `sizeClass = fx->m_038` local read before the stores. w9d 138 -> 58: (1) behaviour fix: `if (one != 2)` (was `c != 2`; the game's edi holds `one` there since 0x12FBBF and c is dead after the size-class test): 138 -> 125; (2) the height reads through the `def` parameter (`((const SCarDefinition *)def)->model`, the game's EBX = def until the height test), not fx->def: ours no longer parks def in ECX at entry, so c arrives in ECX and the entry convention is the game's regs[eax ecx] ret 0x2c (conv SAME): 125 -> 58; left: the car store loads `[ebp+0xc]` before the two/one stores (game after), the TransformPoint/Direction argument leas use ECX/EDX where the game uses EAX/ECX, one stack slot (+0x10 vs +0x14); a parameter reorder (esc224) leaves both register params on the stack, tried); esc231: height reads anchorA.z/anchorB.z (+0xE88/+0xE98, fieldcheck; was .y), 307 -> 305; esc224 order (ten stack params, then c, damage) puts damage on the stack too (no gain), reverted. Earlier: body flow matches; the game keeps c in ECX (copied to EDI at entry, ret 0x2c, fx=ESI, def=EBX, dist at [ebp+0x2c]) while ours puts c on the stack (ret 0x30) and preloads `one` into EDI, shifting every later offset and the ESI/EBX homes; tried: def stack pin, all ten tail params CONV_STACK. esc433: all three game sites pass ecx = 0xc (0x12de9, 0x12ec9, 0x1110e2); a second driver call site (12 again) and CONV_STACK_ASM(def) on top of CONV_STACK: no change (c stays at [ebp+8]; ours caches `one` in EDI at entry where the game loads it at 0x12fbbf, so no callee-saved home is left for c); esc450 305 -> 138: `d.v = dir->v` (operator= was a call under depth(0)), `if (0.0f >= dist) return`, switch case 1 as its own arm (the game's dec/je chain), the matrix copied row by row through a `src` pointer (4 movaps, was rep movsd), the scale push as if/else (the game's je/push/jmp/push), `if (1.0f >= fx->m_024)`; left: the convention (c=ECX->EDI) and the stores that follow from it)
Starts one flying debris piece in the part-effects slot `block`: binds it to the car's damage block,
definition and model, normalises the launch direction (flattened when it is mostly vertical and the
piece is close), picks the size class (3 for part types 6..10, else 1 for tall models, with a few
special car ids), scales the speed by the class, takes the part matrix and the world position and
direction, copies the per-part values, then fast-tracks it (airborne) or finds the nearest parts and
splits part of the speed off as a hit (AddHit) before updating (0x12E4D0).

`if (0.0f >= dist)`
esc450: the game's `comiss 0,dist; jae` (esc449)

`d.v = dir->v;`
esc450: movaps in the game; `d = *dir` called operator= under depth(0)

`float height = dd->model->anchorA.z - dd->model->anchorB.z;`
esc231: +0xE88/+0xE98 (was .y); w9d: through the `def` param (the game's EBX)

`fx->m_owner = owner;`
h1e: one 64-bit store here (two dword stores: 35; elsewhere in the run: 6-38)

`fx->m_17c = dist * 0.000208333338f;`
1/4800 (0x395A740E at 0x3B1E74; esc208: was 0.00020833333f)

`case 1:`
esc450: own arm (the game's test/dec/je/dec/je chain)

`CMatrix mat;`
esc450: four movaps row copies (an aggregate copy is rep movsd)

`if (one != 2) {`
w9d: the game compares the `one` stack param here (edi = [ebp+0x20] since 0x12FBBF), not the type

HAND-ASM: ClampF (core/maths.h) expanded because inline_depth(0) keeps the helper out of line
(w61c: the _mm_min_ss / _mm_max_ss intrinsic form scores 58 -> 154; w62a: a __forceinline ClampF wrapper 58 -> 158).

`if (!one2) {`
f42g: the game tests the byte (`mov al,[ebp+0x30]; test al,al`): a bool parameter, see the note

`dyn->Func_12E4D0();`
q4x: not RunHitStep, which the final link kept as a second function and called here

## 0x0012FEE0 CPartEffects::Func_12FEE0

m4p (6): slot reference 278, equal arms 6-447, byte offsets 6-156, `const int &` index 6; 21 forms.
m9l (6 unchanged, 14 forms): equal arms in the partBase loop on def / fx 6, on damage 75, on i 423-440; the source named 6-89.
m12l (6): 8 forms: hand-stepped offsets or a walked destination 127-164, the source from a pointer difference 6.
m10l (6 unchanged, 11 forms): index, model or damage pointer copied out with memcpy, CopyMatrixRows: the same code.
FUNCTION: 0x0012fee0 (MATCH m39x 6 -> 0, computed from t1x's key: the second loop's model is a named local, the symbols behind it move by
about 500 numbers, so `model` sorts in front of the third loop's two temporaries. History: f5a 22 -> 6:the four hits[i].dirTime stores through AssignRef (esc631: the inline's dead result tuple is still there when the block is scheduled) put `pop edi` / `pop esi` among the last hit's stores as in the game; on dirTime.w alone 14, on all seven or on pos only 15, CVec4 operator= for m_140 / m_150 22. Left, 6 register rows in the partBase copy of the third loop: the source address is model + (0xB60 - damage) + dst; the game adds the first two into ECX (model) and indexes with dst, ours adds delta + dst into EDI and indexes with model (the second loop's inputs() copy has ours' shape in the game too). 28 forms of the copy all 6: src / dst / both through pointer or reference locals, `*(partBase + i)`, row-by-row copies, a model local declared in the loop / at the top / assigned in the condition, the shared or an unsigned loop counter, (model + i * 64) + 0xD00. f6a, 17 more forms, all 6 with the same code (VC canonicalises the address before strength reduction, so the copy statement is not the lever): partBase as bodyRest[6 + i] / body[6 + i] on either or both sides, `*(i + partBase)`, a cast base `((const CMatrix *)((char *)model + 0xD00))[i]`, the same through `unsigned` arithmetic, the source from the destination's byte offset, a `const SCarPartModel *pm` local, __forceinline / inline copy helpers taking (def, i, out), (out&, def, i), (out, model, i), (model, out, i), (def, i, damage), base and element accessors; testing `def->model->partBase` instead of the model 30, row copies through a base pointer read before the test 123. The game's sum is (model + delta) + dst where ours is (delta + dst) + model; both sides are otherwise the same instructions, so what is left is the operand order VC gives the three addends. f14, 19 access-path forms (the lever that matched 0x19D100 / 0x1CCED0 / 0x6FDA0), none better: def or damage through the raw parameters in the third loop (damage 6, def 67: the model load is no longer shared with the loop test), block-scope `dmg` / `d` copies 6, a pointer to def->model 6, one function-scope `model` / `dstm` / `srcm` local assigned in the second and third loops or in one of them 6, the second loop through the raw parameters 67 / 6. Earlier, esc571 77 -> 22:the two wheel-timer float stores through named `float *` locals (esc569's punned-store form; one alone or the m_1010 store that way: 77); left: the tail's three pops are interleaved with the CVec4-row zero stores in the game (pop edi/esi early, ebx last) where ours pops after them, and the 64-byte copy loop's base register (ecx vs edi). Before: all stores, loops and constants agree in order; register homes differ: the game keeps damage in EBX and def in ESI (reloaded after the first loop) with zero in ECX/EDI per region, ours homes def in EDI and damage in EDX/ESI and one zero in EBX; the inner pair loop is rolled only with a char counter; tried: CONV_STACK pins, char j, separate-statement constants, local declaration order, k-loop form)
w49f: a function-scope counter `int i` for the first three loops as well (f35a lever) scores 27: not kept. What the 6
rows are: in the third loop the game's model pointer is the value the loop condition loaded (ECX, live-in at the
head, CSE'd with the `if (def->model)` test) and the source address is ((model + delta) + dst); the second loop
(count 8, no condition load: model loaded fresh into EDI) is (delta + dst) + model in the game as in ours. So the
three-addend order may follow where the model value comes from (hypothesis: ours has the same live-in ECX model
and still adds delta + dst first), not the copy statement.
f37c (6, unchanged): values held in one-element arrays (the form that keeps a value out of the expression tree in
0x3A840) do not move the sum either: the model pointer, the source base `def->model->partBase`, the source
element's address and the destination's address each give the same code. A by-value CMatrix local for the row
231; the model held in an array assigned in the loop condition 145.
Resets the part-effects object and the damage state it belongs to: random per-part wobble factors,
identity pose matrices, the model's rest matrices copied into the damage block, all timers and flags cleared.

`const SCarPartModel *model = def->model;`
m39x: a name of its own (a low symbol number): added last here, first in the next loop

m39x: only for the match. About 170 dead locals (160 to 176 give 0, 144 give 3, 184 give 2) shift the symbol numbers behind
this point, so the copy below adds (model + delta) + dst as at 0x130230. A fitted number: see core/deadlocals.h.

esc550: the game calls only CVec4::Normalise (0x11640) out of line here (one call, 0x130979); every other
vector helper is expanded. Only this forwarding wrapper sits under inline_depth(0).

## 0x00130700 TriProject

FUNCTION: 0x00130700 TriProject
esc550 78 -> MATCH: the function-wide inline_depth(0) and the TRI_DOT/TRI_CROSS/TRI_SCALE macro copies are gone;
only the Normalise call goes through a wrapper, the rest uses CVec4::Dot / Vec4Cross / Vec4Sub / operator*(float)
(78 -> 65), the three edge crosses go through one named `cr` (65 -> 25), and pc is declared before it is assigned
(`CVec4 pc; pc = ...`, a copy-assignment instead of a copy-construction: the p load moves above the 1/3 scale,
25 -> 0). esc221: declared (v1, v2, p, v0, n, out, maxSq) so n arrives in EAX.
Projects p onto the plane of triangle (v0,v1,v2) with normal n (written to *out); false when p is
further than sqrt(maxSq) from the plane, otherwise moves *out onto the nearest point of the triangle.

## 0x001309F0 MeshClosest

FUNCTION: 0x001309f0
esc221: MATCH once TriProject was declared (v1, v2, p, v0, n, out, maxSq) (n now EAX: 4 -> 3) and the loop
steps `tri += 3;` before `normal++;` (the next-normal reload then takes ECX, 3 -> 0).

## 0x00130B40 CPartProbe::Func_130B40

z of an edge point as a fraction of the anchor segment, whose z extent is dz. Taking dz and dividing here keeps the
game's division after both edge points (0x130C80 175 -> 164; `inv` before the points divides at once).

(m47x) Width of one end of the part for the test below. The equal choice leaves no code; it is there only for the match: it makes the
load of `b` a value with two uses (regorder.py: six values instead of five in the second length's block, so that length's square,
key 96, is coloured before the 0.05, key 88, which then takes XMM1 as in the game). A plain copy of `b` is not enough (22).

## 0x00130C80 CPartBoxProbe::Func_130C80

FUNCTION: 0x00130c80 ?Func_130C80@CPartBoxProbe@@QAEXPAUCVec4@@000000000000000PBUSPartMesh@@PBU2@@Z (MATCH; m47x 22 -> 0: EndWidth.
About 90 older forms of the width test (m4p, m10l, t8x) were 22-582. Older history: i1p
80 -> 22:the corner heights through GetY() / SetY() (80 -> 32: the sums keep their written operand order), the dot arguments through
SubDirect (32 -> 22). Left: the 0.05 of the width tests is loaded into XMM1 before the first length ends, ours into XMM0 after it (37
comparison helpers and spellings: 22 or worse). Earlier notes: NONMATCHING 80; h8a no change, 154 more climbed forms;h7a no change: 356 climbed forms (sum order, compare direction, cap forms, q order, declarations); h4e no change: a hill climb over the operand / store order of the corner sums reaches only 75, MinF as a pointer / reference form 115, y sums in an array or in the fields 80-336; h2e 175 -> 80: ProbeUnitZ with 1 / dz inside (164), a box local plus m_state re-read for the front height difference (105), front / rear declared and then assigned (84), B0 before A0 (80). Not applied: the permuter reaches 32 with three meaningless aliases that only work together (a second pointer for e2 from the top, one for verts before the corner probes, and the index 3 in a local). Left: o8->y's sum goes into XMM1 (game XMM0) and shifts the pushes, the 0.05 of the width tests is loaded after the first length (game before it, XMM1), load order of *c1 / *c3; neutral: o8 sum order / parentheses / through y4, width test through inline helpers, a named width or 0.05f literal. Superseded notes: w49ai:the first 0x1F7 bytes match row for row; the game keeps dz = a.z - b.z in XMM0 (never written between +2D2 and the divss at +3D8) across V and W and divides just before the z0/z1 products, with the 1.0 load after V's store, while ours divides at once and reuses XMM0 as a temp: that shifts the registers of everything after +2DA (the 56 regalloc rows); w49ai tried: `dz` early + `pz0 = P.z` read right after V + `inv = 1/dz` after W (224, worse than the one-P form 175: the game reads V.z from its stack copy after W, rows +3DC), `o8->y = m_s[3] + y4` (no change: VC normalises the commutative add); esc433: 289 -> 206: A0/B0 are `CVec4 A0; A0.v = c1->v;` (the game copies with movaps; the copy-construct gave four dword moves through EBX, esc401). Convention SAME (this=EDX). Left: the game computes the inv denominator (a.z - b.z) early but the divss after W, and hoists W's v720 load and the 0.5 constant (xmm4/xmm5) above V; ours divides at once. Tried esc433: `o8->y = m_s[3] + y4` (no change), inv after W (213), `dz` early + `inv = 1/dz` after W (207); esc558 206 -> 175: V and W are ONE local P assigned twice with z0 computed between (the game's slot 0x30 holds V, then W, then q: VC packs struct fields per dword, V.z dies just before W.z is stored); tried esc558: `vz = P.z` + inv after W (216), dz early + inv between (226), z0/z1 unscaled then `*= inv` (243), V's dy through m_state (201); left: divss still early (the game's 1.0 load comes after V's store, divss after W), c in EAX (game ECX with a `mov edx,ecx` copy for f264/f164), o6/o4 y-sum operand order)
Snaps the four corners of a part's box to the collision mesh: copies the box rows out, probes the mesh at
fixed fractions along the part's axes (types 8, then 7 and 6), then keeps the two edge vectors apart by at
least 0.2 and pulls the two extra points onto their edges when they fall behind.

## 0x001314D0 PartMeshRefit

FUNCTION: 0x001314d0 ?PartMeshRefit@@YGXPAUCPartBoxProbe@@PAUSPartRefitHull@@PBUCVec4@@@Z
i7p: probe is the first parameter: the caller 0x12E4D0 completes the hull address before it pushes the probe.
esc249: the call tail matched with PartBoxFit declared (ref, box, scale) and PartBoxFromVerts (src, box): the
game sets box (EAX) before ref/src (ECX/EDX), i.e. the box is the later-declared argument (R9); both callees
keep box=EAX from their bodies. Also needed 0x130C80's this=EDX (no `b = m_box` local there).
Rebuilds a part's collision hull from fresh vertices: copies them in, recomputes every triangle's plane
(unit normal, w = -n.v0; (0,0,1) for a degenerate one), lets the probe fit sixteen corner records to
the mesh (0x130C80), then derives the part box and the twelve-point hull from them (the sixteen records
are the vertex array the shared global 0x478A48 points at while the box is fitted).
Xbox: `hull` arrives in ESI (LTCG), two stack dwords, callee-pop.

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`CVec4F g_debrisScaleA(1.0f, 4.0f, 1.0f, 0.0f);`
0x0040AF40 (q33x: with g_partProbeAxis below from core/vecdata.cpp)

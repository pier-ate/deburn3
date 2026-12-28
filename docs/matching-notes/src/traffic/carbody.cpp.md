# Matching notes: src/traffic/carbody.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00121C00 MakeBasis

The hidden return slot arrives in EBX only because every caller reaches it through the forwarding
MakeBasisCall wrapper (core/basis.h, esc44/esc232); a direct call from a caller holding the CMatrix result
temporary pushes it.
FUNCTION: 0x00121c00

## 0x00121EB0 CInertiaView::Init

FUNCTION: 0x00121eb0
esc368: Mat3Mul is an out-pointer API: one named t for both products, read back through the returned
pointer, gives the game's single result slot (frame 0x9c); the row[2].x zero through the second copy
(row2) puts the b store before it.

## 0x00121F80 SetPartInertia

FUNCTION: 0x00121f80
esc390 (45 -> MATCH): the first two inverse inertias go into a CVec4 local (that is the `and esp,-16`, no
dead CVec4), the third is a plain float, and the squares are z2, y2, then x2 after inv.x: the CVec4 member
stores fix the a, b, c evaluation order (plain locals let LTCG compute the stack argument c first), and
the square order sets the MaxF result slots (x/y/z at +0x1C/+0x18/+0x14). All-CVec4 inv.x/y/z: 40.
The part's inverse inertia from its box (min at +0, max at +0x10) and mass (+0xB4).

`CVec4 inv;`
esc390: the first two results in a CVec4 (its `and esp`)

## 0x00122500 Func_122500

m5s (7 forms, 11 holds): BLOCK_BORDER before the +0x1160 group, the record loop or the +0x1169 store, with the game's store order 36-44, with
this one 30: the three constants are then loaded after the zero stores.
FUNCTION: 0x00122500
Matches since m8s: the stores in the game's order with three BLOCK_BORDERs, the three constants read volatile (each border and
each volatile read is needed). The notes below are from before. (3 moved stores:`+0x1352 = 1` comes out first (game: just before +0x1160) and +0x1164 after the +0xCA0 records (game: before +0x1168); the +0xCA0 records as a 2-trip loop + the +0x1164 store after them keep the game's XMM numbers; writing +0x1352 first fixed the constant load order (15 -> 11); tried: +0x1352 at every tail position (before the loop 7, after it 18), +0x1164 at every position with +0x1352 first/after the call, zero in the record loop, float-array/struct views, flat stores; suspect: +0x1352/+0x1164 belong to a different store group (inline helper or other object view); esc156: a second driver site (the game's four all pass car = ESI, no constants): unchanged; esc278: +0x1352 just before +0x1160 (15) or before the record loop (13), plain source order with +0x1164 after +0xCB0 (34), chained `x1164 = xCB0 = xCA0 = 0.0f` (right-to-left gives the game's CA0, CB0, 1164 store order, but the zero's XMM0 is then reused for 0.2 and the three constants shift down: 34); the game keeps 0.2/60000/5000 in XMM1-3, loaded before the zero stores; best score 11)
First-time set-up of a car's physics body (car=ESI; boot, from Func_110280 / ResetNetState): the shared
rumble head at +0x200, the body reset, six default wheels and the inertia defaults.
esc326 class: store scheduling (+0x1352 and +0x1164 placement vs the hoisted XMM constant loads); not retried.
f38d (11, unchanged): +0x1352 just before +0x1160 with the rest as below 15 (the immediate store sinks behind
the four BL stores and the three constant loads lose their hoist); the game's store order written out 34; the
zero stores as a 2-trip loop before +0x1164 28; ONE record loop with the zero store inside (first, last, or
ascending offsets), +0x1164 / +0x1168 after it 23-25 (19 with +0x1352 first): the unrolled stores keep their
per-record order, so the game's CA0, CB0 pair is not one loop over whole records. The XMM numbers need the zero
live at the 0.2 load (zero XMM0, 0.2 XMM1, 60000 XMM2, 5000 XMM3), which only a +0x1164 store after the record
stores gives; the game then has that store ahead of them.

The six wheels at +0x820 (0xC0 each) and their damage slots at +0xCC8. m8s: the first and the last wheel are written
out, so the border (load of 29.0) and the constants of the +0xCA0 records can stand between their stores, as in the game.

## 0x00122710 Func_122710

esc66 (esc44 wrapper): called straight from Func_122830's aligned body, SCarPartFx::Func_1318F0's callee
PartProbeExtents 0x131780 lost EBX in the final link (tools/ebxhunt.py).

## 0x00122830 CVehicle::Func_122830

f5a: Func_122830 clears three floats from one zeroed XMM value (_mm_store_ss; was the helper ZeroVec3). As plain `= 0.0f`
stores VC shares ONE zero register between these and the 0.0f stores at the end of Func_122830, a web that spans the part
loop's calls and so is coloured after the short 9999.0f one (zero XMM1 / 9999 XMM0; the game XMM0 / XMM1, with the tail's
xorps at its first use). The game's two zeros are separate values.
h3d (18 holds, 15 more forms): other spellings of the record / slot / basis addresses and of the +0x1CC load: 18;
the basis through the re-read +0xCC4 81, the wheel source pointer named after Reset 24, +0x20C after ZeroVec3 31.
m5s: 6 reached (58 builds), not used because it is not 0: `__m128 zero = _mm_setzero_ps(); BLOCK_BORDER(still)` in front of the
first +0x20C store, then the three _mm_store_ss written out, puts the `def` reload after the xorps as in the game. Left: in the wheel
loop's pre-header the game has lea edi between the two spill stores. As written it comes after both; with an `int *wp` walker
started at +0x890 inside `if (count > 0) { .. do {} while }` it comes before both (also 6).
FUNCTION: 0x00122830 ?Func_122830@CVehicle@@
Matches since m8s: m5s's zero in front of a BLOCK_BORDER (12 -> 6) + the wheel loop with walked health and wheel
pointers in a guarded do-while (6 -> 0). The notes below are from before. (i4v 18 -> 12:the part record indexed at every use instead of a `rec` pointer; left: two loads / stores one step early (`[esp+0x18]` at +0x55, `[ebp+8]` at +0xFB). f5a 39 -> 18: ZeroVec3 for +0x1C0..+0x1C8 (above) fixes all 18
register rows and the tail xorps position, and the +0x20C store no longer needs its slot; left, 6 moved rows:
`mov ecx,[ebp+8]` (def, for the +0x1CC store) sits before the xorps in ours, after it in the game, and in both
loop pre-headers the game's `lea edi,[..]` comes before the last spill store, ours after. Tried, all 18: the
zero value declared before the +0x20C store, +0x20C through the slot again, ZeroVec3 by three references, the
+0x1C0 pointer taken before BindPartFx; worse: stores first then +0x20C 31, `_mm_set_ss(0.0f)` 42, a CVec4 zero
read as .x 38, the tail's thirteen zero stores through _mm_store_ss instead 28; no change at 39 before the
split: pointer-returning Zero3/Set3/Set4 helpers for the +0x490/+0xFF0/+0x1000 groups, a reference-returning
store of 9999, a 9999 local, a `still` local / `(float)0` / `0.0` for the three stores. Earlier, esc622 73 -> 45: the wheel pair through `int *wp =
&w+0x70` (the game's w+0x70 loop base; alone 65, with the next one 55), `+0x20C = 2` and the +0x1164/+0x1160
tail stores through named slots; left: zero in XMM1 / 9999 in XMM0 (game XMM0 / XMM1) everywhere, two spill
stores order; no effect: a 0x1C0 float pointer, a 9999 local, +0x116A slot; v[3] = 9999 95. History: p561 promoted draft from the disassembly; this=ESI, def and damage on the stack, ret 8; esc426 228 -> 77: the damage pointer +0xCC4 re-read at every use (never cached), the 0x490/0xFF0/0x1000 float groups through one pointer each (the game keeps the dead `add eax,0x490`), BindPartFx's args read from the members, the 0xE80 box through a pointer, Func_1318F0 stand-in defined in the harness; left: the wheel loop's base register is w+0x70 in the game (ours w+0x6C), the `+0x20C = 2` store scheduled before the 0x1C0 floats, the game returns `mov al,1` (bool return: MERGE ITEM, vehiclesim.h + 2 stand-ins), XMM0/XMM1 swap of 0 and 9999)
f38d (18, unchanged): all three differences are one independent instruction placed a slot earlier in the game:
both loop pre-headers set the record pointer (`lea edi`) before the LAST spilled induction store (wheel loop: the
+0xCC8 slot address; part loop: the dmg+0x180 basis pointer), and the xorps comes before the `def` reload. Tried:
part loop with m_basis stored before +0xB0 (33) or +0xBC first (43), the basis pointer as a local at the top of
the body, as `&((CMatrix *)(dmg + 0x180))[k]`, rec named after the ResetPartRecord call (all 18, same code); wheel
loop with the +0xCC8 store after the wp stores (33), before Reset (54) or last (48).
Binds the car to its definition (def: +0x40 the model data) and damage state: wheels, part records, the
part effects, the inertia box and the trail state.

m8s: the health and wheel pointers are walked, the damage record and its slot indexed; a do-while behind the test,
so the two pointers are set up behind the branch and the slot's address after them (the game's order)

the zero stands in front of the block border, so `def` is loaded after it (m5s: no C++ form found)

`struct SPartRec { char b[0xC0]; };`
the part records at +0xCE0, indexed at every use (i4v: 18 -> 12)

`float *f1164 = &CarField<float>(c, 0x1164);`
esc622: both through slots stay before +0x1168 (55 -> 45)

esc426: the damage pointer (+0xCC4) is re-read after every store through it (the game never caches it);
the float groups are written through one pointer each.

ClipTriangleAabb 0x1B0C00 (src/cg1/math/intersection.cpp), expanded in BoxContactTriangles: the game inlines it
there (three ClipPolyAxis calls, x / z / y slabs; its tmp[15] is the lowest frame slot) and keeps the real
function for its other callers. w52a: a TU-local __forceinline copy; the three calls written out in the loop
gave 475 only (frame order clip < tmp), the helper's own tmp is what puts tmp lowest.

## 0x00107950 BoxContactTriangles

h1d (65 holds, 13 forms): `return ClipPolyAxis(..)` in the clip helper, `if (n >= 3) {..}`, `i` declared outside: 65;
hit / count declared after the vectors 72 / 73 (both 92), swapped 67; unsigned i 69; `count == 0` test 82; the axis 0
through an exposed local 86. Left: the zero kept in EAX at the loop head.
h3d (65 holds; about 800 toggle combinations): best 60, with `return false` (not 0) in the first two exits of the clip
helper and `if (n == 0) continue;`; not used, the zero in EAX at the loop head stays.
FUNCTION: 0x00107950 ?BoxContactTriangles@@
(history: m10s 65 -> MATCH: a memset-made zero (`nil`) for `count`, the empty-list test and its return value, so that the constant 0
is no longer kept in EAX over the loop (46); the empty list returns at once and the do-while stands behind `if (!hit)`, which VC folds
but which keeps the later vector helpers out of line (without it 469); the no-hit exit shares the empty list's return through
`ret` (without it 1, one jump target). w57c 202 -> 65, insns 369 vs 373: no `tri` local, `list->m_4 + i * 0x40` re-read at each of the three uses (the game reloads list->m_4 after every call; the offset i*0x40 is then a strength-reduced IV in the slot [ebp-0x24] ranked above the list-pointer temp, and its init `mov [ebp-0x24],eax` lands after the zero-trip jle as in the game: 202 -> 91; `return hit` where the game reads the byte [ebp-1] (91 -> 88); `CVec4 dir; dir = TransformDirection(..)` (declare, then assign: the game copies the result out of the return slot [ebp-0x100], 88 -> 77); the box-space point `lp` is a reference to the function-level centroid `c` (one slot [ebp-0x20] for both, the game's), assigned after the call: 77 -> 65, and a separately declared `CVec4 lp; lp = ..` costs the frame (124). Left: the loop head keeps a zero in EAX (`jmp +0x65; xor eax,eax` before the loop top, `push eax` for ClipPolyAxis's axis 0, the tri pointer temp in ECX) where the game has `push 0` and EAX free for the pointer temp, and the clip-loop alignment pad that follows (+4 insns); explicit zero-trip guards (`if (list->m_0 > 0)`, `> i`) load m_0 first (90), declared offsets `int off` + `i++, off += 0x40` give a separate frame slot and a store before the jle (91); older, w52a 557 -> 202: ClipTriangleAabb expanded through a TU-local __forceinline helper; CVec4 mn/mx/c assigned (operator= = movaps) not copy-constructed (union copy = four int moves); `*push = sumN * t`; the true path nested inside `if (!(kVec4ZeroLenSq > LengthSq(sumN)))` with one trailing `return false` (the game's `ja` to a shared xor al,al + epilogue; a separate early return cloned the epilogue); the compares written `ay * dx < dy * ax` (the game evaluates the left operand first: register order); the inverse matrix is read through `(const CMatrix *)invp` at every use, a named `inv` local/reference made VC hoist and spill [ebx+0x10]; `hit`/`count` declared first (zero register EAX). Left (202): zero register / pointer homes in the entry (EAX/ECX/EDX rotated), the offset slot [ebp-0x24] vs ours [ebp-0x80] (game ranks the running list offset high), dir/lp return-slot reads (game reads [eax] after TransformDirection into [ebp-0x100] then copies), the *point store position; older: esc461 863 -> 571: the game's vector forms (.data CVec4 clip bounds g_boxClipMin/Max, movaps zero stores, operator+= sums, collisionhull.h Vec4Min/Vec4Max asm, operator*(float) centroid, matrix.h asm TransformDirection (dead) + TransformPoint in the loop, LengthSq, no early `m_0 < 1` return); harness carbody.clip.cpp now links the real ClipPolyAxis/ClipTriangleAabb (were unresolved). Left: the game inlines ClipTriangleAabb (three ClipPolyAxis calls, XMM6/XMM7 bounds); ours calls it (conv verdict flags it); hand-expanding the three calls gave 862 -> 859 on the old body, -inlT80+ is worse TU-wide (tsweep); the bounds init is int-copied in ours (movaps in the game); p561 draft from the disassembly; ten stack arguments, caller-pop)
Box against a gathered triangle list: each triangle is taken into the box's space (inv), clipped to the box
(ClipTriangleToBox's x/z/y slabs); a kept polygon adds its triangle normal (+0x30) to the normal sum, its
centroid (in world space through m) to the point sum, and its corners 1..n-1 to the min/max (a/b); surf is the
last kept triangle's surface. Out: the mean point, the normalised normal sum and the push-out along it, scaled
by the smallest face distance of the box along the local normal (at least 0.005). Returns the hit flag.

t4: no CONV_STACK pins on the ten pointer parameters (g17 rule 2: a pin escapes the pointee in the callers);
whole-program 571 -> 557 here and 0x126D40 455 -> 447

esc461: the game's vector forms throughout: the clip bounds are .data CVec4s (movaps), the zero
stores are movaps, the sums use operator+=, the bounds the collisionhull.h minps/maxps asm, the
centroid operator*(float), and the triangle normal / centroid go through the matrix.h asm transforms.

`CVec4 c;`
w57c: the centroid, and the box-space point after the loop (one slot)

w57c: no `tri` local: list->m_4 + i * 0x40 is re-read at each use

The crash-part tunables: a block of .data floats beside g_crashWheelLever (0x3EBF84), each read from memory
by Func_126D40 / Func_126520 (f39d: they were `static const float` stand-ins that fold into pool literals).

## 0x00126D40 CVehicle::Func_126D40

FUNCTION: 0x00126d40 ?Func_126D40@CVehicle@@QAEXH@Z (f35a 2 -> MATCH: the impulse is transformed in place like point and
pushv, and each kind arm writes axis.y itself (x, y, z per arm). VC merges the three identical y stores into the one store
after the join, but the frame order counts them: axis gets two more IL references and its slot (shared with v) ranks
before imp's four. With one `axis.y = 0.0f` after the arms the in-place form put imp before v/axis (16).
f34a 52 -> 2 notes: the game has five
CVec4 slots, pushv 0x10, point 0x20, v/axis 0x30, imp 0x40, normal/call temporaries/sum 0x50: the contact point and the push-out
are transformed IN PLACE (`point = TransformPoint(carInv, point)`: separate lp/lpush locals shared the return temporaries' slots
and cost a sixth slot, 52 -> 11), and v and imp are declared at function scope with the other out-vectors (block-scope imp in
place = last slot, 11; function-scope imp in place = before v/axis, 16; function scope with a separate limp = the right order, 2).
Tried for the last 2: imp in place with v reused as the axis (16), `sum = axis; sum += pushv` (16), in-place inline helpers (16),
limp at function scope (2), sum at function scope (no change); dropping one imp reference (diagnostic) gives the game's order,
so the game's imp has one IL reference fewer than our in-place form or v/axis one more.
w48e 447 -> 52: the game's four hinge-angle |.| are the x87 core/maths.h Abs() (`movss [esp+8]; fld; fabs; fstp`), not
fabsf (Abs alone 447 -> 479); the contact path is the fall-through (`if (hit) {..} else {hinge opening}`, the game's no-contact block
sits last); the part model pointer is re-read at each use, no `model` local (the game reloads [esi+0xCC0] in both arms); `sum` is one
addps; `kind` is an int widened from the byte (movzx eax / test eax); `axis` is left uninitialised (x/y/z written in the arms, the
game copies nothing from v: 130 -> 69); `ang` through a reference (the game stores at the join: 69 -> 52);
older: esc448 523 -> 455; draft from the disassembly;
this=ESI, part on the stack, ret 4)
esc448: Mw/Minv assigned from M with CMatrix::operator= (the game's 4 movaps loads, 8 stores): the copy-constructed
form was a `rep movsd`, whose ESI/EDI pushed `this` to EBX (conv now SAME). Left: the frame is 0x40 bigger
(0x158 vs 0x118: the game reuses a dead matrix's slots), so most rows are stack-slot/moved.
A broken (state 2) part of a crashed car against the gathered triangles: its box (model +0xEA0 + part*0x20) in
the part's world matrix (part matrix * car matrix). No contact: the hinge angle +0xB0 opens toward the part's
limit (model +0xAFC) by 5% of it per step. Contact: the part's contact impulse (e = 0.1) at the car-local point
adds torque to the part; the hinge angle closes by the angle the push-out turns the hinge axis (kind model
+0xADC: 0 = z, 1 = -z, else x; the component along the axis's own hinge is dropped), not past zero; an impulse
above 300 sets the part load (damage +0xF90) to 1000, so 0x123000 knocks the part off (DetachPart).

`static const float kBrokenPartKnockOffLoad = 1000.0f;`
0x003B16CC, the pool's (q37x: a name of the function leaves no constant in the file)

`CMatrix Mw, Minv;`
esc448: assigned with CMatrix::operator= (4 movaps each); copy-constructed = rep movsd

each arm writes the whole axis; VC merges the three y stores into one after the join (f35a)

## 0x00122270 PartIntegrate

h1d 148 -> MATCH (w52a 574 -> 148: packed SSE throughout): the momentum factors go to float locals first, then
_mm_mul_ps / _mm_load1_ps on them (three slots stored before the products: 148 -> 53); the matrix pointer is re-read
after Orthonormalise (46); the fields are read through CarField each time, not through CVec4 & locals, so the game's
reloads after the stores stay (29); x + y summed in a named vector before Vec4Add with z (4); one block-scoped result
per Mat3Mul call (0).
FUNCTION: 0x00122270 PartIntegrate
Integrates a part body: angular momentum +0x90 += (+0x80 += torque +0x70 * dt); spin +0xA0 = world inverse
inertia (+0x30 rows) * momentum; the basis rows of the part matrix turn by spin * dt, are orthonormalised, and
the world inertia is rebuilt as R * (local * R^T); torque and impulse are cleared.

g16 (g9 / g11 link-only form): Func_126520 0x126520 keeps its declared __stdcall in the game (car, part and dt
all pushed, ret 0xC, at its three call sites 0x11C21E / 0x11C6DE / 0x123763). Nothing in the image explains
that: no dword equals the address (g12), and `part` is used like a register parameter (first uses `lea
ecx,[eax+eax*2]`, a register index; no R2 reason), which LTCG passes in EAX for this body in the whole-program
link (in the unpinned harness it took car in EAX, esc465). So the declared convention is kept (R1) by something
the linker removed. With this pin and the one for CVehicle::Func_11AEF0 in vehicle/playercarphysics.cpp,
CPlayerCar::Func_11C490 0x11C490 MATCHes in the whole-program link. The harness driver has its own PIN_FUNC.

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`signed char g_crashSettleFrames = 5;`
0x003EBF88 (q31x: from playercarphysics.cpp)

`CVec4F g_vecZero4A3830(0.0f, 0.0f, 0.0f, 0.0f);`
0x004A3830 (q34x: a constructor with zeros, LTCG's block 0x4A1F70-0x4A4390)

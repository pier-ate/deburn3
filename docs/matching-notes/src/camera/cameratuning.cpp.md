# Matching notes: src/camera/cameratuning.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const char kCameraCfgDir[] = "../Export/ValueDB/Camera/";`
0x003A15DC (p5x: a constant array in the game)

## 0x00160840 InitSlot

`*down = 1.8f;`
0x003B03EC, the 1.8 of DoVehicleFire 0x181780 (q37x)

## 0x00160AD0 ClearSlot

w16b: one inlined three-float store per vector (the game's per-vector unit). With the 18 stores of an effect block
written out as plain `f[i] = k;` statements the scheduler hoists the Register argument pushes and `lea ebp` right
behind the first vector (250); with one SetVec3 per vector they sink between the vectors as in the game (0).

## 0x00161DE0 KfsLoadStep

FUNCTION: 0x00161de0
l4c 14 -> MATCH: a `found` flag instead of the repeated `i >= count` test, and the record's offset read in two equal
arms on `i < count`: that gives count EDI and rec EBP (EBP / EDI without it, 21 at best).
h18a 139 -> 14: the state switch in an inlined helper (its returns get their own epilogues,
buf is re-read from its stack home and EBP is pushed after the poll) and the count read through the record pointer.
Older (171 -> 139 as one function): the address pins, the poll through a file local, the hit handled after the loop.)

## 0x001622C0 __declspec

FUNCTION: 0x001622c0
esc519: `extern inline` (esc514/esc516): 0x1C09E0 spills XMM values across both its calls (a COMDAT).

## 0x00162350 __declspec

FUNCTION: 0x00162350 ?RecipExtent@CMoveSegment@@QBE?AUCVec4@@XZ
Per-axis reciprocal of the segment's extent (to - from); a near-zero extent gives FLT_MAX. A member (esc102):
both game call sites (0x1AFA8C, 0x1AFD91) set up the hidden return slot before `this`.
t3x: the inline copy: its two callers (0x1AF980, 0x1AFC90) keep no XMM register over the call.

## 0x00162440 Func_162440

FUNCTION: 0x00162440
esc536: MATCH (83 -> 26 -> 2 -> 0): the traffic count is read in the loop condition each pass (game
`movzx eax, byte [edi+0x649b30]; cmp ebx, eax` at the loop end), the box corners are one `CVec4 box[2]`
array (two named locals got swapped slots in any declaration order), and d is computed before the body
pointer is read.
True when `pos` lies inside (a margin of 1.5 around) the box of a car near it: the flow cars of
the same slot, any racer, or the traffic cars listed near racer `slot`.

## 0x00162A30 Place

The point on the key line nearest ctx: the key pair of h at idx is lerped by f between g_pickupState[4]
points into a line (a, b) (two BlendKeys, inlined), and ctx is projected onto it.
h1g: the table is read from the handle in both calls. VC merges the two m_tbl loads but then no longer merges the
m_idx loads behind them, and the game has exactly that; a `tbl` local merges both (0x162D70 38, 0x1632E0 68 vs 0 / 0).

## 0x00162A90 PlaceAt

esc481: built everywhere now (was B3_MVP || B3_FINAL_DRAFTS only; mvploop20 found it as a per-frame trap of the
race camera C_vt_003A9C28::V04 when stubbed). The convention is SAME (p=EAX, pos=ECX, lens/stream on the stack) and
Place 0x162A30 stays MATCH. The cause was the source order of pos's and stream's first uses (see the call below).
FUNCTION: 0x00162a90
h3g MATCH (79 -> 0): ext.x is built in place, one factor per statement, instead of a scalar hx (-72), and the ray runs
from the far corner back to the lens plane: seg[0] is the far end (-7). The old order was a behaviour bug (the hit
fraction was measured from the wrong end); f13b's missed difference rows were the swapped slots 0x50 / 0x60.
History: esc481 227 -> 188, conv SAME: the game keeps the matrix rows 2/3 in XMM4/XMM6
across WorldSectionAt and the dot reads them (ours reloads m.row[2]/[3] from the stack), 1.0 in XMM5, and pos/lens
in EDI/ESI (ours ESI/EDI); tried earlier (p534/esc471): range declared first/after ToMatrix, WorldSectionAt before
ToMatrix, pos dereferenced first, pos copied to a local; esc578 188 -> 187: `fov * 0.5f * pi/180` in one expression
was folded to one multiply by pi/360 (tools/datacheck.py --report FLOAT row), the half-fov is its own statement;
f13b 187 -> 79: (1) the driver's WorldSectionAt stand-in wrote sink globals; the game's 0x1AD4A0 only reads
(rocallee READONLY-WRITES), which is why the game keeps rows 2/3 in registers across the call: read-only
stand-in whose four float temporaries give the XMM0..3 clobber set (an __asm clobber helper counts as a
writer; without the clobbers SnapToGround 0x1630D0 / 0x1631E0 lose their MATCH); (2) ext.y / ext.z use the
l74 / l84 locals (they re-read lens); (3) `if (range != 1.0f) { .. return true; } return false;` is the
game's block order; (4) l70 is read before the dot and l74 / l84 after it (the game reuses row 2's XMM4
for l74).
Moves the pose forward along its view axis to the first surface the frustum's four corner rays hit: each
corner (half-extents from the lens fov/aspect at the lens distance) is cast `depth` along the view axis
through the world block under `pos`; the shortest accepted hit fraction moves the pose's position.

esc481: the stream index inside the call (the stdcall arguments are evaluated right to left, so pos is
used first and wins ECX; a separate `ws = &g_worldStreams[stream]` statement before it gave stream ECX).

`float halfFov = lens->m_6c * 0.5f;`
a separate statement: in one expression VC folds 0.5f * pi/180 (esc435)

## 0x00162D70 SubjectEye

FUNCTION: 0x00162d70 SubjectEye
h1g MATCH (64 -> 0): the whole difference was in the two inlined helpers (see BlendKeysInl / ProjectOnKeyLine).
Where a shot's eye sits: the live position, or (modes 1-3, not in a replay) that position projected
onto the key line of the subject's key object. Mode 1 reads the stored fraction, 2 and 3 score it.

## 0x001630D0 SnapToGround

FUNCTION: 0x001630d0
esc150: matched with FLT_MAX read from the .rdata constant 0x3B172C (defined outside LTCG, so the no-hit
compare is not folded and FLT_MAX stays in XMM4) and the stream indexed in each call (imul in place + lea).
Snaps a position to the ground: casts a 60 m vertical segment (30 above to 30 below) through the lighting
block holding it, taking the nearest hit ShotAllowed accepts; y moves by that distance.

## 0x001631E0 SnapToGroundShort

FUNCTION: 0x001631e0
esc150: matched as 0x1630D0 (FLT_MAX via g_k3B172C, g_worldStreams[stream] in each call).
The short variant of SnapToGroundShort: the segment runs from 5 m above the position down to it.

## 0x001632E0 KeyApply

FUNCTION: 0x001632e0
h1g MATCH (107 -> 0): BlendKeysInl / ProjectOnKeyLine as below BlendKeys, and no CONV_STACK on arg / ctx / idx (with
them the `lea edx,[ecx+eax]` of the key pair has its operands exchanged: 1).
h in EAX, f in XMM3; arg is the hidden return slot (a CVec4 *), returned in EAX.

## 0x00163440 BlendKeys

FUNCTION: 0x00163440 ?BlendKeys@@YA?AUCVec4@@GPAUCKeyIndex@@HM@Z
h1g MATCH (18 -> 0, after about 90 forms in earlier batches): the two points are copied into a CVec4 v[2] array
(v[0] first) once both indices are in locals and the point base has been read. Two named CVec4 locals (31) or
references (22) put the base in EDI and swap XMM0 / XMM1; v[1] first 4; index expressions inside the copies 27.
The point `t` of the way from key i to key i + 1 along end `base` (0 / 1) of the key line.

`CVec4 *p = v;`
written through a pointer: the callers read their members again after the call (0x15F5E0, k2p)

## 0x001634A0 RoadWalk

FUNCTION: 0x001634a0 (MATCH m4c, see the next lines. Before: h5a 60 unchanged: hill climb over both loops, segment and index read again at any use (same code); 59 with a `cum` pointer in each backward arm, not kept. h3g: 8 parameter orders of RoadWalk, 60 (current, and lane last) or 93-106. h1g (60 unchanged, 30 forms + 600 s permuter, 59 only with junk copies): forceinline step / length helpers, seg = &g_roadSegs[..] before i, a named next node (111), a length helper on the track pointer (136); XMM registers and both loops match (the old XMM0/XMM1 shift was the missing dist < 0 loop); left: i lives in CX (game DX), the backward loop's m_dist load is not hoisted above the i == 0 test, and the forward node path reuses no track register (game reloads seg->m_track); tried: n pointer, 16-bit seg temp, per-use node expressions (kept), hoisted m_dist local in the backward loop (CSEs the track, sends lane to the stack, 60->88), i declared before seg (same code); suspect: forward seg/i ECX<->EDX swap is a regalloc tie, backward m_dist hoist needs a shape that does not CSE m_track; best score 60; tried esc530 (backward loop only, differing lines 39 base): i read first, ternary len, `m_dist->m_cum`, `if (i != 0)` (41), a pointer local per arm (40), `&m_dist[i]` pointer with p[-2] / d[-1] (37, not kept: the m_dist hoist still missing), the pointer form in both loops (57); f9b (44 variants, none below 59): seg / i / len at function scope, either load order in either loop, an `int k = i` index, `d = m_dist` in the else arm only (71), reversed arms (70); the game's backward m_dist "hoist" is the two arms starting with the same two instructions (base in EDX in both, index in EBP), merged after register allocation: ours has the base in EBP and the index in EDX in the else arm, so nothing merges; a source-level hoist CSEs m_track, which the game reloads. NB the harness --show rows for this VA print the next function's window, use --dump RoadWalk to compare)
m4c 60 -> MATCH, three levers, all needed: equal arms on the segment in loop 1 (without them 21) and on the index in loop 2 (11), both l4c's,
and in loop 2 the track pointer read once through volatile in front of the `i == 0` test (39 without). The volatile read is
what keeps the later reads of m_track (the game loads it again for m_loops) while both arms use one m_dist in EDX.
Walks `dist` metres along a lane of the road graph from position *frac (0..1) of segment *idx of
*road. Forwards (dist > 0) whole segments are consumed by stepping to the next node, wrapping a
looped track or crossing onto the neighbouring road through the node's link for `lane`; backwards
(dist < 0) the same in reverse. The remainder moves *frac on.

i8p: no CONV_STACK pin on any pointer: they keep the stack without one, and a pin moves 0x15F5E0's locals (148 -> 103)

## 0x00163630 CKey::Hermite

esc25: the game convention (prev=ESI direct, next=ECX, m1=EAX, m0 loaded into EDX, ret slot=EDI) comes out exactly
when Hermite is a member of the *previous* key, declared `CVec4 CKey::Hermite(const CVec4 *m1, const CKey *next,
const CVec4 *m0, float t)` (R9: the call site sets up m0, next, m1 in that order; called `k->Hermite(&m1, &keys[i + 1],
&m0, t)`), with no CONV_STACK on m0 and m0 first used after m1 (rows filled 0, 1, 3, 2). As a member of *this* key the
first-declared candidate (this) is the one pushed out of EAX/ECX/EDX and lands in ESI. Still open: the row 2/3 store
order, HermiteBasis (0x162070) then takes the return slot on the stack (ours) instead of EAX, and PosAt 0x163C90 swaps
its m0/m1 stack slots (tried: local declaration orders, m1 computed first). Experiments: build/agent_esc25/c/.
p427_mix: enabled with that declaration (the harness stand-in is gone); see the FUNCTION line for what is left.
FUNCTION: 0x00163630 ?Hermite@CKey@@QAE?AUCVec4@@PBU2@PBU1@0M@Z
(MATCH since the ddc import; older note:) convention and body match except the 1.0 literal: ours hoists it into XMM5 before the matrix
copy-back, the game loads it into XMM0 just before the TransformVec4 call (so the v[] stores and the final w
differ in register). Tried: decl (m1,next,m0,t) -> m0/m1 registers swapped; decl (m0,next,m1,t) -> convention
right and PosAt 0x163C90 MATCH; basis local + g = basis; r assigned after declaration; v[] store order.
The cubic Hermite segment from this (the previous key) to *next with tangents m0/m1 at parameter t:
the geometry matrix (this, next, m0, m1) is run through the basis, then evaluated at (t^3, t^2, t, 1).
The result keeps w = 1.

PORT: o.w is never assigned in C; the game returns w = v[3] = 1 because o's w slot is v[3]'s (the
matching build does the same). `o.w = v[3];` is the portable form, but it loses this MATCH (2026-11-01).

## 0x00163870 CCamPathObj::BuildTangents

FUNCTION: 0x00163870 ?BuildTangents@CCamPathObj@@
esc392: both end keys in CKey::Tangent's MATCHing (esc337) form (`d *= 3.0f; q = d; r = DivSplat(q, dt);`
then the named 0.5 splat). esc396: the last key reads through an int index `j = m_964 - 1` (the game's
undistributed `lea ecx,[eax+eax*2-3]; shl ecx,4`) and stores through k[m_964 - 1] (the distributed
`[n*48+esi-0x20]`): two index forms of one element, 33 -> MATCH.
Fills the path's key tangents: interior keys from the unit directions to their neighbours, the end
keys from their one segment, then three smoothing passes.

## 0x00163A90 SmoothTangents

FUNCTION: 0x00163a90 ?SmoothTangents@@
f43a 179 -> MATCH: every estimate is CKey::Tangent's MATCHing statement form (0x163D60; BuildTangents' end
keys use it too): the tail written that way with the `int j` index (179 -> 119: the 3.0 / 0.5 loads now sit
above the loop guard and are reloaded behind the loop), the two loop estimates through the forceinline
TanEst (51; the same statements written out in the loop body 91, by-value __m128 parameters 152), and the
sum splat as its own `__m128 sv = _mm_load1_ps(&sum)` ahead of the prev store with the add inside the
divide (51 -> MATCH; DivSplat(ab, sum) adds before the splat).
(history: w49ah: still 179; the two splat-constant loads sit in the guard block in the game (before `mov ecx,1`, with the tail reloading them in swapped registers) and in the preheader after the `jle` in ours; the same loop as `int i = 1; while (i < n - 1) {..; i++}` 179; ours also enters the loop with `jmp head; pad` (the jmp over the pad: see 0x17F360); older: prologue, Tangent call and loop body now track the game (`prev = k->Tangent(0)` as a plain assignment, `* 3.0f` per fa/fb, `* 0.5f` then `* dt`); the 3.0/0.5 splat constants are hoisted above the loop guard in the game (xmm0/xmm2 loaded before `mov ecx,1`) but loaded inside the loop in ours, and the splat registers come out in another order; tried: prev copy-init vs assign vs temp, sum-first, b-before-a, scale-then-dt, named consts, count local, dt locals, tail ordering; suspect: the game hoists the two constants to the function head (a source shape that keeps them live across the guard); best score 183; esc413 183 -> 179: the two tail stores index k[path->m_964 - 1] / k[path->m_964 - 2] (the game re-reads m_964 for the last store and rebuilds n*48 for the first); tried esc413: non-const `float three/half` locals before the loop (183, propagated), `int n1 = m_964 - 1` for last (179, same); left: the game's tail stores 3.0 into the splat slot and loads last[-1].tan/dt BEFORE the subtract (like an inlined helper's arguments), and the head constants are live across the guard and reloaded after the loop = one value flowing to the tail; esc543: the three estimates through one forceinline helper `(Vec4Sub(p1, p0) * 3 / dt - tan) * 0.5` (179, same; the constants still load after the guard))
One smoothing pass: each interior tangent becomes the dt-weighted mean of the two one-sided Hermite
estimates; the new tangent of key i-1 is stored one step late.

## 0x00163D60 CKey::Tangent

FUNCTION: 0x00163d60
esc337 MATCH: the 0.5 splat is its own named float + _mm_load1_ps declared right after the divide
(gives the game's slot reuse with 3.0 and the early tangent load); history: (the game loads k[0].pos, k[1].pos and k[1].tan up front into xmm0/xmm2/xmm3, spills the 3.0 splat to [esp+8] before the subtract, and builds the 0.5 splat before the divide (ours after the subtract); the dt copy sits at [esp+0xc] in ours and [esp+8] in the game; tried: DivSplat forceinline, copy-first m1, vectors-up-front locals, d copy then -=, dt local early/late, r = (q-tan)*0.5 split, hoisted half/three locals, 14 variants in all; best kept = r-split with half_top ordering; suspect: the game's source computes the 0.5 scale or the tangent through a shared helper that hoists its operand loads, as BuildTangents 0x163870 does; esc265 (ddc's shape): `d *= 3.0f`, a copy q = d passed to DivSplat (without the copy 55), r assigned after declaration, `return r * 0.5f`: 55 -> 35; left: k[1].tan loaded late (the game loads it up front into xmm3) and the 0.5 splat/dt slots swapped; best score 35)

(q27x) Names for the camera editor of the developers, which the retail game does not have: nothing reads them.

# Matching notes: src/render/streaks.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000340E0 HEADER_INLINE

FUNCTION: 0x000340e0 ?LerpCall@@YA?AUCVec4@@ABU1@0M@Z
esc383 MATCH: the out-of-line Lerp is vec4.h's LerpCall (`inline __declspec(noinline)`, the direct form:
the asm names the reference parameters, which keeps them on the stack with the result slot in EAX and
reads [ebp+8]/[ebp+0xc] straight into ESI/EDI). Its 19 game call sites call LerpCall; the inlined sites
keep vec4.h's pointer-local Lerp (the direct form there loses 6 inlined MATCHes, esc175). Earlier forms:
esc380's dead `__asm mov eax, a/b` pin in Lerp (stack a/b but pa/pb copied out of the slots: 22); a
plain Lerp (a in ECX: 19); escaping &Lerp (cdecl, result slot pushed).
The ribbon draw (0x34130, 0x3465C) is the first module in link order that calls it. Also called by
hud_010 (0x542D0), hud/hudscore, hud/stylisedtext2d, C_vt_003AB530, C_vt_003AB500, carstats and C_vt_003AA0C4.

`CStreakVertex() {}`
(q34x) puts g_streakVerts into LTCG's block of start-up objects

(q34x) DrawList puts four vertices per segment here without a limit and a list of g_streakDefs holds up to 540 segments; with the 256 of until now more
than 64 wrote over what follows. (q35x) The object ends at 0x549230: from there on start-up code (0x261100-0x261CD0) fills this file's constants. That is
room for 3,580 segments of four vertices to the byte.

The uv pair is its own pointer argument, copied to a local before the store: written through `vtx` it
becomes the first induction variable of the segment loop instead of the last one (0x34130, h18b).

(a + (b - a) * t) in ONE expression. matching (m62x): core/maths.h's LerpF has two statements, which makes the temporaries' numbers in
0x34130 two higher: then mode 4's `lit.w * seg->v` loads seg->v first.

## 0x00034130 CStreak::DrawList

FUNCTION: 0x00034130 (m62x 29 -> MATCH, plain C++. Case 5: sin(2a) * inner is `(float)(cs * inner * sn * 2.0)`, a double product rounded into a float local in
front of off[0], and the FLOAT sum with outer stands behind off[1] (29 -> 9); case 4: StreakLerp in both size arms (9 -> 0). Notes from before: s3x 42 -> 29, 51 builds: the colour through a reference behind the fade. Left: case 5's x87 steps one place late against the vector stores (18 forms: one expression 49-76, the first product in front of off[0] puts both fmul right but a store in front of the fadd, 41), case 4's `lit.w * seg->v` operand order (6 forms, no effect). Dead locals: no effect; m14r unchanged, 3 forms: the alpha accumulated from fade, or in fade itself 42. m12r unchanged, 10 forms: a block border anywhere changes the frame, 557-603;m8r unchanged, 7 forms: double cast 64, equal arms on t 66; m4b unchanged, 25 forms: lobe * 2 after off[1] and t after off[2] also 42 (7 mnemonic rows for 10), references to vector operands 42-628; m2b: 42 holds, 11 volatile / ternary forms of the fade product and lobe. l1b: 42 holds; `lobe` split over other vector stores 54-81, seven more forms of the fade product 42 or 96. h18b 1020 -> 42, `this` now in EDI as in the game: (1) case 4's inner loop indexes g_streakVerts[n + k] (a separate colour pointer was an extra induction variable and moved every callee-saved register); (2) proj, world, q, pos, t, a at function scope; (3) an unnamed CVec4 per TransformDirection argument; (4) the vertex's uv pair through its own pointer; (5) SetVec3 for the corner vectors, each product right after its vector. Left: case 5's x87 `lobe` steps against the vector stores (scheduling, +0xa6e), and `colour.w * fade` at +0x12dc loads fade into a register first (12 forms, no effect). Older: h11b 1061 -> 1020: `sn * 1.4142135f` is a named local in cases 3 and 4 (the game loads +1.41421 only and subtracts from 0; the one-expression form folded to -1.41421, the constset row), case 5's t is computed in t itself. Tried with it (~420 climber builds, annealed): look per case (the game has three slots, 0x90 / 0x70 / 0x80), a function-wide angle, corner orders, scopes of t and r, k as double: no better. w48f (no change, 1061; not edited): conv `this` EDI vs EBX is a weight tie-break (regwebs.py: game this
w=10807 below seg/ESI 17872, ours this 391 above seg 344); the `L`-depth counts regwebs prints for the game (LLL, LLLL) come from the
backward `jmp T` of cases 5/2/3 (layout), not real loops; w46b (no change, 1061): the game's spin angle `a` (cases 1, 5, 3, 4: fstp/fld [esp+0xc], the loop's `a += 1.57`) is ONE function-wide variable at the lowest slot ([esp+0xc], 14 references); declaring `float a;` once beside `t` and assigning it in the four cases gives that slot (ours [esp+0xc] n=12) but scores 1132 (stack-slot rows 208 -> 314): the game's q CVec4 (cases 2/3: 8 `lea` + 2 stores + 1 load = 11 references, slot [esp+0x20]) outranks the float `t` (10), ours has q at 9 (7 lea + 2 st) and `t` above it, so t / q swap and the whole low frame shifts; the lead is two more references on q (none found that is not a dead store); conv: game `this` = EDI, ours EBX (allocation-order tie, w40a); tools: slotrefs.py tables of the game (xbedis dumps 4 KB per call: dump 0x35130 for the rest) vs `harness.py --dump`; older: w40a 1173 -> 1061(skeleton diff 423 -> 218): (1) cases 2/3 `q.y = pos.y / H * cam->viewWindowY` was reassociated to `viewWindowY / H * pos.y` (w39b): float locals qy = pos.y / H, qx = pos.x / W, then the multiplies (through the member q.y it was worse, 1176); (2) case 5 `sn * sn * cs * 2.0f` came out (cs*sn)*sn: `s2 = sn * sn; s2c = s2 * cs; u1.y = s2c * 2.0f`; (3) ONE function-wide `float t` is the third LerpCall argument of all five LerpCall sites (the two size arms, cases 5/2/3 and the burst loop): the game's six `movss [esp+0x30],xmm; mov ecx,[esp+0x30]; push` share one slot, ours made a high slot per site (1173 -> 1061, slot now 0x2c vs the game's 0x30); tried after it: case 5 `double t2 = cs*inner*sn; t = (float)(t2+t2+outer)` = the game's x87 chain (skeleton 218 -> 211) scores 1062 (kept the float form); left: the arm tails of 5/2/3 are still cross-jumped (game: T = the colour.w block sits after case 1's scale and cases 5/2/3 each have `lea ecx,[esp+0xe4]; call 0x328b0; jmp T`; ours merges the `lea ecx; call` into case 3's copy and T follows it), case 4's loop state lives in memory in the game ([esp+0x2c4] vertex, [0x2cc] count, [0x23c] rp) and in registers in ours; earlier w32d 1173 unchanged (skeleton diff 423 of 1989; case order 0,1,5,2,3,4 and the call sequence are the game's): case 5's k as the double expression `(float)(cs * inner * sn * 2.0 + outer)` (the game's x87 chain fld/fmul/fmul/fadd st,st/fadd/fstp) 1173 -> 1210 (skeleton 423 -> 414), reverted; the structural gap left is the arm tails: the game gives each of cases 5, 2, 3 its own `push eax; lea; lea; call operator*=; jmp 0x34A50`, ours cross-jumps the three into one shared tail (jmp to a block holding `lea ecx,[esp+0xe4]; call`), and the game's four ftol-free arms keep cs/sn in stack slots (fsin/fcos -> fstp [esp+0x2d0]/[0x2d8]); w13b 1645 -> 1173, frame now the game's 0x598, 996 insns vs 993: the three constant vectors are built in a block temp then assigned (`sq2 = t`: 4 movaps, not dword copies); near/far clip are CViewCamera fields (+0x84/+0x88: behaviour fix, they were read from the RwCamera) and the far clip re-reads g_graphicsManager.m_currentView; gx/gy and the inv window pair are CVec2 copies; `i < (unsigned)count` head/tail; nearRange/farRange before W/H; each Lerp arm has its own LerpCall (the game cross-jumps the shared size tail: k0/k1 locals loaded per arm); the fade is one asm min(min(a,b),c) (StreakMin3) tested `!(fade > 0.005f)`; world assigned after the two off[].x stores; StreakPackColour inline with FloatToInt in alpha,r,g,b order (cvttss2si, 1372 -> 1258); the quad's u,v go through a CVec2 temp and a dword copy (1258 -> 1173); tried and reverted: case 5's k as `(float)(cs * inner * sn * 2.0 + outer)` reproduces the game's x87 sequence (fld cs; fmul inner; fmul sn; fadd st,st; fadd outer; fstp) but scored 1205 (slots) vs 1173; left: stack slot layout (253 `!s` rows: e.g. gx 0x2e8 vs 0x290, view 0x39c vs 0x3ac, t/k float-arg temp at [esp+0x30] vs a high slot), case 2/3 q.y load order (ours loads cam+0x6c first), 6-pointer vertex induction vs ours 5; esc470: conv verdict now agrees: the ??_H vector constructor iterator call took count/ptr in EAX/ECX (ret 8) until harness/render/streaks.vctor.nogl.cpp gave it a native caller (stdcall, 4 pushes, ret 0x10, as the game): 1636 -> 1645 (two more pushes, kept as the right form); tried esc470 and reverted: q/v/look as per-case locals (1712, no unmerge), case 5's k written in the LerpCall argument (1655; the game computes `cs * inner * sn`, `fadd st0,st0`, `+ outer` on x87, ours stays SSE either way); left: case 2's q.y loads (game pos.y / H * cam->viewWindowY from locals, ours starts from [cam+0x6c]), seg in ESI vs our EBX. esc452: proj/world matrices declared then assigned (game 4 movaps each, ours had rep movsd) 1754 -> 1636. Convention: the game takes this in EDI (ret 4, list on the stack), our build keeps both on the stack (ret 8) and the 926-instruction body then differs everywhere (frame 0x534 vs 0x598); structure is the game's: the 14 operator=, 10 operator-, 5 Lerp, 5 Normalise, 3 TransformDirection, 3 Dot out-of-line calls and the case order 0,1,5,2,3,4 are reproduced; tried: driver call from a noinline helper with no aligned locals, Update's CVec4 moved to its own helper, hand-inlined operator*=(float) at cases 0/1 (frame 0x524 -> 0x534))

`CVec4 q, pos;`
function scope, as t and a: gives the game's low frame order (h18b)

`proj = STREAK_GM(CMatrix, 0x620);`
game: 4 movaps (assignment), not rep movsd (esc452)

`CVec4 &colour = segColour;`
s3x: through a reference `colour.w * fade` multiplies in xmm0 as the game does

`world = STREAK_GM(CMatrix, 0x500);`
game: 4 movaps (esc452)

`float lobe = (float)(cs * seg->inner * sn * 2.0);`
sin(2a) (m62x: 2.0 is a double, the sum with outer is float: x87)

`float qy = pos.y / H;`
one statement per operation: VC reassociates `a / b * c` (w39b)

## 0x00035740 CStreak::Init

FUNCTION: 0x00035740 (matches with the decompdecomp rewrite of the body (esc239); earlier notes: field sequence, switch and jump table right; game batches the four byte loads of each colour before the stores (our loads stay interleaved), re-reads this->def per group, stores zero(0x80) before one(0x70) before dir(0x90), copies def+0x44 with movss; tried: helper with pointer, per-group def local, float locals fwd/rev, store group permutations)
Sets up a streak (trail) effect from the definition table entry `defIndex`: allocates its two segment
lists, copies the colours (dimmed by 0.5, or 0.25 for dim definitions) and the shape parameters, and
picks the render mode from the definition's mode and second-list flag.

## 0x00035A80 CStreak::Update

FUNCTION: 0x00035a80  (MATCH i9b, see the end of this note; older: esc304: the ddc body's dead copy in the else branch (`tmp1 = max; tmp1.y = 1`) removed, max stored x, y, z in both branches: same score 23; the limit built by an inline helper returning max by value gives a real copy but in integer moves with max and limit's slots swapped (30-line diffs for `limit = `, `limit.v = .v`, copy-init, d declared first); writing the Dir stores as three statements (direct or through c0) loses the d.y re-read alias and scores 33; earlier: Normalise out of line via the driver's /d2:-inlT60; left: the game keeps max at esp+0x30 (shared with the minps temps and d) while ours coalesces max with limit at +0x20, and the game re-reads d.y for Dir()[2] after the Dir()[1] store (ours reuses XMM0, so pops schedule differently); tried: limit declared first, `CVec4 d; d = dir;` (kept: movaps copy), max in its own block, `const CVec4 &n = d` for the Dir stores, inline SetDir(float*, const CVec4&) helper (all score 33); best score 23)
f38m (23 holds, 16 forms): max in its own block with the copy (also with d declared at its use) 23: VC still
merges max with limit; `limit.v = max.v` 23, `_mm_load_ps(&max.x)` 30, copy-init 54, a member-wise copy 55, an
__m128 limit 171, max declared first / limit last 23; the Dir stores as three statements 33 with every one.
f42a 23 -> 19 (36 forms): `limit` and the colour statements in a block scope: the entry `push esi / push edi`
and the max.w store schedule as the game's; left 15 slot rows + the d.y reload. The game's frame: limit alone at
+0x20; max, Vec4Min's two `r` locals and d share +0x30. Ours now packs max, limit AND d at +0x20 (r at +0x30).
Same 19: limit as the local of a `static __forceinline` colour helper taking max by reference, max / d
declaration orders, d declared after the block or in a second block, max inside the block's parent block;
23: max / limit / d declared at first use with no block; 27: one scratch variable for max and the direction
(limit +0x30, r +0x40, frame 0x44); 43-47: a clamp-only helper, copy-initialised limit in the helper. The d.y
reload did not come back with the Dir stores as statements, through `const float *n = &d.x`, through a
`CVec4 *pd = &d` used for Normalise and the reads, or with Dir() re-read for [2] (19 each; `c0[2] = d.y` 28).
By-value CVec4 parameters do not compile (C2719).
h2f 19 -> 12: max.w stored in both arms (VC hoists it to the game's entry store) and `limit` declared at the top.
Left: 8 slot rows (max at +0x20 with limit, game +0x30) and the d.y reload. Same 12: max / limit / d in any
declaration order, d in its own block, max's block inside; 22: the Dir stores as statements; ~250 climber builds.
h8b (~290 forms, 12 holds): 6 scopes of max / limit / d x copy through a reference, a pointer or `.v` x max set by a
helper: all 12; limit from a ternary of by-value helpers 50-103, assigned per arm 34; the Dir stores by const reference 22.
h18b 12 -> 4: `max` is a local of each arm, copied into `limit` there (all slot rows gone: max +0x30, limit +0x20).
Left: the game loads d.y again for Dir()[2] (+0x15c); 14 forms of the two stores (pointer, index, m128_f32, local) keep one load.
i9b 4 -> 0, a behaviour bug: Dir()[2] is d.z, not d.y again. The game's second `movss xmm0,[esp+0x34]` stands behind
`pop edi`, so it is the next slot. All the notes above about a "reload of d.y" come from that misreading.
Per-frame set-up: the two colours (scaled, clamped, alpha 1) and the normalised direction.

## 0x00035C00 CStreak::AddSegment

FUNCTION: 0x00035c00
esc532: this=EAX, pos=EDX, colour on the stack (ret 0x24) comes from the callers: all three build pos
in an aligned CVec4 local, which limits AddSegment to two register params (R11); the driver calls it
from such a helper. The colour copy is one __m128 move made before the pos stores.
Adds a segment at the head of one of the streak's rings unless the last one is too recent
(`force` skips that check). Called by the car light-trail code (0x182072, 0x18249B, 0x182909).

`c.v = colour.v;`
esc532: one movaps copy (the game's), not four dword moves

## 0x00036220 CPlayerFlow::TestFlag

The trail memory's bump allocator (16-byte aligned start), inlined four times into CTrailPool::Init.
It works on the global itself, not on a local cursor: g_trailMemoryUsed's address is never taken, so
LTCG keeps it in a register across the four calls (f42c).

## 0x00036250 CTrailPool::Init

FUNCTION: 0x00036250
The game sums life[3]+life[1]+life[0]+life[2] whatever order the source uses (24 permutations
and three bracketings tried) and loads life before multiplying for rings 0, 1, 3 but not 2; the
operand order of `scale * life` has no effect. A loop form is not unrolled.
f42c (55 -> MATCH): the allocation is an inlined bump allocator on the global, the size its
argument (AllocTrailGroups above). A local cursor (`used`) loads the global early, takes EAX for
the size sums and rematerialises the last block's lea; with the helper the global's load sinks
below ring[3]'s life load and the last block stays in EBX across `add esi,eax`.
Splits the def's point budget over the four rings by weight (rounded up to whole groups) and
carves each ring's groups out of the shared trail memory, 16-byte aligned.

## 0x000365D0 CTrail::AddPoint

FUNCTION: 0x000365d0
(m11r 68 -> MATCH: the equal arms at the pool->current store, see there; pz before py, and pos.y read again for w, which
gives z the lower XMM register. The pool picked in two arms. h1f: the four vectors go through one
by-value setter, the game's `movaps xmm2,xmm0` for y = w in the plain arm.)
Emits one point into the next ring of the normal or big pool. A point that would hit the
ground (`height` above it, falling under the def's gravity) within the ring's lifetime gets its
bounce worked out now: w of the position holds the height at the bounce and w of the velocity
the damped vertical speed after it. Otherwise both w hold the plain y values.

m11r: 0 in the harness without these pins too, but the link needs them: without them the callers' pos / vel do
not escape and FxSpawnImpact 0x182920 goes 0 -> 96.

Four equal arms (m11r): the compares leave no instruction but count as uses, which ranks pool above pos and slot
for the callee-saved registers (the game: pool EBX, pos EBP, slot EDI, vel only later in EBX).

## 0x000380D0 AllocTrailMemory

FUNCTION: 0x000380d0
(esc245: the 0.6666667 scale is the .rdata object 0x386EF4 read through the incomplete array g_k386EF4[];
as a literal the two hoisted constants load in the other order. 1.0f stays a literal.)
Sizes and allocates the trail point memory: for every trail def, the points of its normal and big
pools are split over its four lifetimes; each point takes 48 trails * 0x24 bytes.

`float bigPoolScale = g_k386EF4[0];`
.rdata 0x386EF4 through an incomplete array (esc240/esc245)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`char g_trailMemory[0x1AC00];`
0x0047A270 (q34x: g_trailMemorySize, and the room up to the next object; until now 16 KB, so the trails wrote over what follows)

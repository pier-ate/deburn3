# Matching notes: src/ai/aiavoidance.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const float krInvMoveTime;`
(q35x) visible outside: aiavoidance.h's g_aiRiskScale

## 0x0016C370 CB3AIAvoidanceMap::GetFreeSpace

p5x: one name per function: these are the inline members GenerateTarget 0x16C4B0 calls (18 sites; the compiler keeps them out of line there).
m65x (found by m60x): the table entry in a local gives GenerateTarget one symbol more per call, which decides the order of its reloads
(20 without, 0 with).
FUNCTION: 0x0016c370 ?GetFreeSpace@CB3AIAvoidanceMap@@

## 0x0016C450 CB3AIAvoidance::Update

The car's position by value: the call argument's copy is made after the forward * speed product (i4a, 0x16C4B0).

m60x: the racer is turning: its planner (racer +0x1A00) knows the next corner (+0x1FC == 0) and follows it (+0x1F8 = 1 or 2). Three tests, each with a
result of its own: the compiler numbers one compare more per result, and those three numbers decide the operand order of the averages and of the two
side sums in GenerateTarget (30 -> 11; the code of the test itself is the same with one, two or three of them).

## 0x0016C4B0 CB3AIAvoidance::GenerateTarget

m5s (34 forms, 52 holds): equal arms on R / t2 / the width 56, loop shapes 52-177, the clamp's arguments 174, forms of the inverse 52-60.
m12s (10 builds, 52 holds): equal arms on m_441 (either read) / m_442 56, on m_440 63; m_490 read volatile 52, through a local 56.
m21s (19 forms, 52 holds): the reciprocal as a running product 56-60, on the members 242; R through a local 174-373; the m walk as for / while 173-177.
m47x (25 builds, 30 holds): the four operand orders (wl, wr, leftSum, rightSum) agree if the temporaries of the m_490 .. m_49c loads had numbers 2 lower
(mod 8); dead locals move only the reciprocal (15). The copy of owner before the 1AD0h product goes with the product in a local of its own (22) or in m_owner
read again (22, EBX / EDI exchanged). Compares turned round, helpers without a local, m_owner in a local at the top: 15-23 with 88 dead locals.
m53x (30 holds, 35 builds): the 15 hangs on ONE product, the reciprocal's (opsort.py --force 6e:27a:4ca): any 0x40 to 0x1E0 numbers more in front of it.
Accessors for the raw casts add none; `int n = m_b[i];` inside GetFreeSpace / GetCoverValue adds 0x20 with the same code (30), one chunk (0x20) more is
missing: on top of that form 8 dead locals do not open it (34), 14 do (15).
m60x (30 -> MATCH, 80 builds), three causes. 1. The class (number mod 4) of the pointer temporaries of the m_490 .. m_49c loads can be COUNTED: the head must
number three expressions more (IsTurning's three results; 30 -> 11). Out parameters, a switch, one or two bool helpers, zero stores in another order: 30-161.
2. `car` and `owner` of the clear-road arm set in front of the GetSpeed call (11 -> 2). 3. The averages read back from the members (the reloads of the right and
the left one) and the getters' local (the reload of `acc`), 2 -> 0 only together: 20 with one of them.
FUNCTION: 0x0016c4b0
(formerly not matching: t5x 52 -> 30 (50 builds): the last search is `if (..) while (..)` like the first one, and the car's position
comes from CarPosition() at the third place too; the EAX/ECX/EDX rotation is then the game's. About 120 or 285 symbols more in front (dead locals,
a measuring device) give 15, 810 of 810 instructions: the shared reciprocal's copy and the pad fall into place. Left then: the operand order of
leftSum / rightSum (temporary numbers of wl and wr) and the copy of the owner in front of `lea edx,[ebx+1AD0h]`. k1a unchanged, 141 generated forms of the side sums and the inverse length (52 or 56+); i4a 166 -> 52 (about 2,950 climbed forms): the car's position as a by-value
helper, the clear-road arm keeps &m_owner->m_car (set after GetSpeed in each arm, the owner behind it) and reads the
car through it once more after operator*, no `thr` / `lo` locals, `b` before `a`, and the two averages written as
divisions by n (VC makes the shared reciprocal; an `inv` local gave the wrong XMM order). Left: the reciprocal copied
before the first multiply (ours loads the sum and multiplies it), an EAX/ECX/EDX rotation, one owner copy. i2a 281 -> 166 (about 370 climbed forms): the min scan calls MinF on
both values, the free space spelled out at each use of the first search, minC reused after the scan, R before L,
`acc /= n * 8.0f` in place of a ratio local, the second search as an `if` around the while; older scores: h11a no change, 122 climbed forms; w51r 281 re-measured, no change (conv lines all SAME, 810 vs 805 insns, 70 stack-slot / 59 regalloc rows); w49m 281 unchanged (re-measured): the last `CVec4 pos` (the game's slot 0x30, shared with a dword; ours 0x50 above the 0x38/0x40 MMX Clamp qword temps, the game has them at 0x48/0x50) hoisted to function scope and assigned at the end (`CVec4 pos; ... pos = ..`) scores 313 and drops 9 instructions (796 vs the game's 810): not a slot lever here; the second-last diff rows: ours puts minC at 0x1c and mc at 0x24 where the game shares slot 8 for both; f26a 455 -> 281: the risk loop indexes m_a off the member at each use, no `idx` local (VC then walks a pointer over m_a and rebuilds the index, the game's `lea edi,[edi+esi+0x40]` / `lea ecx,[ebx+edi]`, count in a stack slot: 422 -> 294); L and R take the midpoint first and are clamped in place (`L = (i + j) / 2; L = Clamp(L, 1, 0xFF);`: the game's final L/R copies sit in the Clamp inputs' slots 0x48/0x50: 455 -> 422); `i = lo; prev = minFree` above the `t1 < 0` clamp and `if (i > lo)` (294 -> 281); neutral: minC reused for mc (alone 0, with the clamp form +21), `wl = m_490 * inv`, no `first` local in the min scan, `0.0f > t1`, a `risk` byte local (426), an idx counter stepped in the for header (430); left: the scale constants xmm3/xmm4 swap and its register rows, the else branch's &m_owner->m_car in EDI, the R copy two instructions early, slots. w29a 455 (no change): the call set equals the game's (16 FreeSpaceAt, 2 CoverValueAt, both out of line by the inline budget); the scale constants take xmm4/xmm3 (free/cover) vs the game's xmm3/xmm4 whatever the order of the first minFree/minC statements (swapped: 461, same registers); the game's L/R copies (read as bytes at the end) sit at its qword slots 0x48/0x50 (the Clamp `a` temps' slots), ours at 0x30/0x34 beside the Clamp results; minC shares the game's lowest slot with `mc`, ours with an int; stmtsweep (24 moves): none better; the else-branch `for (i = m_441; i >= m_441 + 4; i++)` is the game's dead loop (lea eax,[ebx+4]; cmp ebx,eax; jl skip), keep it; w9d 836 -> 455, frame 0x68 = the game's: the four scan loops are plain loops (`i--; break;` for the exit that steps back, the d <= hi8 arm as `else if (t > f) { if (!(f >= minFree)) break; continue; }` = the game's layout, the `!(f >= minFree)` form gives its comiss/jb), the m_490/m_494 averages and the two side sums are locals (wl, wr, leftSum before rightSum) computed before the risk loop like the game, the L arm is the fall-through (`if (!(R-conditions)) {L} else {R}`), the mc chain is one else-if chain in both branches (no guard, no goto), `lo` is re-read after the min scan, the done tail re-reads m_owner->m_car (no `car` local); remaining: the scale constants take xmm4/xmm3 where the game has xmm3/xmm4 (free/cover swapped; swapping the min-loop statements made it worse, 502), the spill slots sit 8 higher than the game's (qword Clamp temps are separate slots at 0x48/0x50 in the game), the risk loop is an index loop (a pointer walk with `risk - m_a` gives a second induction variable, 544/603), the else branch holds m_owner->m_car in EBX where the game keeps &m_owner->m_car in EDI and reloads it after the operator* call; tried: owner/p4a0 locals vs reloads, bool common flag vs goto-into-arm, ge flag vs f>=prev, goto exit tails, Lout/Rout copies (copy-propagated, no change), opaque GetSpeed stand-in (514); permuter candidate)
Picks the point the AI aims at from the map: finds how clear the channels around the racer are
(m_b = free space, m_c = cover value), then either heads for the best channel (clear road) or steers
to the wider side of the gap it is in (m_4ac 1 = left, 2 = right, 0x10 = none); m_460 is the target,
m_470 the direction to it, m_484 the time to reach it and m_488 the speed to ask for.

`if (IsTurning(m_owner))`
m60x: three helpers, see there

i2a: the free space is spelled out at each use (its scale constant then outranks the cover one)

the midpoint goes into L itself and is clamped in place: the game's final L copy sits in the slot of
the Clamp input (f26a, 455 -> 422 with R below)

m60x: both averages stay in the members and are read back from them below, no locals (their reloads then stand in the game's order)

`m_490 /= n;`
VC turns the two divisions by n into one reciprocal, as in the game (i4a)

indexed off the member at each use, no index local: VC then walks a pointer over m_a and rebuilds
the index from it like the game (f26a, 422 -> 294)

`minC = g_k3A2808;`
the same variable again: both share the game's lowest slot (i2a)

Each arm leaves the address of the owner's car pointer; the car is read again through it after the
operator* call (i4a: the game's `lea edi,[ebx+0x2440]` in both arms, then `mov edi,[edi]`).
m60x: both locals are set in front of the call, `car` first: `owner` then lives across the call, only EBX is left for it, and its copy
disappears (11 -> 2). Behind the call it took EAX.

`minC = g_k3A2808;`
i2a: the scan's minimum is reused, not a new local

## 0x0016D2F0 CB3AIAvoidanceMap::Update

LaneIsDriveable 0x173C40 expanded in place (n1x): node `node` of road segment `id` exists (0xFF = no link) and is no stop. As a loop's condition it gives
the game's lane walks, tested at the top, without dead assembler in the body.

m65x: as in aiplanner.cpp (m60x), for AIAddSweptBox 0x16D420: the game reads fields again behind ClearAhead 0x173C60, which writes nothing.
The compiler barrier says that and makes no code; no effect on behaviour. MATCH-only form.

AIAddSweptBox's walks are inlined helpers that work on their own copy of the (segment, node) pair and hand the result
out through pointers at the end, like KeyLookup 0x175570: that keeps the pair in stack slots while `dir` has ESI (i6a).

MATCH_VOLATILE (n1x), this one read: the game loads map->m_racer three times here (0x16D43B, 0x16D468, 0x16D47A); VC otherwise keeps the first load for
both arms (154). A compiler barrier in both arms (m65x) is joined above the compare and holds the comiss back (8); other shapes of this read or of
the arms' reads (another type, a reference, a by-value position, helpers with their own parameter) score 151 at best.

`while (LaneIsDriveable(id, at)) {`
n1x

Steps the pair along the road by `side` metres, at most 0x10 nodes, unless the node itself is not clear. k1a: `side` is the
caller's own parameter (the game counts it down in its stack slot), the subtraction is written in each arm, the count is a local.

`__m128 inv = _mm_div_ss(NormaliseOne(), len);`
q27x

n11x: CVec4::Length expanded in place. AIAddSweptBox computes the length of the vector to the edge and never uses it (0x16DEEE..0x16DF26). Called directly
there, Length is above the inliner's limit for a program of this size: it stays a call, and a call without a use goes away (141 in the whole-program link).

n1x: the lane's average vector to its left (0x1746F0) and to its right (0x174880) at `node`, expanded in the second half of AIAddSweptBox. The forward
vector is the helper's own local (stack slots counted backwards from the game's frame).

==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
address order; .bss in predicted name-hash order (docs/research/bss-order.md).
(q35x) aiavoidance.h's name for this file's krInvMoveTime (core/consts/movetime.h); it was a float of its own.

## 0x0016D420 AIAddSweptBox

n1x 259 -> 12 -> MATCH: the last 12 went with the dead assembler in the walks of AILaneLength 0x1742F0 (aiplanner.cpp): an exposed node there
makes it a memory writer for LTCG, and then the z extent of E0 (0x16E181) is loaded in front of `az * 0.3f`. What each step gave: one set of five vectors, the
forward vectors inside the lane helpers 259 -> 218; the fill loop on `lo` itself in both arms, map read plainly 163; t0 for both lengths of the first half 39;
E0's factors in locals, b.y before c.y 35; one volatile read at the start for the barrier in both arms 27; the second walk's lane 12.
m65x: a compiler barrier behind the walk's two ClearAhead calls (355 -> 313). The same barrier in SweepStep: first call no change, the two in its loop + 84.
FUNCTION: 0x0016d420 (MATCH n1x; history: 259 (m65x); 357 (m30s); m12s 368; k2a 484 -> 449 (~350 forms): d, cr, pt at function scope, b and c per block, d exposed, the cross
input of the second half in its own vector. With cr exposed too all five vector slots agree (d 0x20, cr 0x30, b 0x40, c 0x50, pt 0x60), but
cr is then loaded in front of d's store (463): cr needs one more reference that emits nothing. The scalar slots of the first half agree
with `id` / `n` declared inside the walk's loop (`while (!done) { id = ..; n = ..; if (id == 0xFF) ..`), 469 because n then is a 16-bit
spill and the track is not read again at the wrap test; `unsigned n` 483. b.Dot() for DotV(bn, ..) 485; k1a 640 -> 484 (~600 generated forms): SweepStep works on the caller's `side`, one subtraction per arm
through the full member path, the node count in a local; B summed in three statements. Left: the five vectors of each half are
d 0x20, cr 0x30, b 0x40, c 0x50, pt 0x60 in the game (ours permuted, ~93 slot rows), and the walk calls KeyNodeFlags at the loop head
and again in the arms 4 and 8 (copying that shape scores worse with the registers as they are); i7a 817 -> 640: SweepKey's walk as a `for` with the flags call in the increment, m_racer re-read as in the game, `map` read from its parameter slot at A and B; a flags call per arm (the game's shape) 1023+; i6a 960 -> 817, link 1014 -> 894 at the 825 form (about 1,100 generated forms): the walk, the two lane searches and the step loop as
inlined helpers on their own copies of (segment, node), handed out through pointers (rule in ltcg-matching.md: KeyLookup's shape); if / else
halves with their own vectors, short scopes for b and c, whose slots the square-root scratch then shares. The rows now align from end to end
(28 missing, 16 extra of 1174); most of the score is one displacement: frame 0x74 for 0x64, because ours needs a sixth scalar slot. Left: the
game keeps `map` in EDI at the start and reads map->m_racer again in each arm (ours keeps the racer), and in the first half has the node in EBX
and reads `map` from [ebp+8] (ours has map in EBX and the node in memory, which takes that sixth slot). Tried for it: seg / node / rn / map
exposed (874-1308), the start written through the out pointers (888-913). Older: i3a 993 -> 960, ~1,200 generated forms: the starting node as one conditional, its wrap through a helper
that writes the node by pointer, `node > 0` in the step loop, b normalised before c. Read off the game: `found` is an int kept across
the two racer walks (neg / sbb / inc), each walk is one helper that hands out the node reached, then a plain if / else of the two
halves; written that way it aligns better but scores 970-1141 (node and seg stay in registers). h16a 1082 -> 993, link 1060 -> 1050: AILanePoint's driver stand-in no longer pins `out`
(1046), one set of vectors for both halves (every declaration order gives 1007). Not kept: Normalise() for b and c in the
second half, 994 here but 1307 in the whole-program link, which calls it. Worse:
`unsigned short node` 1262, the walk as while / for (;;) 1321; h12a 1092 -> 1082: E0 / E1 weight the cosines first, `(z extent) * (az * 0.3f)` (0x16DA90,
0x16E19C, 0x16E2E7; another rounding than `z * az * 0.3f`). Read off the game, not yet reached: ONE set of five vectors for
both halves (d 0x20, cr 0x30, b 0x40, c 0x50, pt 0x60, frame 0x64) and five scalars [esp+0xc..0x1c], node [esp+0xc] / seg
[esp+0x10] in memory during the walk with dir in ESI. An inlined walk helper (seg by value, `unsigned short *at`,
build/agent_h12a/p16e.best) gives the walk's registers but adds two spilled copies: 1079 with the E0 / E1 change in it; h11a 1252 -> 1092 (~310 climbed forms): each half (Common / NonCommon) has its own five
vectors, declaration order, Vec4Sub for the first difference; the Normalise of `cr` in the second half expanded (whole-program
link 1397 -> 1267 by itself); w48d 1252 unchanged, nothing edited (re-measured, orig 1174 insns / ours 1156): the first rows show a register-home difference rather than a structure one: the game keeps `map` in EDI from the prologue (`mov edi,[ebp+8]`) and reloads map->m_racer ([edi+0x454]) three separate times (for seg, in the side > 0 arm after the ftol2 call, and in the else arm), while ours loads it once into ESI (CSE'd) and keeps map in memory until later; the else arm's reload is not killed by any store or call in the game, so the original's source reached it in a form the optimiser did not CSE (not found; a `racer` local or a repeated `map->m_racer->` chain both fold to one load here); t10 1267 -> 1252 (harness/ai/aiavoidance.sweep.cpp: the CRoadSeg::Point stand-in took node in ECX where the game has EAX, and the Func1746F0 stand-in then had `this` on the stack instead of ECX; the first use `g_sinkSweep2 = (int)node / g_sinkSweep` (idiv wants the dividend in EAX) puts node in EAX: both stand-ins conv SAME); w32d 1267 unchanged, nothing edited: the structure already agrees (same call sequence of 33 calls in the same order: 0x174050/0x173c60 walks, 0x1746f0, Normalise, 0x1748d0 SegLength x2/x3, 0x174740, 0x174880, 0x175390 AILanePoint, 0x1742f0 AILaneLength x4; the three SweepFill loop copies: the game has the same two ftol2 copies (0x16E3D0 / 0x16E510) in its A > B / else arms plus the first (int) at 0x16D463, 1174 vs 1156 insns); the skeleton diff of 588 is local differences inside blocks (the walk loops' g_roadSegs[id] indexing `movzx edi,al; shl edi,3` vs ours lea-based, the Common path's Dot/Abs rows scheduled after the SegLength calls); w14a 1294 -> 1267 (the tail's Point output goes through `d` (dead there) before the cross into cr; the sqrt scratch stays unshared, frame 0x74: see docs/research/batches/w14a.md); w13d 1431 -> 1294 (frame 0x74 vs the game's 0x64: the sqrtss temp of the three inline Normalise/Length sites has its own slot where the game puts it in the dead b/c slot): (1) the first two chain walks read `id` as `unsigned` (the game zero-extends it in a register: 1382 -> 1327 for the first walk, -33 for the second; the Common walk and the StepLink / step-loop ids stay `unsigned char`, `unsigned` there cost +70..+170); (2) node is `unsigned` and the f&1 / f&2 arms are CRoadSeg::StepLink expanded in place on `(unsigned short *)&node` (SweepStepLink: node lives in [esp+0xC] like the game; with the next change 1431 -> 1457, frame 0x84); (3) the non-common tail keeps the normalised b/c in __m128 locals (NormalisedV/DotV, no store back to b/c) 1457 -> 1381; (4) the Fill arms are `if (A > B) {E0+A, B-E1} else {E1+B, A-E0}` (1382 -> 1373); (5) the second chain walk re-reads `rl2->m_track->m_nodes[map->m_racer->m_seg]` for id; (6) `if (f == 0) break; if (++iter == 0x80) break;` and `side -= node == 0 ? ..` (permuter, neutral-better); the Common block now precedes the non-common one in the source (neutral); tried and worse: b/c copies (`CVec4 bn = b`: frame 0x84, 1528), per-path b/c locals (0x84), `NormalisedV` taking the CVec4 and using n.v as the sqrt scratch (1413), a bool SweepStepLink(&seg, &node) (1488), NormalisedV in the Common path (1589: the game calls 0x11640 there); w7d 1719 -> 1431: (1) the s-vs-half test is `if (s > m_444 * 0.5f) {else-arm} else {..}`: the game lays the s > half arm (AILanePoint side 1) out as the fall-through, ours had the two arms swapped (1719 -> 1493); (2) the Common path computes A = (acc + t0) - m_44c right after the acc loop, before the Point/AILaneRight calls (1493 -> 1431); (3) `s = d.Dot(cr)` straight on cr (the __m128 dirA copy changed nothing); harness: AILanePoint stand-in clobbers XMM0 only (game, tools/xmmclobber.py), no score change. Evidence the game's node/seg/rn are address-taken memory objects (node [esp+0xC], seg [esp+0x10], rn [esp+0x14], 32-bit stores, a reload right after each store, `cmp word [esp+0xC],0`): the f&1/f&2 arms are probably CRoadSeg::StepLink (0x175020: `s = seg->StepLink(link, &node)`, null = break, *node written only after ClearAhead succeeds) expanded in place and the walk is KeyLookupSeg 0x1756E0's body: a static __forceinline StepLink copy taking (unsigned short *)&node with `unsigned node` puts node in [esp+0xC] like the game but scored 1463 (kept out: 1431 is better; also tried &seg through a bool helper 1481, node as plain unsigned 1755, escape store of &node 1830). Earlier: esc231: the span clamps in the game's form (`hi = (int)(..) + 0x80; if (hi >= 0)`, `lo = (int)(..) + 0x80; if (lo < 0x100) { lo--; hi++; .. if (hi >= 0x100) hi = 0xFF; }`; fieldcheck IMM rows cmp 0x100 / add 0x80) 1789 -> 1745; a shift-pinned KeyNodeFlags stand-in (node as the shift count) put node on the stack (1753), reverted; best score 1745. Earlier: semantics follow the original (1066 vs 1074 instructions) but the frame is 0x94 vs 0x64 (extra CVec4 spill slots) and the walk loop keeps node/seg in registers where the game keeps them in stack slots (esp+0xC/0x10) with dir in ESI; tried: __m128 dirA instead of a CVec4 copy, .v assignments instead of CVec4 operator=, _mm_sub_ps for the differences, volatile node (worse); not tried: node as unsigned int with 16-bit casts, per-site Normalise inlining (game calls 0x11640 out of line in the Common path and the s>half arm only); permuter candidate; esc166: the node walk is now the esc164 do-while (`do { f = KeyNodeFlags(); if (f == 0 || ...) break; ... } while (f != 0);`), unrotated like the game's (the for(;;) peeled the call); score 1936 -> 1945 because the game sets up the call's arguments in a shared latch block (node/seg reloaded from stack slots) and ours at the loop head; also KeyNodeFlags' stand-in takes node in EAX in our build (game ECX; a `<<= node` use sent every arg to the stack, reverted); three more unrotated `while (id != 0xFF)` loops (+0x2A2, +0x350, +0x4D5) are not converted: their bottom test cannot be folded from an in-body exit; esc171: they are done-flag loops (`bool done = false; while (!done) { if (id == 0xFF) done = true; else {..} }`) with &g_roadSegs[id] taken after the ClearAhead test: 1945 -> 1789 (done-flag alone 1837, late address alone 1953))
Adds the box swept by a car (the two world rows p0/p1, at0/at1 the matching directions, `box` its two corner
rows) to the map's channels: finds the road node holding p0 (walking the lanes from the racer node), turns
p0/p1 into offsets along the road, and lowers the free-space (m_b, with its kind in m_a) and cover (m_c)
of every channel between them. `side` > 0 starts that many metres behind the racer node.

n1x: one set of five vectors for both halves, as the game's frame has it (15, 10, 7, 7 and 6 references: d 0x20, cr 0x30, b 0x40, c 0x50, pt 0x60).

`CB3AIAvoidanceMap *const &mapRef = map;`
m30s: the walk reads `map` through a reference (n1x: map itself 113, one symbol number fewer)

n1x: `found ? lane :` is decided here (found is 0) and makes no code. Without it the lane is a one-use temporary and takes a step of the
scratch register ring (0x16D744..0x16D764: 15).

`while (LaneIsDriveable(id, n)) {`
n1x

h12a: the weights belong to the cosines (0x16DA85..0x16DAA5), not to the finished products.

`t0 = 0.0f;`
n1x: t0 again, no second variable: then both sums have the game's operand order (163 -> 39)

`cr.v = NormalisedV(cr.v);`
h11a: expanded in the game (0x16DD57..), the other four are calls; the whole-program link called it

`CVec4 edge, right;`
n1x: this arm's own pair

`LengthV(right);`
n11x: the game drops the result too

`float wz = az * 0.3f, ez = box[0].z - box[1].z, wx = ax * 0.5f, ex = box[0].x - box[1].x;`
n1x

`t1 = 0.0f;`
t1 here, t0 at the same place of the first half (n1x: t0 here too 3)

Lowers the free-space and cover values of the channels between the two ends. n1x: as in AddSpan 0x16F400, `lo` itself is the index and the loop stands
in both arms: a helper's parameter or a second variable gives lo and hi each other's register (240 -> 163).

## 0x0016E5E0 CB3AIAvoidanceMap::AddBox

FUNCTION: 0x0016e5e0 (MATCH h2a, 43 -> 0: the last tail reads the car's position through a by-value getter (22); the crashing tail moves `end` in place and builds `start` last from a saved __m128; before that: h1a 80 -> 43: the racer row's address taken first and copied after start / end, one function-scope toBox for both tails (the game's frame 0x58), start before the time step, the time step read from the tuning at both uses; left: start's copy stored after the first pushes, half in XMM2, the box push; worse: tail through a pointer local 171, carPos shared 143, `CVec4 start = *pos` 135; the permuter's 39 truncates a float through int (wrong); esc467 1040 (stub) -> 96 with the real body, CheckTraffic 0x16EA40 and AddTrafficCars
still MATCH: m_racer->m_car re-read per use, `racecar` a bool the game reads as a byte (CONV_EXPOSE: re-loaded into
CL, not cached in BL), `pos = &m->row[3]` its own pointer (EDI) beside m (EBX), so `this` stays in ESI; maths.h MaxF
for the clamps (asm maxss through slots), `dir(diff.v)` / `start(pos->v)` vector copies, `v * t` (operator* load1).
Left: frame 0x48 vs 0x58 (the game's crashing block keeps start in its own slot above end/toBox) and the crashing
block's schedule (the game loads dt and pos before copying carPos); tried: start/end before carPos (156, v in EBX),
split += (neutral). Earlier: mvploop63 draft; 0x16E910 is its own tail block, not a separate function.)
esc60: CheckTraffic's loop counter moves because this body takes `this` in EDI, not the game's ESI. The game
keeps m in EBX and &m->row[3] in EDI, re-reads m_racer->m_car into scratch registers, and calls 0x2C0D0
(twice) and 0x13C60 out of line. Ours caches car (in EBX) and puts m in ESI. Re-reading m_racer->m_car alone
did not move `this` (frame 0x38 vs the game's 0x58). The body needs matching work. build/agent_esc60/ai.
Adds one car (racecar or traffic) to the racer's avoidance map as a box swept along the closing direction:
rel = our velocity - its velocity (normalised; the racer's forward row when tiny), dir/dist = from the map origin
to the car. A crashing racecar adds the box from where it is to where it will be in dtBetweenEndVehicle; any
other car adds it at its position, with the time (m_b, "free space") and distance (cover) it will take to reach.

`CVec4 toBox;`
one variable for both tails: its own slot (h1a)

`const CVec4 *racerPos = &car->m_matrix->row[3];`
address first, copied after end (h1a)

end starts as the position and is moved in place; start is built last from the saved position (h2a)

## 0x0016EC70 CB3AIAvoidanceMap::CheckCrashingTraffic

w49ak (122, unchanged): tried, all worse: no r0 local (`m_racer->` at both uses: the head loads matrix then racer as the game, 208 overall:
the rest regalloc moves), `pos` row loaded before `m1.row[2]` (197), `q` declared after `v0` (127: the game's q copy is interleaved with the
cover/e splats but ours keeps row 3 sunk to the add either way). Row 3 (`pos`) is the one load the game issues with rows 0-2 and keeps in XMM1
(addps xmm1, xmm7 = pos + v0, v0 in XMM7 copied from vel in XMM0); ours reloads it from [eax+0x30] after v0.
h2a (about 600 forms on the last block): all of it now runs in the game's order; what is left is one XMM rotation (game: cover XMM3, dt XMM4,
rows 0-1 XMM5 / XMM6, v0 XMM7; ours rows 4 / 5, cover 6, dt 7, v0 3), rows 2 / 3 loaded in the other order, and the head's racer load one
row early. `m1.row[i].v = cm->row[i].v; m2.row[i].v = m1.row[i].v` gives the game's XMM homes, but stores m1's rows 0-1 at once.
m3s: 34 -> 28 found, not used: equal arms on the time step taken off `cover` (`r ? step : step`) give rows 0-1 their XMM5 / XMM6;
cover then sits in XMM4 (game XMM3) and the step in XMM7 (XMM4). 29 forms; arms on any other operand change nothing.
m7s (12 builds): equal arms on whole statements (cover's division, its subtraction, the clamp, `e`), with or without that form: 45-124.
m13s 34 unchanged (30 builds): equal arms on `cover > m_dtBetweenEndVehicle` round `cover = cover - dt * 0.5f` score 47 but give dt / right / up
the game's XMM4 / 5 / 6; then cover is in XMM7 for XMM3 and the first corner in XMM3 for XMM7.
t7x 179 -> 26 (31 builds; every instruction now): the two matrices are whole copies (`m1 = *car->m_matrix; .. m2 = m1;`), row 3 taken out of m1 first,
both row 3 sums behind the racer position.
m47x 26 -> 0, plain C++: (1) m1's row 3 in ONE expression with the product inside, in front of `m2 = m1`: the product is then no named value (web, key 256)
but a temporary, which gets its register last (XMM7), and one matrix row goes through memory as in the game (26 -> 2). `vel * cover` (operator*) stays a
web (26). (2) The matrix pointer in a local with BOTH uses, in front of the racer's: a single-use local is moved to its use (2), two uses keep its place.
FUNCTION: 0x0016ec70 (MATCH, m47x; history: before t7x: k1a 34 unchanged, 1,290 generated forms of the matrix block, `rel` and `cover`. h15a, link score 179: ai/aiplanner's real bodies called from AIAddSweptBox 0x16D420 (0x173C60, 0x174050,
0x1742F0, ..) let LTCG see that the row pointers do not escape, which moves the racer position's read (TU alone in the link: 81);
it hangs on 0x16D420's body. h5a 34 unchanged: hill climb over statement orders and the forms of the last block. h2a 122 -> 34: the racer car's position through FlowCarPosition (116), the time step read from the tuning at
each use (106), then both steps and the racer position computed before the first row 3 add, and row 3 read before the m1.row[2] store (34).
h1a 122 unchanged: AddBox's row-address-first form 174-177, every row through matrix locals 141; w49ac 208 -> 122: `CAIAvoidRacer *r0 = m_racer` read into a local at the top of the body (the rel computation and the zero-length fallback use r0), then a second `r = m_racer` before `dir` (the game's racer load sits in EAX right after car->m_matrix, and re-read into EBX after the NormaliseLength call): the first half of the loop now matches row for row; one local used for both = this in EBX (conv DIFF, 148); `cm` at the top of the body = 204 (this in EBX); fwd temp / dt before dist / m2 rows from m1: no change or worse; left: dt/cover XMM homes (game xmm4/xmm3, ours xmm7/xmm2: the allocator gives the rows (right/up/row2: 3 refs each) xmm4-6 before dt), the game loads row 3 with the three other rows and keeps it in xmm1 (ours sinks the load) and stores m1/m2 rows 0-1 after the pushes in xmm5/xmm6; earlier: the game keeps len/cover in stack slots ([esp+0x10]/[esp+0x14]) and holds the car matrix rows in xmm5/xmm6, storing rows 0-1 of both matrices only after the pushes, with row 2 stored early; this build keeps len/cover in XMM registers and orders the matrix copies/spills differently (frame size 0xF8 and the 0x28-byte callee-pop call match); tried: member-wise row copies, CMatrix copy-construct, rcar local first, copy2; esc436 295 -> 223: `dir.v = r->m_1af0.v` (the game's movaps copy; `CVec4 dir = ..` is the dword copy-ctor), m1 rows copied with .v and m2 rows 0-2 read from m1 (the game forwards m1's registers), m1.row[3] += v0 in place, dt read once into a local (game xmm4); left: the game stores m1/m2 rows 0-1 only after the pushes and m1.row[2] early (only the address-taken rows go to memory early), ours stores all m1 rows at once; tried: m2 copies before q/v0 (235), vel as a .v local (229); f13b 223 -> 208: the game keeps rows 0-1 only in XMM5/XMM6 and stores them into m1 and m2 last (after the pushes), stores m1.row[2] at once and reloads it for m2.row[2], and loads car->m_vel once: rows 0-1 and row 3 as named locals (right/up/pos), vel as a .v local, m1/m2 rows 0-1 written after s2; this also gives the game's rel/d/dir slots 0x60/0x50/0x70. Left: the game loads row 3 with the other rows (ours sinks the load to the add), which leaves it no free register for row 2 (hence its reload from m1), dt in XMM4/cover in XMM3 (ours XMM7/XMM2), our m1 rows 0-1 stores land before the pushes; `m1.row[3].v = cm->row[3].v; m1.row[3] += v0` loads row 3 early but stores it twice and reloads dt (223), `m2.row[2] = m1.row[2]` through operator= same 208)
For every flow car that would cross the racer's path soon: the car's velocity relative to the racer gives
the time until they meet (`cover`, 0 when already within 12 m), and the box swept by the car's matrix over
the next stretch (from `cover` to `cover` + the end-vehicle time) is added to the map.

`const CMatrix *cm = car->m_matrix;`
(m47x) used twice, in front of r0

A block of its own from here: it gives rel / d / dir / m1 the game's stack slots (77 -> 34, h2a).

`m1.row[3].v = _mm_add_ps(pos.v, _mm_mul_ps(vel.v, _mm_load1_ps(&t)));`
(m47x) one expression, no named product

## 0x0016F000 AIFindBestChannel

FUNCTION: 0x0016f000 (perm2 MATCH: the permuter's extra parentheses around b's first cast, `((float)((i - lo) * 2))`,
gave the game's `lea ebp,[ecx+eax]`. Before: esc556: 226 -> 1 by the hoisted-constant register order (game xmm4=0.2,
xmm5=8/255, xmm6=1/128 = w and w*=k written before a): w, w *= k, a, b; the frame now matches too. Left: one
operand order, `lea ebp,[ecx+eax]` (game) vs `[eax+ecx]` for i+1 in the second unrolled copy; tried esc556:
a = i/128.0f, i declared outside the loop, a hi-3 end local (all 1). Older: esc451: 563 -> 226 by the game's statement order in the loop: the five-byte
sum first, then a, w = sum*0.2, b, w *= 8/255, then both clamps (best/pick now live in [esp+0x10]/[esp+0x18]
as in the game); left: our scheduler hoists b's cvtsi2ss/divss above the sum's adds (the game computes it after
w), and the frame is 4 bytes bigger (0x28 vs 0x24, hi-3 at [esp+0x34] vs 0x30). Tried esc451: score = b*w*a
(no change: same code), the a clamp before b (479). Older note: the game keeps
best score and pick in stack slots with xmm0/xmm3-xmm7 holding constants (2.0 reloaded per use), pushes ebx/ebp/esi/edi at entry and loads the map into EDI; this build keeps best in a register and shrink-wraps; tried: volatile best, clamp forms (>0xFF vs >=0x100), separate w = sum*0.2f; w *= k)
Picks the channel the AI should aim at: every channel between the two risk-scale edges of the map
(0 and m_444, shifted by m_44c) is scored by how free its neighbourhood is (five samples of the free
space byte), weighted by a triangle over the map and a triangle over the span; the best score wins.

## 0x0016F6C0 CB3AIAvoidanceMap::CheckNoGoZones

FUNCTION: 0x0016f6c0 (MATCH h1a, 191 -> 0)
h1a: no node pointer locals anywhere (each field through seg->m_track->m_nodes[..], id read before next: 191 ->
145 with the kind-4 walks as for(;;), 99 with their done-flag form), then the second kind-4 walk's node index in
a local instead of m_racer->m_seg twice (99 -> 0).
(Attempts before h1a, for the record: f42n 201 -> 191 (stmtsweep: the second walk's start reads nx = m_next[1] before id = m_seg[1]); f19a 213 -> 201: the second walk's start as two reads through seg->Node(node) (`id = seg->Node(node)->m_seg[1]; nx = seg->Node(node)->m_next[1];`, no nd pointer): the game re-reads seg->m_track there and reads id through the folded address before it forms the pointer; the same two-read form in the kind-5 latches is worse (250 with a `next` temporary, 209 with the start form too), `n2 = s->Node(nx)` in the latches changes nothing; left as before: the latches' `lea ecx,[eax+edi]` and the kind-4 walks' registers; w25a 213 unchanged; tried (all 213 or worse): n2 declared once at function scope, the kind-5 latches re-reading through `nd` instead of `n2`, `id` read before `nx` in the latch (261); the second pass's kind-5 walk start is where the game re-reads seg->m_track after the wrap join (`mov eax,[ecx+4]`) while ours keeps the track in ECX across it, and the game's kind-5 latch uses `lea ecx,[eax+edi]; mov al,[ecx+4]` (pointer kept apart from `id`) where ours does `add eax,edi; mov al,[eax+4]`; the second kind-4 walk keeps nx in EDX and the nodes pointer in EBP (ours nx in EBP); earlier: structure/ops match but registers differ: the game holds m_racer in EAX and the track in ECX (ours the reverse) and loads m_nodes after the node*10 index; tried: no/with a CRoadTrack local, load order of next/seg in the chains, inlined ClearAhead count=1; permuter candidate; esc171: the two kind-4 walks as done-flag loops with &g_roadSegs[id] taken after the ClearAhead test: both unrotated like the game, 327 -> 220 (done-flag alone 293); esc425 220 -> 213: the game keeps the second loop's counter in the first loop's slot [esp+0x18] (one `int i` for both loops) and dist/time at +0x10/+0x14 (declared once at the top, before i; shared `i` alone with per-loop dist/time 240); left: the second pass re-reads seg->m_track for m_nodes after the wrap (ours CSEs it), the g_roadSegs[id].m_track load scheduled before nx*10, and the kind-4 loop's latch reloads (ours reloads ecx/ebp in a block before the head))
Marks the road's no-go zones in the map: for each of the next ten road points (the first with the hard
offsets, the rest with the soft ones plus a growing future extra) the junction nodes (kind 5) and the
lanes joining them are added as spans, then (for a car that is not flagged) the kind-4 nodes ahead.

h1a: every node field is read afresh through the segment (no node pointer locals), id before next.

Done-flag walks: c2 merges their two `id == 0xFF` tests, so both stay top-tested as in the
game (esc171); the segment address is only taken once the node ahead is clear.

## 0x0016FB50 CB3AIAvoidanceMap::CalcRiskOfPosition

FUNCTION: 0x0016fb50
esc283 (behaviour fix, MATCH): the offset is divided by THIS lane's length (`here`, spilled to [esp+0xC] right
after the first call) and scaled by the signed merged length (the racer's lane, or `here`), which the game keeps
in |here|'s dead slot [esp+4] (the store at 0x16FBF6 overwrites it; no fabs in the tail). esc253's imported body
divided by the merged length and scaled by |here|, which scored 12.

## 0x0016FCD0 CB3AIAvoidanceMap::GetChannelRisk

FUNCTION: 0x0016fcd0
(l2a 6 -> MATCH: the store to *c in both arms of an if. History: h15a 6 unchanged: every order of the three zero stores x AssignRef on any subset, 6-20; only the stack slots of the two inline MaxF operand spills differ ([esp+0x1c]/[0x24] swapped in the first loop, 0x24/0x1c in the second); every other instruction matches; tried: width!=0 arm first, MaxF through a named copy, direct *a stores; esc46: per-loop float v, one shared int i, *c straight into MaxF, swapped-param MaxF2 (no change); esc50_slots: 0x1C and 0x24 are not locals but the caller's dead incoming stack-parameter homes (probably a at +0x1C and c at +0x24 after the pushes; not verified): the game homes MaxF's first operand (*c) at 0x1C and v at 0x24, ours the reverse, so the knob is which parameter slot frees first, not any local's declaration; sv47_07: the colouring is the game's ({v loop1, i loop2} share one home, {cur loop1, v loop2} the other), only the two classes' homes are swapped; MaxF(*c, v) without the cur copy: no change; sv82_07: swapping the arms (`channel >= 0x80` first) flips the block layout, 177; permuter 450 s reached 7 with a contorted body (float *c_0 = c copy, chained `*a = *c_0 = 0.0f`, int i_0 hoisted for loop 2: build/agent_sv82_07/perm), not applied; lead: a copy of c or the zeroing order may decide which dead param home each class gets; esc133: the MaxF spill homes follow the IL order of the three zero stores: chained `*a = *b = *c = 0.0f` (c stored first) gives the game's homes (9 -> 6), but then the stores come out c, b, a (game a, b, c; separate statements a, b, c give the swapped homes; *c = *b = *a, a then c=b, b=a then c, a c0 copy: all 9); the game's source references c first yet stores a first, form unknown; best score 6; esc323 class: stack-slot packing (dead param homes), skip; esc566: the homes follow the FIRST pointer
stored: `*c = zero, *a = zero; *b = zero;` has the game's homes but the c-first store order (8); a-first forms
(`*c = *b = (*a = 0)`, c-first pointer copies, an inline Clear(c, b, a)) all 9; permuter 600 s mix: 6;
f2b (still 6): the spill temps are the inlined MaxF's a/b/r (core/maths.h, __asm). Game slots: +0x24 (c's dead
home) = {MaxF b loop 1, i loop 2}, +0x1C (a's dead home) = {MaxF a loop 1, MaxF b loop 2}, +0x10 = {r loop 1,
MaxF a loop 2}, +0x14 = r loop 2: first fit over the temps in creation order (b, a, r; i, b, a, r) with the
free homes listed c's first, a's second; ours with a stored first lists a's home first. The list order
follows the IL order of the first STORE through each pointer and nothing else: `*c = 0` first then the
three stores a, b, c (the dead store is removed early) 9, an inline ClearRisk(a, b, c) (arguments evaluated
c first, stores a, b, c) 9, tools/namesearch.py on a, b, c, v, i, j, f, width INSENSITIVE (17 builds).
l2a: a store in both arms is merged late, so c's home is listed first while the store is still emitted last.)
Risk summary of one channel: *a = average risk over the car's width (the m_440 channels from `channel`
outwards; a blocked (7) channel counts as 0), *b = the sum of the risk of free channels beyond the car's
edge, *c = the largest per-channel risk inside the width.

## 0x00170260 CB3AIAvoidanceMap::CalculateCarPositionInMap

FUNCTION: 0x00170260 (f28a 43 -> MATCH: (1) the point table g_pickupState[4] read at each of the four uses
instead of through a `T` local reassigned between the Lerps (43 -> 15: with the local, b1 joined the later
`movzx edx` index and took DX; without it b1 takes the dying pts register AX and the m_racer load moves
above the b1 read, the row f20a / f21a chased through 75 forms of the reads); (2) the racer's car in a
`car` local before the position copy (15 -> MATCH: car in EAX, matrix row in EDX; `r = m_racer` 3, a matrix
local 15, a row pointer 21, the direct assignment 45). History: f20a 66 -> 43: no separate index local: the far arm writes its stepped
node back into n (`n = a;`) and the points are indexed by n; the first pass is now the game's (track in EAX,
points in EDX, `lea`, a0 then a1 through the pointer). Left: one EAX/EDX flip in the second pass: the game
loads m_racer into EDX BEFORE the b1 read and reads t through it after, so b1 has to take AX (the dying pts
register) and T / the m_00 copy pointer take EDX; ours reads b1 first into DX (its later movzx home) and
everything after is the other register, down to the tail's rotation. Tried, no change (43): `r = m_racer`
before b1 with t through r, t through a `const float *` formed before b1, `float t; b1; t = ..`, b1 first,
`b1 == a1`; worse: t declared between b0 and b1 (48: racer is dead before b1 and b1 still takes DX), t before
both (51), b1 as unsigned / int / short (60 / 60 / 55), `pts[1].m_b` at each use (68), `b0 == a0` (44);
per-arm `->m_track` reads into a track local also give 43 (same code). f21a (27 more forms, 43): b1 takes DX
in ours whatever the order (with t read between b0 and b1 the racer load moves above b0 and b1 still takes DX:
48), so the cause is that b1's web joins the later `movzx edx` index while the game's does not; no change:
a `same0` bool before the reads, t through a char pointer, `b0 == a0` second, a second points variable,
`pts++`; worse: t assigned in an else chain / from 1.0f (60 / 61), `pts[1].m_b` in the test with b1 read
after (51), b1 read in both arms (48), ternary (60). Earlier: f19a 146 -> 66, see the f19a note below; f13b 211 -> 146: the game's block order is test 1, test 2, the plain
StepSeg(&n) arm, then the g_roadSegs arm, and it reloads lane->m_track->m_nodes for the second test: the far
side's segment read into an `other` byte (0xFF by default) inside the first test, ONE if/else on it after, and
the node taken through a re-read of m_racer->m_lane (stops the CSE of the node base); the `&&`-with-comma form
and its `||` inverse both put the g_roadSegs arm first (198), duplicated plain arms hoist `push 0` (204); n
read before lane gives the game's `xor r,r; mov r16,[..]` load. Left: registers only: the game holds m_racer
in ECX and n in EAX (ours EAX/ECX) and stores n before the index is built, copies lane (`mov ecx,esi`) for
the reload and builds the node as index + base (`add eax,ecx`); `&pts[i]` as a pointer local: 147 -> 146;
esc458: no better (211): `lane->Node(n)` for the node pointer in the comma test
or in both tests (211), `int n/a/b` with `(unsigned short *)&n` casts plus Node(n) (211; Node only in the comma 214,
plain ints 215): ours keeps `movzx eax,word [..]` where the game loads n and a with `xor eax,eax; mov ax,[..]` and
stores the dword (a ushort widened with don't-care upper bits) and CSEs the node base the game reloads;
older: the original reloads lane->m_track->m_nodes inside the arm (`mov ecx,esi; mov edx,[ecx+4]; mov ecx,[edx+8]; add eax,ecx`) and keeps node*10 in EAX, loads the node with `xor eax,eax; mov ax,[..]`, and uses separate StepSeg tails; this build CSEs the node pointer and uses movzx (0x345 bytes vs 0x382); tried: shared vs separate node variables, nd pointer vs repeated m_track->m_nodes[n] expressions; StepSeg stand-in needs the real body + an ALIGN_NEED RoadStepFind stand-in to keep this=ESI/node=EDI; esc380: vec4.h's stack-convention pin for the out-of-line Lerp (dead `__asm mov eax, a/b`) moved this function's two inlined Lerps 211 -> 233; the game's sites spill both addresses (a=[esp+0x14], b=[esp+0x18]) as vec4.h does; esc383: pin removed (LerpCall for the out-of-line sites), back to 211)
f19a 146 -> 66 (242 instructions as the game): `CAIAvoidRacer *r = m_racer` read into a local for n and
lane gives the game's head (racer ECX, n EAX, n stored before the index: 115); the far side's segment and
node as TWO reads through the re-read lane's Node(n) (`..->Node(n)->m_seg[1]`, `..->Node(n)->m_next[1]`,
no `nd` local) give `add eax,ecx` (index + base), `other` in CL and the `xor edx,edx; mov dx` load (66).
Left: the lane-point reads (the game loads m_points, widens i in place, forms the pointer and reads a0 then
a1 through it; ours reads a1 through the folded address first) and the EAX/EDX rotation that follows from
it down to the tail. Tried there: a0/a1 as two statements, reversed, `pts->` / `(pts + 1)->` (all 66),
indexing m_points with i and i + 1 (78), unsigned a0/a1 (107), `unsigned i` (127). Also no better: the
first test through a forceinline predicate, `lane->Node(n)->m_seg[0]`, a `nodes` local (146 at the time),
`lane->Node(n)` without the m_racer re-read (154 / 160), `m_nodes + n` and `n + m_nodes` (same code),
m_next before m_seg (94), `int n` (150).
Places the racer in the map: m_00/m_10 are the two edges of the road at the racer's position (the road
points of its node and the next, interpolated by how far along it is), m_30 the flat direction from
edge 1 to edge 0 (the map's width axis, from the racer's velocity if the edges coincide), m_444 the road
width, m_20 the car's position, and m_44c / m_448 its signed offsets from the two edges.

`n = a;`
f20a: the stepped node goes back into n (no separate index local)

f28a: the point table read at each use (no table local)

## 0x001705F0 ResetAIDriver

FUNCTION: 0x001705f0
esc231: matched by writing planner+0 as `raw[0x1A00 / 4] = planner` (self-based, like the other eight) instead of
`*(void **)planner = planner`: a store through a second base pointer may alias the self-based ones, so the
scheduler chained them and `mov eax,esi` could only rise past the stores after it (score 8). c2 still emits the
zero-displacement store as `[edi]` (the lea'd planner). Earlier tries: planner local placement, self copy,
LinkAIDriver forceinline helper, planner-based `void **pp` (24).
Callers 0x1A9EC0 / 0x1A9F00 (CB3World::Construct): resets one AI driver (this=ESI).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`int g_ai3F72C0 = -1;`
0x003F72C0 (q31x: with g_ai3F72D8, from aiarbitrator.cpp)

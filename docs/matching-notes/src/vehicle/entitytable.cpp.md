# Matching notes: src/vehicle/entitytable.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0010FC30 CEntitySlot::CanCollide

m40x: the dot product in front of SegmentSegmentDistance's early return, b.y * a.y first. The compare, the equal arms and the two dead
reads are there for the match only (89 -> 0 with SumXY): the arms and the compare give both x one use more, so the register allocator
takes d1.x before d2.y, keeps d2.x (XMM5) and drops the clamps' zero, as in the game (tools/regorder.py: keys 200 / 195, 152 / 146);
the dead reads set the order of a.x * b.x and of the sum. Plain y + x: 211.

m40x: a + b; the volatile read makes a.y the first operand of the second sum, as in the game (15 with a plain read, a local or a
pointer to b; the operand sort puts b.y first).

## 0x0010FCE0 SegmentSegmentDistance

FUNCTION: 0x0010fce0 (m40x 89 -> MATCH, see DotYX and SumXY; before: h12v 109 -> 89: `best = sq` in front of the tA / tB stores; h10v 212 -> 109: d2 is copied, then reduced (`d2 = *s; d2 -= *r;`); older: h7v 385 -> 212: one variable per role across both halves (w, e, a1 / a2, len, n, sq) gives the game's frame and most slots; `1.0f / len` is written in both ClampF arguments (a named `inv` is sunk past the second difference), n is read before the second w. Left: d2.x keeps no register in ours (XMM roles of d1 / d2, slots -0x40 / -0x3c), the zero stored again between the two clamps. Older: w51a 385, no change: the game's frame has one more 8-byte slot (0x3c vs 0x34): its slots bottom to top -0x38 first operator result r (shared by r1/r2 and by the products), -0x30 d1 (reused for a1), -0x28 d2 (reused for w, dead after its registers load), -0x20/-0x10 the sum results, -8/-4 the e copy; ours packs r1 with d2 and puts r2 apart (-0x28/-0x20/-0x18). All operator expansions, the clamp stores and the copy-out through EBX are row-for-row the same, so it is slot packing only; w23a (385, no change): the game's first dot product has the d2.y term first (copy of d2.y times d1.y, then the d1.x copy times d2.x) with d1.x in XMM2 / d1.y in XMM1, ours does the d1.x term first; the operand orders `d2.y*d1.y + d1.x*d2.x` (388) and `d1.x*d2.x + d1.y*d2.y` (386) do not move it; the inlined CVec2 operator- results share one slot in the game (-0x38) but sit in 3 slots in ours; same ops, frame (0x3c, EBP, no and esp with ALIGN_PROVIDER in the driver), clamps, compares and tail; the temp/local stack slots and XMM roles differ: the game puts d1.x in XMM2/d1.y in XMM1, d2 in XMM5/XMM3 and uses [ebp-0x38] as the CVec2 return temp with d1 at -0x30, ours puts d1 at -0x18 and loads x into XMM1; tried: dot operand order, compare direction (fixed), CVec2 operator forms; permuter candidate; esc442 (385): the game
uses ONE operator- result slot (-0x38) for every difference and gives d2 and the later w the same slot (-0x28), frame
0x3c vs ours 0x34 (two result slots); all 385: d1/d2 declared then assigned, w (both uses) in its own block, w declared
then assigned)
Closest points between segments P-Q and R-S in 2D (clamped projections of each end onto the other
segment). Returns the distance; outA/outB get the two points, tA/tB their parameters along each segment
(0 and 1 for end points). Parallel-looking pairs (|d1.d2| <= 1.5e-5) return 1000.
Registers: R in ECX, S in EDX, outB in ESI, outA in EDI; P, Q, tA, tB on the stack (caller-pop).

## 0x00110280 Func_110280

`CVehicleTuning **slot = g_tuningBank.m_unusedSlots;`
(p8x) the second row's pointer first, then the records': 0 (else 2)

m3v: an object of its own. Indexed from the single int g_netStampLead8 0x3EBDC0 it ran over whatever the link puts behind
that int (in our whole-program link g_worldStreams, whose -1 words became 0).

esc593: the realigned frame of 0x110420 from a call-free forceinline helper, not a dead CVec4 in the body
(an __m128 holder in the whole program, esc591's 0x828F0 rule).

## 0x00110420 ResetEntityTable

h5v (45 holds, 76 forms): the game's section count is an int (`movsx edi` / `test edi,edi`); `int n` gives those rows but
scores 50, because ours then keeps g_cueCounts[sec] across the i loop (guard + do-while, accessors, row pointers, index
types and every loop spelling: no change).
i1v (45, no change, ~250 builds): the cue rows / counts / records / matrices as fields of g_crashPropTable 0x737674
(SCrashPropTable, world/entitymgr.h), which they are, give the same 45; CONV_EXPOSE(sec) 90, short sec 62, unsigned sec 56.
FUNCTION: 0x00110420 ResetEntityTable (m3v 39 -> MATCH in the harness: `int n` and a volatile read of sec in the j loop's test, neither alone
better. History: j1p 45 -> 39: the -1 at bank +0xE9CA8 is a memset of the four id bytes (stored in front of the
next memset's zero, as in the game). Left: g_cueCounts[sec] kept across the inner loop (the game reads it again each turn; ~75 forms,
`int n` gives the game's movsx but 44). Older: best score 45 (h3c:73 -> 45: LocalCarAt(0) accessor, `n = 19` before the id read, start before n in the else arm, `short n` (as the game's index fields), an `index` local per section turn; ~60 forms of the cue walk (accessors, helpers, copies of sec, loop kinds) leave the i-loop unchanged) (esc319: 91 -> 73: returns bool true (the game ends `mov al,1`; behaviour fix), the cue-section loop runs on its own copy `sec` of start (start then stays in EAX to the join, spilled once), and `(start = blk->section) > 0` then start-- (dec eax, not lea); left: the i-loop of the cue walk: ours hoists g_cueCounts[sec] out of it (the game reloads [esp+8] and the row each i, so ours pads/jmps an aligned head), g_localCountA in EDI/ECX vs the game's ESI/EAX, the xor eax,eax before the -1 store); older: register allocation of the prologue: the game holds -1 in EAX and 0 in EDX across the 28 net-stamp tests and the 0..5 zero loops use ESI/EDI copies of the pointer (inlined 6-dword clear), ours holds -1 in ESI and 0 in EAX and keeps the loop pointer in ECX; convention (EBX table, and esp,-16 via a dead CVec4) and body shape are otherwise alike; tried: stack-param/ALIGN_PROVIDER, dead CVec4 local, Clear6 forceinline, do-while loops)
Resets the whole entity table of the world (the argument is the table, in EBX): clears the net stamps,
the car records and the slot pools, binds every racer's slot and adds the crash-cue slots of the
sections around the local player.

m3v: sec is read through volatile here only to make the compiler load it, and with it the row, again at
every test, as the game does (0x1105E4, 0x110662). Without it the row is kept across the loop (44).

## 0x00111850 RetireFinishedSlots

FUNCTION: 0x00111850 RetireFinishedSlots
(esc569: MATCH, 8 -> 0, by calling the real UnlinkSlot 0x111BD0 body below instead of the driver's opaque
stand-in: the two spill slots (i, strided slot pointer) had come out swapped; earlier forms (loops, hoisted
locals, permuter 1740 variants, esc325's "spill-colouring tie") all stayed at 8. The spill colouring follows the
callee's real register use, not only this function's webs.)
Retires every slot flagged dirty: releases its object, removes it from the tracking lists, unlinks it
and moves the last slot down over it (table=ESI).

## 0x00111BD0 UnlinkSlot

FUNCTION: 0x00111bd0
(ddc: matches, compiled unconditionally now (was B3_MVP-only); RestartDriver 0x111680 still matches, and the
driver's HarnessEntry71 calls it as RetireFinishedSlots does (table EDX, index EDI). Earlier: index in ESI and
the scan counter in EDI, swapped vs the game. esc569: named UnlinkSlot (entitycontacts.h) instead of func_00111BD0,
so RetireFinishedSlots and 0x111680 call this body rather than the driver stand-in.)
Removes the two link entries of slot 'index' from each axis list, then renames the last slot's entries to 'index'.

## 0x00111340 CarMgrFind

esc510: kind and part read through m->objs[idx] (the game addresses them off the table row, the target
off obj) and the part re-read in each case.

## 0x00111680 RestartDriver

0x00111750, solved in l2w (37 -> 0): the pair mark written once in each arm of the +0x2424 test (the compiler joins the copies but
counts table, racer and the object twice). What was tried before (i9p, ~510 forms: with an `obj` local all 24 parameter orders give 97 (mgr
goes to the stack), `X = e ? e : 0`, slot and object in one variable, count / slot pointers: none below 37. h2c (37, nothing kept): the `zero` block as a forceinline helper returning the object or taking it (97), taking otherSlot->obj per use (37), early return on !zero (37 / 42), `obj` as a reference to otherSlot->obj (37). g10 (37, nothing kept): the game's `mov ebp,[ebp+0xc]` sits between `test al,al` and `je` = the same load at the head of BOTH arms, merged at code generation (as the idx load between `test eax,eax` and `je`). Form `if (zero) { obj = otherSlot->obj; ..; return obj; } return otherSlot->obj;` reproduces the single hoisted load, `mov al,[esp+0x14]`, ret 8 and the found slot, but with obj in EAX (42; temps ecx/edx, `cmp byte [edx+0x2428],0`); a load placed BEFORE the `if` at source level (obj local 97, early-return 97, otherSlot reassigned in both arms 95 = hoisted by the optimiser, same code) moves mgr to the stack (ret 0xc); `res` set in both arms + one return 101 (obj EDX kept across the block, `mov eax,edx`, mgr on the stack); CONV_EXPOSE(found): no change. Open: what keeps the merged value out of the scratch rotation (the game: zero AL, obj EBP, m_2424 EAX, idx ECX, idx*12 EDX). f22a 44 -> 37: idx as `idx = n; if (..) idx -= 2; else idx -= 1;` with the m_6 store before the g_flowCars load (the game's `sub ecx,2` / `dec ecx` and store order). Left: mgr ESI / loop count EDI swapped (game regwebs: mgr w=5 gets ESI over the count w=9), and the game loads otherSlot->obj ONCE after the 114910 call into EBP (the slot's own register) before the `zero` branch and returns it, while ours re-reads it. Any single-load form (`obj` local, `otherSlot = otherSlot->obj` reuse, `other = ..` reuse, result variable with one return) puts obj in EAX and, with the plain slots[i] loop, moves mgr to the stack (97); with a `slots = table->slots` local mgr stays a register (49) but the lea is hoisted above the jle. No effect (37 each): parameter order (8 orders through a wrapper), a CEntityTable member (this=mgr; the game's call sites do set ESI last), no table/r copy locals, count local, do-while, row/col locals, direct [Category][Category]; worse: unsigned i 43, `!=` bound 43, slot pointer in the loop 73, `continue` form 67, count local at the top 99, found declared after the slot 114, positive if 80, inline find helper 201. Suspect: obj is a value the game's allocator sees as callee-saved (live across a call in the source, or the same variable as the slot in a form we have not found); mgr's ESI probably follows from it. esc537: an `obj = otherSlot->obj` local after the 114910 call (the game's EBP reuse) plus the m_6 store before the g_flowCars load: 108 (mgr goes back to the stack), reverted; esc500 93 -> 44: the aligned CarMgrCall 0x115130 now calls it through the inline BlastHitCar, so mgr is a register param again (ret 8); left: mgr and the loop count swap ESI/EDI against the game (register allocation only). Older: body shape and the 114910 call identical but LTCG passes mgr on the stack here (ret 0xc, mgr reloaded into EBP) while the game has mgr=ESI direct (ret 8); the loop count/row land in ESI instead of EDI; tried: CanCollide call (convention right, but not inlined), CanCollide marked inline, explicit g_collideTable[Category][Category], row/col locals, non-constant mgr in the driver; esc376: as a CEntityTable member (this=mgr, `this` declared last) the build is identical (93: racer still on the stack, table EDI); the game's tail order (g_slotPairs[idx].m_6 store before the g_flowCars[idx] load) 93 -> 100, plus an `obj = otherSlot->obj` local for the EBP reuse 112; all reverted; best score 93; f38ab: the count and the pair count as real members of a local view struct instead of `*(int *)((char *)table + K)` 37 (no effect), the same with an obj local 97; in the whole-program link racer is on the stack as well (ret 0xc) because of trafficmodels' aligned caller 0x19F560, so OnV21 0x26A70 needs that caller's call sites wrapped AND this function's ESI/EDI; docs/research/batches/f38ab.md)
Marks pool car idx's pair record with the racer that hit it, unless the car is taken already.

## 0x00111750 Func_111750

0x0010ABC0 GenerateContacts (hullcollision.cpp; pair in EAX). CHullPairBlock is this file's view of the head of
collisionhull.h's CCollisionPair (included further down).
esc687: called by its real name through a cast. It used to be reached through a linker /alternatename alias
(GenerateContactsFor): in the whole-program link the alias is an external reference LTCG cannot see through,
which pinned GenerateContacts to its declared cdecl form (pair on the stack; game EAX). No esc568 wrapper is
needed: the cast call written at the two sites keeps EAX as well (sublinks, batches/esc687.md).

## 0x001135E0 HandleCarContact

FUNCTION: 0x001135e0 HandleCarContact (h5v 48 -> MATCH: driver without PIN_FUNC, 48 -> 11; the real Func_10A490 and
VelocityAt linked (entitytable.bind.cpp), and `vel` first takes the VelocityAt result, then the difference, with `force`
a local of its own. History, wrong harness: pushes of EDI/ESI are placed at entry here vs after the first matrix copies in the game (lazy saves), the game reads the VelocityAt result straight through EAX (movaps xmm1,[eax]) before the scale load while ours reloads it from the slot, and the game moves slotB->obj into EDI (mov edi,ecx) before the 0x10A490 call; the frame size, block layout, matrix copies, hull switch, contact call and force branch match; tried: scope-shared v/force slots, one shared force/velocity local, intrinsic vs Vec4Sub drift, assign-form VelocityAt)

The hull test of a crashed pair: the matrix product and its row copy live in this helper, not in
HandleCrashedPair's own scope, so that body's `and esp,-16` frame doesn't limit its callees' register
parameters (R11: Func_1084E0 a=EAX, b=EDX, c=ECX as the game). inline_depth(1) below inlines this helper
but keeps operator* (depth 2) out of line, as in the game.
esc687 (esc568 wrapper): the call alone in a plain helper. Inside CrashedPairHulls (which holds the matrices and is
expanded into the aligned HandleCrashedPair) Func_1084E0 0x1084E0 still lost a=EAX in the whole-program link
(hubscan: this object, depth 1); with it 0x108EF0 matches there and 0x113890 scores 74 -> 60 in its harness.

## 0x00113890 HandleCrashedPair

h5v (40 holds, 27 forms): helper signatures, named or re-read slot pointers, matrix parameters by reference: 40 or more;
the pins of HandleCrashedPair (54) and Func_113960 (50) have to stay.
h8v: 40 -> 33, Func_1084E0's parameters are (b, c, a, s1, pt, dir) (47 in the whole-program relink).
FUNCTION: 0x00113890
(h12v 33 -> MATCH: the two hulls are read through the pair's slot array (slots[0] / slots[1]: the game's copy of pair->a
in EDX), the type test is the inlined SlotIsRacer. History: h3c 40 unchanged: CrashedPairHulls taking (a, b), (a, b, objA), the pair or the car's matrix, hulls read before / after / inside: 40-50; CrashKindIsLow for the type test 67. w49s: 40 (w49r) re-measured after the harness fix; the game loads objA, adds 0x70 and pushes it, then reads hullA through a copy of pair->a (edx) and hullB, ours reads both hulls before the objA spill; `CEntitySlot *a = pair->a` / `*b` locals, hulls inside the call, hullB before hullA: 40, 40, 47, 47 (no change or worse); left: 6 moved + 6 regalloc rows (the pair->a reload in edx vs eax, hull load order); earlier: frame and copy shape: game frame 0x84, ours 0x94; game keeps objA in a stack slot [esp+8] before the matrix call and reads it after (ours keeps it in a register); game copies tmp to prod with inline movaps rows, ours too but at other offsets; tried: hull locals before/after the matrix, hulls inline in the call, objA after the matrix, prod = tmp (operator=, 96), CMatrix prod(tmp) and copy-ctor prod = tmp (84), block-scoped tmp (84), prod from the call directly (102); suspect: a missing local/slot that holds objA across the call; best score 84. esc348: the call to 0x114730 now matches (slot=ESI, world=EAX); what is left is Func_1084E0's c, which our build pushes (game ECX) since Func_111CD0 calls this through CrashedPairCall: 60 without that wrapper but then 0x114730 is 209 (Init vec on the stack), 74 with it; a forceinline wrapper around the Func_1084E0 call inside CrashedPairHulls (needs depth 2, which would inline operator*) is untried; esc367: score now 74, scorebisect confirms the 68 -> 74 step is esc348 (2d6a0f27), the deliberate trade for 0x114730 192 -> 159)

`CONV_STACK(pair);`
h9v: pushed in the game; without this the whole-program link passes it in EBX (0x111CD0)

h9v 222 -> 215: the racer test of the crash path through SlotIsRacer(pair->a). About 230 other builds (the six points
through helpers, box and model read again at each use, no slotB local, other orders): none better.
The ends of a traffic car's core segment along its length: its box pulled in by the radius (box[0]). Calls, not
values: the game computes each sum again per component (0x1130FC, 0x113115).

## 0x00112E70 Func_112E70

m12v (119 kept, 48 forms on m6v's 111): the variables share slots as in the game, only the order is off: from the top the game has qa / pos,
outA, objB, then outB / info; ours outA, qa / pos, outB / info, objB. One more use of outA or objB, declaration orders, n / vA / vB in the
outer block: same 111; pos in the outer block gives rules, objB and outA their slots but 0x10 more frame (218); pos merged with vA / rel /
vB 207-228; d written by component, in equal arms or by copy 274-367; info outside its block 228; equal-arm stores for pair 111-146.
s3x 119 -> 0, 37 builds: (1) 119 -> 25: `pair` read again from its home at the two last calls and no CONV_STACK_ASM(point) in
ApplyImpulseCapped's harness copy (the pin let `pos` escape, so MinF's asm block counted 2 more references for it: 7 slots); (2) 25 -> 0: slotB->model
read again through a reference for the last segment end.
FUNCTION: 0x00112e70 ?Func_112E70@@ (history: m6v unchanged, 50 builds: 111 with two equal-arm ternaries (not kept):
`SlotIsRacer(slotB ? pair->a : pair->a)` gives slotB a register and the game's reloads, `canCrash ? mb : mb` for qb.y. Left: pair ESI / slotB
EDI exchanged and the slots of qa, outA, objB. i6v 138 -> 119: the push-out length its own local, splatted from its slot; about 90 forms (which name reads pair->b, slotB / objRef order, a second read of `mb`): slotB stays in ESI and pair in EDI, the game the reverse; i3v 158 -> 138: `mb` read before pb.y, the depth stored after speed, qa / qb / pa / pb declared in that order (about 400 climbed forms; left: slotB EDI and pair ESI, reversed here); h15v 210 -> 158: the box sums as calls per component, the segment ends written through a pointer, the car's own ends in two steps, `mb` read last, `+0x130` through a reference; 300 further combinations of these and of the local order stay at 158 (left: pair wants ESI and slotB EDI, qa / qb slots 0x70 / 0xa0). Older: h12v 215 -> 210: slotB declared in front of plain; older: h7v 375 -> 222: one shared `!canCrash` test (the plain arm jumps into the else arm; two separate tests 249), `sep` assigned, then reduced (its box read through slotB again), `speed` starting as mph, the six points declared before f in the order outA outB qa pb qb pa, f * row in all four products. Left: pair=ESI / slotB=EDI swapped, the box sums recomputed per component (ours CSEs them; an inline helper with pointers 237, a CVec2 constructor 355, box re-read through the slot 222). Older: w59e 409 -> 381: the crash-path dispatch `type == 2 || type == 0 || type == 1` is a bool first (`bool racerCar = ..; if (racerCar)`, w48f: a direct || chain laid the Func_10E580 arm first, the game has the CrashStart arm first and the same two tails; the conv DIFF lines for 0x10DCA0/0x10E580 were that layout swap, not a stand-in convention); tried again, worse: the sep box read through the slotB local (the game reads it from slotB's spill slot [esp+0x2c], but the frame then shrinks 0x2b4 -> 0x2a4: 398; pair->b is what keeps the frame the game's); left: pair=ESI/slotB=EDI swap (both webs 7 uses, game loads pair->a before pair->b, ours pair->b first), the extra 16-byte frame slot, box[6]+box[0] recomputed per component; w49s 439 -> 409 under the faithful ApplyImpulseCapped stand-in (w49r; its old 391 was tuned against the wrong convention, frame 0x10 short): the abs check reads `pair->b->model` and the `sep` box read `pair->b + 8` instead of the slotB local (the frame is then exactly the game's 0x2b4 and the objRef slot [esp+0x9c] agrees; replacing the other three slotB reads (Category, mb, box) or Func_114910's argument cost 2-35: 411-474); tried, no change or worse: hull/`res` declared first, rules after car, slotA local, slotB declared late/first, ints/operand order of pa.x / pb.x, qa/qb through a float pointer, box CSE variants, `ta` in the crash-path chain (452), inverted crash-path if (409); left: the game's pair=ESI/slotB=EDI (ours the other way, whatever slotB's uses; first row `mov esi,[ebp+0xc]`), the crash-path layout (game: CrashStart block then Func_10E580 block; ours the reverse), box[6]+box[0] recomputed per component (ours CSEs), spill slot order (slotB/rules/objB at 0x20/0x40/0x58 in the game, packed low in ours); earlier: draft from the disassembly (mvploop63), harness-visible since p565; esc443 400 -> 391: `bool canCrash = Generate.. && table[..][..];` (the game stores 1, then 0 on either failure); tried: objB = slotB->obj before objRef 427, qa/qb stored through a float pointer 391 (no change); left: the game swaps pair=ESI/slotB=EDI against ours, recomputes box[6]+box[0] / box[2]-box[0] for each component after the qa.x/qb.x stores (ours CSEs them), ApplyImpulseCapped stand-in convention DIFF (esc356: fixing it cost 400 -> 411))
w18a 391 -> 390: the crash-path type dispatch is the game's `== 2 || == 0 || == 1` chain (not a switch), and
`res->point.v = pos.v` (the CVec4 assignment was an out-of-line call; the game copies with movaps); tried, no change:
qa/qb as a CVec2 array. Left: slot numbers of the stack temporaries (the game's qa/qb/pa/pb sit at other offsets
with the same frame size 0x2b4), the non-shared box sums, esi/edi swap.
A racer's car (slot a, kinds 0/1/2/4) against a traffic car (slot b, kind 3). Contacts from the hull pair as for
HandleCarContact; a crash is allowed when g_collideTable says so and the traffic car is not flagged (+0x174 & 8).
A car not already crashed (+0x210) is first tested in 2D: the segment along its length against the traffic car's
(SegmentSegmentDistance); if they overlap the contact normal is that separation, and a hit slower than
car+0x1534 x 75 mph is a bounce (positional push-out at +0x130, a capped impulse, rules slot 21); otherwise the
crash path: start the car's crash (0x10DCA0 for a racer, 0x10E580 for another car), log the pair (0x114910),
mark the traffic car hit and run the crashed-pair response 0x113960.

esc630: 2.0f (comiss [0x3B1688] = 2.0 at 0x112F06); was 0.5f

`const CMatrix *mb = slotB->model;`
i3v: the game loads it here (0x11309E)

`const CMatrix *&modelB = slotB->model;`
s3x: read again through a reference: the game's `mov edi,ecx` (0x113153)

`float overlap = 0.0f - sep;`
i6v: its own local, splatted from its slot (138 -> 119)

s3x: this read of `pair` and the one in the CrashStartCall are volatile only to match: the game loads both from the parameter's
home ([ebp+0Ch], 0x113553 and 0x1135BA), so the value kept in a register is another one and gets ESI (else EDI, 187)

Where `p` lies along each car's length, 0 (rear, +0x1E8) to 1 (front, +0x1D8).
w49s: the game builds both cars' start / dir vectors first, then both dot pairs (dir.dir, then d.dir), then both
divides and clamps (two separate per-car calls did A completely, then B: 0x1121F0 652 -> 354).
w48a: the float splat goes through a stack slot (lea + movss + shufps): CVec4::operator*(float).

`float lenA = dirA.Dot(dirA);`
w48a: the game computes the denominator first

Tells the mode of a contact by `x` on `y` and, if it takes it, marks the side each car was hit on.
h3c: which car is `x` is a constant flag (a `x == carA` test stayed a compare for the B-on-A call), the kind is a call
per arm (tail-merged: the game's `push 3 / push 5`), the side an int narrowed at the store (`mov eax,1 / xor eax,eax`).

The rear shunt of Func_1121F0 (the game expands it twice: `aOnB` = car A's nose on car B's tail, else B on A).
`took` is the caller's flag for the mode's answer: one variable for both expansions (h5v).

`if (!(mph > g_carCarRearMphBase))`
w48a: comiss mph, base; jbe (`<=` is comiss base, mph; jae)

## 0x001121F0 Func_1121F0

h5v 158 -> MATCH: the mode's answer to a shunt goes into the function's `hit` (a local of RearShunt gave the shunt's and
the swipe's `light` one byte slot and `took` its own: 158 -> 65), `big` starts false and is set by an if (16), car B's
matrix is read after dirA (6), `+=` for car B's impulse (0).
FUNCTION: 0x001121f0 ?Func_1121F0@@YGXPAUCSlotContact@@@Z (History: h3c 324 -> 158: dA reused for the total push, fA / fB read the matrices again, CarContactTell with a constant aOnB flag and a call per kind, int side values, `light` declared first in both places; left: the byte slots: the game has the swipe's `light` and the shunt's `took` in one byte ([esp+0xf]) and the shunt's `light` in its own ([esp+0x1f]), ours the two `light`s in one and `took` apart, which shifts every temporary by 4 (47 rows) and merges the wrong tail; no effect: names, char / int took, one result variable, a helper for the strength, a helper for the swipe; a `char light` in the swipe alone gives the shunt its own slot (108) but turns the swipe's flag into a register: not kept. w51g 324 unchanged: the hand-written guard (`g_carCarSwipeGuard & 1` + `g_carCarSwipeSpeedGap` externs) is now the function static `static float s_swipeSpeedGap = g_k3B1B68;` (guard bit 1 of 0x754B8C, initialised from the .rdata pool object 0x3B1B68 as the game: `test byte [guard],1 / or eax,1 / mov [guard],eax / movss [static],xmm1` rows identical to the old form); w49s 652 -> 324 (the old 747 was under the ECX stand-in; w49r: 652): CarLengthParams does both cars at once (both start/dir, both dot pairs, both divides + clamps: 354), carA read before carB and `r` computed between dA.y = 0 and dB.y = 0 (343), `rev.depth = MaxF(0.0f, j)` (the game's maxss 0.0, j: 335), the swipe tail keeps `aAhead` and `bAhead = !aAhead` (`else if (bAhead) .. else return`: the game's `test al,al; sete cl` and third return path: 324; the same as `if (tA > tB) .. else ..` over an `aAhead` bool alone, `else if (!aAhead)`, `<=`, duplicated tell arms were 335-426); tried, no change or worse: char / int bool v (422 / 437), int / char light (465 / 343), `light ? 3 : 5` stays sete+lea (the game pushes 3 / 5 in two branches); left: dA / dB slots swapped (game dB 0x50 lower, d shares dA's 0x60), the byte slot of `light` ([esp+0x1f] in the game, 0xF ours: every 4-byte temp below it is 4 higher in the game), spinB's load before the carA store (game after), `mov eax,1` / `xor eax,eax` for the side bools (game; ours `mov al`), the swipe `push 3` / `push 5` branches; earlier: w48a 825 -> 747 (skeleton 193 -> 133, insns 752 -> 748 of 769): CarLengthParam splats its floats through CVec4::operator*(float) (the game's lea + movss + shufps; `_mm_set1_ps` was the direct shufps: 825 -> 800) and computes the denominator first (`len2 = dir.Dot(dir); t = d.Dot(dir) / len2`: 796); fA / fB are `CVec4 f(row.v)` (movaps copies, the CVec4 copy is four dword moves: 779); RearShunt's tests are `!(mph > base)` / `!(spdA > spdB)` (the game's comiss a,b; jbe, `<=` gives comiss b,a; jae: 757); harness: the ApplyImpulseCapped stand-in keeps impulse across two calls (ret 4 like the game; impulse still ECX where the game has EDI, 747), the Func_141700 stand-in is conv SAME (PIN_FUNC'd direct sink, neutral); tried, worse: `int kind; if (light) kind = 3; else kind = 5;` (820, 773 insns; the game pushes 3 / 5 in two branches then one call, ours `sete; lea eax,[eax+eax+3]`, a duplicated-call source would tail-merge to it but is not plausible); left: (1) the game computes both cars' start / dir first (A, B), then both dot pairs (dir.dir then d.dir), then both divides + clamps, ours does A completely then B; (2) the swipe tail: the game's `al = tA > tB` is a bool (`test al,al; sete cl; test al,al; je`) with a third path that returns when neither al nor cl holds; (3) frame 0x2a4 vs 0x2c4: ours keeps more 16-byte temps below `work` (the game's dA/dB slots 0x50/0x60 are reused by fA/fB, ours separate); w36c 1558 -> 825 (skeleton 489 -> 193, insns 704 -> 752 of 769, calls 22 -> 25 = the game's): the tail is three arms (A on B / the swipe / B on A) with the rear shunt a forceinline RearShunt expanded twice (the merged aOnB/bOnA form had one copy: 1558 -> 1157); the crash arm comes first (`if (mph > crash) {..} else CarContact(1..)`: 1109); CarLengthParam ends in ClampF(t, 0, 1) (maxss/minss, 980), the impulse caps are MinF, rev.depth MaxF; `h = y * 2.0f; h * 0.5f + lift` keeps the game's two mulss (one expression folds them away); the side pushes and the d * (1 - r) / d * (0 - r) terms go through CVec4::operator*(float) chains (the game's spill + lea + shufps): 923 -> 825; left: 159 stack-slot rows (frame), regalloc, 17 more insns than the game; esc448 1566; MVP draft from the disassembly (mvploop66); esc448: CarLengthParam and CarContactTell __forceinline (the game expands both): 1815 -> 1566)
Plain car-vs-car contact (neither car crashed). Hull pair contacts (SetupPair); the cars are pushed apart in
the ground plane by mass; the two-body impulse (0x10F8D0) and a side push scaled by each car's spin (+0x1408)
are applied. Above 150 mph closing speed the collide table may start a crash of either car (0x10DCA0; the
second car gets the reversed contact). Then the contact is classified for the mode (slot 25): nose on tail is
a rear shunt (4 light / 6 hard, the hard one with a sound cue), otherwise a side swipe (3 light / 5 hard)
when fast enough for the heading difference; the attacker is the car behind unless the other is 40 mph faster.

Tuning values of this function alone (q34x: statics, LTCG lays them out last one first).

`dA = Vec4Sub(dA, dB);`
h3c: the total push reuses dA (the game's slot)

w36c: the game has three arms (A nose on B's tail, the swipe, B on A) with the rear shunt expanded twice

`CVec4 fA(TrafAt<CMatrix *>(carA, 0x204)->row[2].v);`
w48a: movaps copies (a CVec4 copy is four dword moves)

w49s: the game keeps `tA > tB` as a byte and its negation (`test al,al; sete cl`) and has a third path that
returns when neither holds

## 0x00113960 Func_113960

h8v 81 -> 13: the two negated vectors go through SlotAssign with `-dir` / `-imp` written at the call (only operator= sits
under inline_depth(0)): that is the `mov eax,edi` below. The last 13 were the argument set-up of the box-box call:
Func_108EF0's parameters are (b, m, c, p4, a, s1, pt, dir) (13 -> 0). In the whole-program relink it still scores 159:
after the SlotKindIsLow call the game reloads `pair` and its slot from the stack, ours keeps them in registers.
h5v 285 -> 81: Func_114F30 without its pointer pins (293 -> 263 with the real callees now in the harness), one `r` for
the three push arms (it gets the game's slot, frame 0x2B4) and a CVec4 of its own for the blend (169), the boxes in a
block of their own around the box-box call with both matrices read as locals (81). Left, a handful of rows and the
jump targets behind them: `mov eax,edi` for `lea eax,[esp+0x70]` (&dir again after the call), the registers of the
box-box call's arguments (matB as an argument expression gives the game's EAX / ECX but moves its push: 86).
FUNCTION: 0x00113960 ?Func_113960@@ (history: h3c 285 unchanged: boxes in their own block or helper (329), a box struct (313), `work.contactNormal = -dir` (310), dA / dB in the one-sided pushes (305); stand-ins without pinned pointers: VelocityAt 273 but 0x1121F0 158 -> 264, SetupPair / ApplyForce no change, the real GenerateContacts body worse (287, 0x112E70 375 -> 407). w58c 285 (no change: the whole box-box block (boxA, boxB, pt, dir, depth) moved into a `static __forceinline` helper so depth would be a local of an inlined body packed with the operator*(float) argument temporaries: identical code, frame still 0x2c4; the game puts depth at the shared 4-byte slot 0x10); w49l 285 (no change; conventions agree, 570 insns each; frame 0x2c4 vs the game's 0x2b4: the one 16-byte slot is NOT `depth`: `float &depth = imp.x` removes depth's own slot and the frame stays 0x2c4, 285; boxA/boxB/pt/dir declaration order has no effect, 285; the extra slot is among the CVec4 temporaries the game packs lower: its vectors at 0x14/0x24/0x44/0x64/0x74/0x84/0x94/0xa4, ours also 0xb4, and the box copies sit boxA low / boxB high in the game, boxB low in ours); w16d 311 -> 285 (both found by the permuter and kept as plain source: the normal-blend copy of `rel` reuses the dead `vA` instead of a new CVec4 `t` (302; frame 0x2d4 -> 0x2c4, game 0x2b4), and `CVec4 imp` is declared at function scope (285: the slot rows 95 -> 88); hoisting `rel` too = 285, ptA/ptB/n = 315; the permuter's other 285 form had a no-op `if (carB) {}` and a wrapped body, not kept); one 16-byte slot left; namesearch.py INSENSITIVE (16 builds: not an identifier-slot case); `float depth` at function scope = 311; game: `depth` shares the 4-byte scratch slot 0x10 of the operator*(float) argument temps (ours: own slot 0x8c), boxA 0x50/0x60, pt 0x70, boxB 0x90/0xa0, work 0xb0 (ours work 0xd0); 96.4%: code shape matches; the stack frame is 0x2d4 vs the game's 0x2b4, so most
remaining rows are slot offsets. The tail reads pair->a directly (a `sa` local makes VC cache the type byte in a spill);
the stores before each tow update are _mm_store_ps (the game reloads the tow pointer after them; only those two:
more of them swap carA/carB between ESI/EBX).)
Contact response for a pair with at least one crashed car (and for car pairs that are not two plain racers).
Contacts come from the box-box test 0x108EF0 when both are type-1 objects (+0x20C) and g_app.debug.b13 is
set, else from the hull pair (SetupPair). The cars are pushed apart by mass (a car of collide kind 2 does not
move; a towing car moves with its tow), the normal is bent towards the closing velocity, and the two-body
impulse (0x10F8D0) is applied as a force. A racer still driving whose impulse exceeds 5000 (2500 against a
racer's wreck) is crashed too (0x10DCA0) unless the collide table, a flagged traffic car or the 1.5 s
takedown gap forbid it. Type-6 objects are told when a wreck hits them.

w62a: componentwise min/max are collisionhull.h's Vec4Min / Vec4Max (included above; the old SlotMin / SlotMax
were file-local copies of the same asm).

## 0x00114270 InitCrashSlot

esc669 (38 -> MATCH): the sums are written x+y+z and the hi product comes before the lo one (sv72_06's forms,
which had drifted out of the file: 38 -> 15); what was left was the 16-byte slot of each of the six products
(game: x lo 0x40, x hi 0x50, y lo 0x70, y hi 0x30, z lo 0x60, z hi 0x20). Those slots follow the products'
IDENTIFIERS, not their declaration order or the statements: the same body with the names xlo..zhi scores 6-15
over 20 declaration orders, with pa..pf 12, with g..l 15-18, and with the names below it matches in either
declaration order (found by a random search over naming schemes, 247 builds of a one-function harness case,
build/agent_esc669/hash/search.py). Renaming any OTHER identifier (cx, minX, slot, lo, the helpers' pa/r)
changes nothing. The locals in question are the ones bound to the reference parameters of the inlined
__asm helpers Vec4Min/Vec4Max (SlotMin/SlotMax before w62a). Lost before that: products declared with their initialisers 9-15, results
declared up front 18, y statements swapped 6 (same slots, registers flipped).
FUNCTION: 0x00114270 InitCrashSlot
Fits the slot's x/z rectangle (+0x10/+0x20) around its local box transformed by its matrix, then moves
both corners to the matrix position (the standard "transform an AABB" sum of the per-axis min/max).

The six column products: (min*, za) = column * box min, (max*, zb) = column * box max. Their NAMES and
this declaration order are load-bearing (esc669): the stack order of locals that reach an inlined __asm
helper follows the identifiers, so do not rename them without re-running the harness.

## 0x00114730 Func_114730

FUNCTION: 0x00114730
f13a 159 -> MATCH. The mask loop was never the only gap: (1) the cue count and the cue array are one object
(SCueTable at 0x737680, as CleanUpCrashSlots reads it), so the game reloads the count after the cues[count]
store; (2) the stolen object's cue (`owned`) is read through world + pick * 0x780 before the cue search and the
object pointer formed after it; (3) the stores go through one `cue` pointer; (4) `s->type = 6` precedes `pick = 0`.
With those in place esc409's loop (`do { if (!(mask & bit)) break; bit <<= 1; } while (++i < 16);`, 196 on its
own) gives the game's registers. Convention notes (esc348): world=EAX, slot=ESI; SetCarMatrix must resolve in the
harness and Func_111CD0 calls HandleCrashedPair through CrashedPairCall.
Gives the slot a crash-effect object: the first free one of the 16 (marked in the 64-bit mask), else the
oldest stealable one, whose slot is freed (kind 8) and whose cue handle is reused.

CTrafficCar::Reset (0x1A0940) expanded here: trafficmodels.cpp's matched ResetCarFields body verbatim (esc508).

## 0x00120BA0 InitCrashRecord

FUNCTION: 0x00120ba0
esc608: matched (was 24; permuter move_stmt + dp, cleaned up). car=EAX, old and slot on the stack, ret 8.
Turns a free pool car into the crashed copy of `old` (a traffic car hit by a racer): copies its snapshot
(0x120EC0 into +0x1360), the definition's part matrices (def +0xD00 -> +0x1560, def +0xB80 -> +0x13E0, with the
part masses at +0x18B0), binds it (0x122830 sets +0x204 to the snapshot's matrix), copies the matrix to the world
and previous-frame matrices, the audio record, the inertia box (0x109BB0), and the speed/velocity along +Z.

esc608: the car is the EAX parameter cast at each use (CAR); a `char *car = (char *)carp` copy, or the
counter declared before the memset/CopySnapshot, changes the loops' homes (24 and 119 vs MATCH).

esc575: Func_114910's ReleaseCar call goes through this forceinline helper (esc500: a call written in an inline
candidate carries no aligned context). Written directly, it gave ReleaseCar 0x1A3970 this=EDI/car=ESI and
RestartDriver 0x111680 an `and esp` frame with car on the stack in the whole-program link (ltcgfull sublink
surfaces + trafficmodels); through the helper both keep the game's convention (this=ESI/car=EAX, car=EBX).

## 0x00114910 CEntityTable::Func_114910

FUNCTION: 0x00114910 ?Func_114910@CEntityTable@@QAEXPAUCEntitySlot@@HHHHH@Z
h2c 97 -> MATCH: Func_10E580 declared (table, owner, index); its `Left` notes below are superseded. (esc508 131 -> 97: ResetRouteFields is the matched CTrafficCar::Reset 0x1A0940 body (flags read into a local first, the game's `mov dl,[eax+0x4b]` early; 120) and the driver's Unlink/Clear stand-ins are call-free with the game's clobber sets (the game keeps -1.0f in XMM2 across both calls for stopDistance and m_11C; 97). The callee-saved homes now equal the game's (old note below is stale on that). Left: scratch rotation from the Func_10E580 call set-up (the game loads racerSlot between the count and the car pointer) and the recursive calls' argument load order; tried: a shared `float none = -1.0f` (no change). Older note: block layout, the 4x unrolled free-record scan and all callee calls match; differs: callee-saved homes (game this=EBP, other=EDI, old car=EBX, ours this=EDI, other=EBX, old=EBP), the game pushes `a` raw to BreakerAddTracked (ours setne from the bool conversion; the game's `a` is probably a bool param) and loads other->obj once less; tried: one build only (budget))

## 0x00114F30 CSlotContact::Func_114F30

`const CMatrix &Matrix() const { return *m_matrix; }`
n4x: read through this getter the car keeps EBX (0x115130)

One manager or crash-pool object inside the radius: a random push, applied with ApplyForce.
m41x: d (the push direction) and rv (the random offset) are CarMgrCall's own locals, one pair for the cars' loop and both pools:
that makes every stack slot the game's.

`float spin = o->m_1CC;`
n4x: a named value (see CarMgrCall's note)

esc500: the call to 0x111750 sits in an inline helper. A call written in CarMgrCall's own body (an aligned frame)
carries its aligned context, which re-homes 0x111750's callee-saved register params on the stack (mgr pushed,
ret 0xc); a call expanded from an inline function's body does not, so the game's racer=EBX / mgr direct form
needs this (0x111750 93 -> 44, 0x115130 610 -> 604; ltcg-matching.md "esc500").

## 0x00115130 CarMgrCall

n4x 21 -> MATCH, plain C++ (no volatile, no pin): the car's matrix read through a const reference getter gives the car EBX (21 -> 6); the rest was the
operand order of `t * scale * spin` in the two pools. The load of o->m_1CC goes through an optimiser temporary, and it stands behind the scale only when
that temporary's number is 0 mod 4, in both loops: the loops name g_carMgr in place (no local) and `spin` has a name (that makes the distance between
the two numbers 0 mod 4), and the named `dist` of the traffic loop moves both to 0. Any edit in front of the pools can move them again.
What counts for the rest: range and force through two inline lookups with an early return (h9v), one d and one rv for the whole function (m41x),
0x111750 called through BlastHitCar (esc500), the last loop's target copied by component (m2v). History: docs/research/batches/m41x.md, n4x.md.
FUNCTION: 0x00115130 CarMgrCall
The shock wave of a crash: pushes nearby traffic, racers' cars, manager objects and crash-pool objects.

`CVec4 d, rv;`
m41x: push direction (cars and pools) and random offset (pools), see BlastObject

Behaviour fix (h11v): the game compares with entry k itself (0x1156B0), not with the one
before it. While the list grows, that entry is the new slot, so what it holds there decides
how far the car moves up: the original's own bug, kept.

Classifies a contact between two entity slots (cars, crashed cars, walls), runs the handler for that pair
and, for two plain cars with locked parts, spawns the debris for both and tells the breaker scorer.
The game calls Normalise (0x11640) and the negation (0x11570) out of line; they are called through member pointers so
they stay out of line under inline_depth(1). The depth is 1, not 0, so that CarHit112170 is inlined: a direct call to
0x112170 from this body (which holds the CVec4 `dir`) re-homes 0x112170's EBX `player` on the stack under LTCG, a call
from a forceinline wrapper with no aligned object does not (esc44; the game passes it in EBX).

esc348: HandleCrashedPair from a wrapper too, for the same reason two levels down: a direct call left
CCrashObj::Init's EBX `vec` (HandleCrashedPair -> 0x114730 -> 0x11A020) on the stack, so 0x114730 kept
`slot` in EBX instead of the game's ESI.

esc72: Normalise and the negation are called from these wrappers (inlined at depth 1, so the calls inside them are at
depth 2 and stay out of line) rather than through member pointers: a member pointer takes the function's address,
and an address-taken function keeps plain thiscall (this=ECX) for every caller, while the game's copies take
this in EAX (0x11640, 0x11570: 10 matched callers differed at their call in the final link).
(SlotNormalise is defined above Func_113960; the negation is written at its one call.)

## 0x00111CD0 CSlotContact::Func_111CD0

h9v 457 -> MATCH: no slot locals: `a` / `b` are read through the members at every use and the kind tests take the slot
(457 -> 204: that also puts each arm right after its own condition); the cars read again after Normalise (67), `-dir`
written at the call (14), one `def` for both cars (0). With `sa` / `sb` or type-byte locals: 320-392.
FUNCTION: 0x00111CD0 Func_111CD0 (history: w49g 457 no change; layout read from both listings: for `(A && B) || (C && D)` the game emits A-false -> C, B-true -> THEN (forward), C-false -> ELSE, D-false -> ELSE and falls into THEN (so THEN sits right after the condition and the next else-if follows the arm); ours ends the second pair with `cmp bl,3; je THEN` and falls into the next else-if's conditions, so every else-if condition precedes every arm (arms land in the order 1, 3, 2: the THEN blocks are sunk, not source order). The game also re-reads `mov al,[edi]` (sa->type) at the head of each else-if chain while ours reuses BL; w25a 457 (was 467 in this TU's last build; no source change this wave); tried, all 456-457: ta/tb type-byte locals (head tests only, or all), both slots loaded before an `||` of the two ==8 tests, the whole else-if chain inverted (`if (!c1) { c2..c4 } else { arm1 }`), the c1 condition in a `bool` local: VC canonicalises them all to the same layout; the layout difference is not the source order: ours emits every condition of the chain first (arm1/arm2 bodies after the IsCar tests, 110 moved rows), the game places each arm right after its own condition and ends it with `jmp 0x111E53`; the conv lines naming 0x1135E0/0x10C550/0x11570 are call-pairing artifacts of that reordering (symbols.csv has 0x1135E0 = HandleCarContact, 0x10C550 = CrashKindIsLow); esc448 467; re-enabled esc44; the shape, this=EAX->ESI copy and tail calls follow the game; differs: the game keeps the sa/sb type bytes in DL/CL and the slots in EDI/EBX, ours caches a type byte in BL and spills sa, so the register homes and frame offsets shift; tried (p406): ta/tb locals vs direct reads)

esc634: BEHAVIOUR FIX: the breaker call is inside this if (game 0x112111 `je 0x112150` skips
the call at 0x11214b); ours called it on every hit with fA/fB uninitialised outside a replay.

`case 3: return 0;`
k3p: one arm for both (an arm each moves the caller's scratch registers on by one)

## 0x00110AF0 EntityBankUpdate_110AF0

FUNCTION: 0x00110AF0 ?EntityBankUpdate_110AF0@@YGXPAXM@Z
k3p 14 -> MATCH: racer, spin, kind, fx as locals (23, only registers left) and DebrisKind's cases 1 and 3 as one arm: every
arm of a switch takes a scratch register for its result, also when two arms are merged afterwards.
(formerly NONMATCHING, h3c 68 -> 14 with no source change:the driver no longer pins its address (a pinned function has no aligned entry) and its caller is aligned; left: the last loop, DebrisKind's mode in EDX (game EAX) and fx (+0xCC4) loaded before the switch (game after); racer, spin, kind, fx locals in that order give all the game's instructions with racer / kind in EDX / ECX for ECX / EDX (23), `int kind = 0` in the helper the right registers with the xor hoisted (18), ~60 forms. h2c 182 -> 68: `last` was VC's own strength-reduced `numActive - 1` (175), the pair test uses `short ia, ib` and slots[ia] / slots[ib] per use (157), each bit loop has its own 64-bit bit shifted at the end of the body (99), IsCar() (93), DebrisKind as the call argument (84), `s++, i++` in loop 1 (78), `if (w->isMin)` with a store per arm (68). Left: 54 of the 68 rows are one dead dword at the bottom of the game's frame (0x224 vs ours 0x220); the rest is the last loop's set-up: with the switch written inline (77) every instruction agrees and racer / kind sit in EDX / ECX where the game has ECX / EDX, as if the game used one temp more before it (tried: HasContact helper, kind / spin by reference, call helper with either order, copies of kind / spin, def / owner / pos locals, bool reads). Older: w49l 240 -> 182: (1) the sweep base is a view macro `((SSweep *)(bank + 0xE5F0))`, no cached local (a local keeps the base in ESI across the first loop and qsort: 303; the game re-forms the lea); (2) `SSweep entry = sweep[e]` dropped, the type test reads sweep[e].isMin (the copy was 5 extra insns and 2 slots: 249 -> 203); (3) the PreStep loop walks `s++` (an index loop makes VC pick the highest-offset field as the induction pointer, [esi - 0xC]; a walked struct pointer gives the game's [esi + 0xC] with esi = &slot[0]: 203 -> 182); left: the first sweep loop's induction pointer is &sweep[i].isMin (+6) in ours, the element base in the game (a walked `w++` gets the base but then CSEs `lea esi,[ebp+0xE5F0]` with the qsort argument above the loop test: 260), e / numActive / last / k / cur slots (game e 0x14, k 0x18, numActive 0x1c, last 0x20, cur 0x24; frame 0x224 vs 0x21c), the game keeps ia in EBX and ib in a slot where ours keeps a in EBX and reloads active[k]; tried: `ib, ia` declaration order (225), `last` at function scope (190); earlier w4b 315 -> 240: the sweep entry is copied (`SSweep entry = sweep[e]`), the overlap test is two nested ifs with the last x test written `a.0x84 < b.0x94` (the operand direction of the comparison changes the code, as in CarMgrCall); permuter 240 also hoisted `char t`/`racer` to function scope (not kept, no gain after the nesting); NONMATCHING score 315; esc438: the aligned-frame remark is stale, ours is frameless too (sub esp,0x21c vs the game's 0x224: one 8-byte slot short); the game re-forms `lea eax,[ebp+0xe5f0]` for each sweep loop and for qsort (ours keeps the sweep base in ESI), keeps `cur` in [esp+0x24] and loads *cur / active[k] as shorts before the movsx; tried: PIN_FUNC in driver, count reloads in the first loops, `short sa = *cur, sb = active[k]` locals (315))
Promoted from the MVP draft (behaviour unchanged). Suspect: the ALIGN_NEED stand-in of SpawnDebrisPiece makes this an aligned provider.

`#define sweep ((SSweep *)(bank + 0xE5F0))`
w49l: a view of the bank, not a cached local (the game forms the base per use)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`int g_3EBDC4 = 1;`
0x003EBDC4 (q27x: nothing reads it)

`const char *g_cadCfgPath = "../Export/ValueDB/Physics/cad.cfg";`
0x003EBDC8 (q31x: from crashdirector.cpp)

`float g_3EBE58 = 800.0f;`
0x003EBE58 (q27x: nothing reads it)

`float g_3EBE78 = -0.2f;`
0x003EBE78 (q27x: nothing reads it)

(q27x) Names for the debug menu, which the retail game does not have: nothing reads them. The surface names are the collision surfaces in the
order of their numbers.

`CTuningBank g_tuningBank;`
0x00478A50 (p8x: with the slots, once g_cullTotals)

`= 0` written out (q34x): the game has the three in LTCG's block of such globals, not with the plain ones.

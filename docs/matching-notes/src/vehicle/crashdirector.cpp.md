# Matching notes: src/vehicle/crashdirector.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

---- The crash start (round 51 draft; esc685: built everywhere, stand-ins in harness/vehicle/crashdirector.esc685.cpp). ----

## 0x0010C3B0 __declspec

FUNCTION: 0x0010c3b0
Signed angle in degrees from a to b about axis (0..360). The cross product is open-coded with
the shuffles in a1, a2, b1, b2 order (Vec4Cross's a1, b1, a2, b2 order schedules differently).
esc516: `extern inline` (COMDAT): callers spill across it (2 of 8 sites, none kept); neutral in the harness.

## 0x0010C550 __declspec

FUNCTION: 0x0010c550
h9v: `extern inline` (a COMDAT): 0x113960 reloads `pair` from the stack after its call, as for a standard clobber set.

## 0x0010C5F0 Func_10C5F0

`char tag[16];`
one tag buffer shared by the seven expansions (esc641/esc644: the game's single frame slot)

## 0x0010CD10 Func_10CD10

esc659 (0x10CD10, 7 more forms, none below 8): the Dot call behind an inline wrapper (FlowDot, or a by-reference
helper with a named result) 8 (still forwarded); an inline helper holding the whole straight body and returning
kind 37; an inline `bool Behind(row, c) { return 0 > row->Dot(c); }` tested directly or through a bool local 31;
a copy of `contact` as the Dot argument 287; the rng call hoisted between the Dot and the kind select 192.
FUNCTION: 0x0010cd10 (f4a 8 -> MATCH: esc658's "second live use of dp that folds away late" is a second compare, `if (!(0.0f > dp) && !(dp < 0.0f)) kind = 2;` (also 0: nested `if (dp >= 0.0f)`, `&& dp >= 0.0f`; not: `dp >= 0.0f && !(0.0f > dp)` 25, if/else-if arms 168, volatile kind 8, one function-scope `side` for both Dot results 8). Earlier, esc436: 309 -> 8; left then: the game stores `kind = 1` after the Dot call (`call; xorps; comiss; mov [esp+0x18],1; ja`), ours before it; tried for that: ternary (150), if/else assignments (150), one `kind` shared by both arms (8); esc569 (all 8 unless noted): `int kind = 1` before the Dot call, Dot inline in the test, `kind++`, kind declared at function scope, a `const CVec4 *row2` / `const CVec4 &c` local, a named CCarView pointer, the f[4] store through a named `int *` local (one or both arms), a call-free CRandom::Float stand-in (driver), a `bool neg` local (176), `kind = 2; if (0 > dp) kind = 1` (168), permuter 600 s mix 363 variants; the matching first arm has the same store-before-ja shape, so the second arm's Dot call is what lets ours hoist the store. esc658: the game's arm 2 is the SELECT shape (`call; xorps; comiss; mov [kind],1; ja; mov [kind],2`), which ours emits only for a diamond (`kind = 0.0f > dp ? 1 : 2`, if/else, goto, switch, an inline helper returning the ternary: `call; xorps; comiss; mov edi,1; ja; mov edi,2`), but the diamond's kind then takes EDI for the whole function (the rec pointer `table + index*0x3C` is spilled to [esp+0x18], mode/m move into EDI: 150); arm 1 written as a ternary gives the same code as the straight form (8), so the game's source is probably a ternary in both arms and the open question is why its kind stays in the slot shared with f/mode. Every straight form keeps `mov [kind],1` above the call whatever the statement order (8 each: a `SideKind(float)` inline/forceinline helper with the straight body, `dp = Dot(), kind = 1` comma, dp stored into len / angle / f / dt, `!(dp < 0)`, a zero local, a one-pass while); diamond + CONV_EXPOSE(kind) 125 / straight + CONV_EXPOSE 85 / shared exposed kind 31 / CONV_EXPOSE(dp) 50 (an exposed local gets its own slot), CONV_STACK(kind) 150, diamond with one kind shared by both arms 150, `2 - neg` forms 167-168, a `double dp` 37, a `float *rf = table->rec[index].f` local (straight 196, ternary 184), diamond + a named `int *done` / CONV_STACK(mode) 150. Cause of the hoist, proven: VC forward-substitutes the single-use `dp = Dot()` into the compare, so the IL is `kind = 1; if (0 > Dot())`; with CONV_EXPOSE(dp) (a def it cannot forward) the straight form gives the game's `call; xorps; comiss; mov [kind],1; ja; mov [kind],2` with rec still in EDI, but dp then owns a slot and a `movss [dp],xmm0` (50: 30 stack-slot rows). So the game's dp was a real, unforwarded def that left no store; forms that did NOT block the forwarding (8 each): dp as a field of a local CVec4 / float[1] / struct / union, as d0.x / d0.w / vel.w, a dead `if (0) dt = dp` before or after, `while (0)`, an unused copy, a `dp;` statement, `dp = dp`, a dead `dp = 0` afterwards, `kind = sizeof(dp) / 4`, the amount expression inline in the call; the ternary as the call argument (with or without dp, amount inline or not, both arms) 150-164. Next idea: a second LIVE use of dp that folds away late. esc436 fixes: rng.a converted as unsigned (behaviour fix: the game's fild+2^32, the whole k/amount expression then runs on x87), the Func_125100 point re-read through car->m_matrix, m_D0 copied to a local before Length() (the game's int copy), Dot called on the row (0x13C60 this=ECX))

f4a: dp is tested twice (the second test folds away): with one use VC forwards the call into
the compare and stores `kind = 1` above it; the game stores it after the comiss.

## 0x0010D1C0 Func_10D1C0

The game calls CVec4::Dot (0x13C60) out of line for 0x10D490's `dist` only: under inline_depth(1) the header
inlines expand, the Dot inside this wrapper sits at depth 2 and stays a call (playercarrumble's WheelDot, esc265).

## 0x0010D490 Func_10D490

FUNCTION: 0x0010d490 (f4a 15 -> MATCH: `d = FlowPredict(target, 1.0f); d -= m->row[3]` (15 -> 8: the target's row is loaded after the product and m's row before it; 9 forms with the header operators and Vec4Add/Vec4Sub stayed 15-29, the helper with a `CVec4 r(row3)` copy first 172), and the last arm's `f = rng->Float(); f = f * 0.25f;` as two statements (8 -> 0: the fmul then follows the m_steer compare; `Float() / 4.0f`, `*=`, a steer local 8, if/else arms 45-59). Earlier: w23a 202 -> 15: CRandom::Float stand-in is the real leaf body (harness/vehicle/crashdirector.p301.cpp; the opaque g_fp301 call let ours keep r1 on the x87 stack across the 2nd Float call, the game spills it: 202 -> 133), `lim = min(lim, k*0.5)` written as `if (k * 0.5f < lim) lim = k * 0.5f` (k*0.5 used twice keeps `half`/`k` before the speed test: 158), the wheel scan a plain `for (w < car->m_numWheels)` and `if (allOn == true)` (-> 133 .. 84 .. 19), the last two Func_125100 calls use `car->m_matrix->row[1]` (re-read after the calls, not `m`), the 75/15 exit as `!(Abs(a) > 75) && !(dist < 15)`, `CVec4 d(row3); d += vel*1.0f; d -= m->row[3]`; left (15): the game loads m->row[3] before the 1.0f temp (xmm1/xmm2 swap in the first block) and delays the x87 `fmul 0.25` of the last arm after the m_steer compare (ours multiplies at once); earlier note: first draft: structure/callees/constants written from the disassembly; differs: the game calls CVec4::Dot (0x13C60) out of line for `dist` and keeps m in a stack slot, ours inlines it; rng is loaded at entry (game: just before the Float call); g_flowTune[3] is hoisted into XMM1 in the game; tried: CONV_STACK(rng), /d2 inliner thresholds (made it worse for the TU, removed); esc180: one Abs(a) test guarding both turn arms with m_steer re-read per use (462 -> 408), an x87-returning CRandom::Float stand-in (408 -> 350); esc438: 350 -> 202: the first Dot through FlowDot (defined under inline_depth(0), so its own body keeps the call; the function under inline_depth(1)): 269; g_flowTune[3] in one `maxSteer` local: 265; CONV_EXPOSE(a) (the game re-reads a from its slot): 223; `half` named before `+ 0.5f` (else (x+1)*0.5): 211; speed = m_vel.w local and `r1 = Float() - 0.5f`: 205; `!(dist < 15)`: 202. Left: the game computes k before the `speed < g_flowTune[0]` test (ours sinks it into the if), 0.5 held in XMM3; the towed arm's r1 kept in a slot; best score 202)

`float maxSteer = g_flowTune[3];`
esc438: one load (the game keeps it in XMM1), 269 -> 265

`CONV_EXPOSE(a);`
esc438: the game keeps `a` in its stack slot (re-read per test): 265 -> 223

`float half = (maxSteer - Abs(nv)) / maxSteer * 0.5f;`
esc435: named, else VC folds to (x + 1) * 0.5

`f = f * 0.25f;`
f4a: its own statement (the game multiplies after the m_steer compare)

## 0x0010DCA0 Func_10DCA0

`int   quadA;`
+0x08 Func_10D9E0 of the own box (esc685: quadrant at +8, edge at +0xC; the draft had

The crash table's per-slot records (i8p: indexed as a typed array, not by byte arithmetic: 0x10DD20 139 -> 63).

## 0x0010DD20 CSlotCar::Func_10DD20

h5v (193 holds, 32 forms): each point copy in its own block, the TransformPoint result named by reference (241-266), five
forms of CrashCopyVec4 (void 193, returning 233 / 388), one matrix per car (221), the quadrant test as an else-if chain
(230-259), four spellings of the record address (193). In the game la / lb rank above the call temporaries.
FUNCTION: 0x0010dd20 ?Func_10DD20@CSlotCar@@ (k2p 63 -> MATCH: the game's slot table shows one kick strength `b` for the pair and the wall arm (63 -> 25) and the fast hit's point `p` as a local of its own (-> 0). Older notes: i8p 140 -> 63: the slot's record as an element of a typed array, Func_10D9E0 without its pin; only stack slots differ now. i3v 144 -> 140, frame 0xC8 as in the game: lb's block ends with lb's last use; left: the slots {la} 0x20 and {lb, v, q} 0x40 are exchanged (about 400 forms of the scopes, orders and reuse), the record's address. h16v 167 -> 144: the harness's Is390 is a real leaf (164), la reused for the fast hit's point, lb in a block to the end of the arm, the three transforms with both calls out of line at the statement (the third site called a wrapper before). Left: slot roles, game {first transform's result, lb, v, q} at 0x20, {la, p} at 0x40, racer at 0x3c between them, frame 0xc8 (ours la / p at 0x20, frame 0xd8); flags / fwd and boxB / fwdB slots swapped; `lea eax,[ecx+edx]` for the record. h13v 167, no change: 177 forms of the la / lb / inv / q / p scopes and orders, the transform as a helper (by value or into a reference), the record's address. h11v 168 -> 167: the wall test's Dot is called on st.b with the car's forward row (argroles.py: ECX / EAX were exchanged); h8v 193 -> 175: Func_10D9E0's parameters are (pt, box, quadrant, edge); h3c 214 -> 193: la / lb at the pair arm's scope; the frame is 0x10 too big because the game puts the first TransformPoint temporary in lb's slot and the later ones apart (0x20 / 0x50 / 0xC0, operator= results 0x50 / 0xC0 / 0x50) where ours keeps one slot for all three; worse: named points (241-266), a point helper (642), q / p reusing la / lb (206-226), v at the outer scope (231). esc685 916 -> 214, harness-visible now: the game's convention (this=EBX, zeroA=EAX, slot=ECX, table/zeroB pushed, ret 8), same instruction count +-2, and the caller Func_10DCA0 0x10DCA0 keeps its MATCH against the real body. What fixed the convention: the body follows the game's structure (pair arm first; one `inv` assigned twice; row-2 pointers fwd/fwdB kept; TransformPoint 0x13CA0 and operator= called out of line; the kick strength a float local stored once per arm; ClampF; the two tail arms each store the whole record) and the params are declared stack-first, EAX one last (esc224: declared (zeroA, slot, table, zeroB) slot took EAX). Left: 86 stack-slot rows (game frame 0xC8: lb/v/q share +0x20, la/p +0x40, temporaries +0x50/+0xC0, inv/st +0x60; ours la +0x50, lb +0x60, inv +0x70: a namesearch.py / scope job), `lea eax,[ecx+edx]` for the record address, lea order at the two Func_10D9E0 calls; 3 variants)
The crash start of a racer's car (this=EBX, crash=EAX, slot=ECX, table and pair on the stack, ret 8). Tells the
game mode (slot 18) and the car (slot 2: crashed state, flow message 0x15, jolt), then fills the slot's crash
record: a car pair (pair != 0) picks a kick from the contact quadrants (Func_125380 + Func_125100 up the car), a
wall hit (pair == 0) kicks a head-on car (fwd . wall normal < -0.707) twice by table+0x590. Then the crash time
(3 s in a race) and message 0x13 to the player's flow (the crash camera and HUD).

`{`
i3v: closing this block at the last use of lb gives the game's frame (v and q share its slot)

## 0x0010E610 SetPartTarget

FUNCTION: 0x0010e610
(history: was NONMATCHING: ours does `or byte ptr [eax+0x1015],0x18` where the game loads the flag byte into BL, loads the time into XMM0, then ors and stores; tried: struct copy, int fields, float/flags locals, second pointer copy, time store before flags, raw unsigned char* flags, raw int* target at +0x1000 (16 -> 12), bitfield view of +0x1015/+0x1016 (35, worse); suspect: the flag RMW is a separate load/or/store through a local or an inline helper; best score 12)

The game's 0x10E690 holds CVec4 temporaries and still passes 0x10EC10's `this` in EBX. A direct call from a body
with any 16-aligned value (even an __m128 expression) re-homes that EBX on the stack under LTCG; a call made from a
forceinline wrapper with no aligned object of its own does not (esc44: the pre-inlining direct caller decides).

## 0x0010E690 Func_10E690

h9v 2 -> MATCH: the box copies are one {hi, lo} struct, and direction, TransformPoint result and offset are separate
locals that share the slot below it. The copies go through `.v`: in the whole-program link operator= was called.
FUNCTION: 0x0010e690 (history: h8v 57 -> 2: the tail draw's mean summed in two statements (57 -> 17), oth->m_matrix read
into a local before the TransformPoint call (17 -> 2: ends the register rotation). h3c 134 -> 67: `oth` set in each arm of the both-dynamic test (carA is no longer spilled: 44 points), a
`spd` local read inside the id test and tested before it is divided by, the 0.5f splat written out; left: dyn->m_matrix is loaded above the
speed division (that starts an EAX/ECX rotation), TransformPoint's result temp has its own slot (frame 0x68 for 0x58; `CVec4 rel =
TransformPoint(..)` with a separate direction vector gives 0x58 but puts that vector in lo's slot: 97), and the two halves of the last
threshold are folded to one fmul (LerpF, weights as arguments, / 2.0f, doubles, casts: no gain).
w50a 163 -> 134:one CVec4 `rel` for the velocity direction, the transformed point and the offset
(`rel = TransformPoint(..); rel = Vec4Sub(rel, ..)`): the frame's vector slots now follow the game's (rel at [esp+0x38], hi 0x44, lo 0x58;
stack-slot rows 9 -> 3, insns 349 = game); `CVec4 rel = TransformPoint(..)` + separate v 156 (v shares lo's slot), v in a block 156, hi/lo copies
first 214-217, dyn/oth initialised at the declaration 461, `mb` local for the second shift 206; left: the TransformPoint result goes through a
temporary at [esp+0x68] (game: straight into rel's slot), carA spilled to [esp+0x18] because the first shift temp takes EDX (game: EBX, carA stays in EDX),
carA/carB loaded before the first comiss (game: between the comiss and the jbe). esc458 623 -> 163:the selection as `if (aStatic) {..} else if (!bStatic) { both dynamic; goto tail; } else {..}`
(the old `else { dyn=..; if (!bStatic) {..goto tail;} }` put the both-dynamic block at the function end: 508 -> 194),
hi/lo copied with `.v` (movaps, not the copy-construct's four dword moves), MinF clamps, the speed divide through
_mm_load1_ps(&spd), the CrashRand thresholds as argument expressions (623 -> 607), `CVec4 tp = TransformPoint(..)`
before Vec4Sub (the game calls TransformPoint before it sums hi + lo: 194 -> 163; a const reference is the same);
left: ours spills carA ([esp+0x18], frame 0x68 vs 0x58) because the both-dynamic `1 << carB->m_slot` temp takes EDX
where the game uses EBX, and the tail folds `fval * 0.5f + local58 * 0.5f` into one multiply (game: two fmuls; two
named halves 203, worse); no better: the state tests through a `return s==2||s==0||s==1` helper (same), `spd` hoisted above the
id test (178))

## 0x0010ED30 Func_10ED30

`if ((v - 8000.0f) * (1.0f / 17000.0f) > r)`
literal: the value's address is the pool's (q24x)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
==== end of data ====

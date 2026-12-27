# Matching notes: src/traffic/traffic_r378.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

traffic_r378. Part of C_vt_003B1188.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

esc665 (esc500/esc568 wrapper): DetachPart sits in the aligned context of 0x123000's callers (that is what keeps its
`car` on the stack, as in the game), and its direct CarMgrFind call passed that context on to BindMgrObj 0x1069C0,
which lost `part` = ECX in the whole-program link. Cut here and at 0x123000's own CarMgrFind call
(playercarrumble.cpp CrashFindWheel), not at 0x123000's callers (esc661/esc663: that also freed DetachPart).

esc687: the same cut for the crash-kind sound. Called straight from DetachPart, CTrackAudio::Func_14FC30 handed the
aligned context on to Func_14FE60 0x14FE60, which lost `pos` = EBX in the whole-program link (hubscan:
playercarrumble.obj at depth 3, path 0x11BE50 -> 0x123000 -> 0x125A50 -> 0x14FC30 -> 0x14FE60).

The wheels as this function sees them (t7x): two member arrays of the car. Written as m_wheels[i] / m_wheelMatrix[i] at every use, the stores to a
wheel are free of the matrix pointers and both loop pointers are set up in the game's order (26 -> 12); a wheel reference or raw offsets do neither.

The crash-part tunables: a block of .data floats beside g_crashWheelLever (0x3EBF84), each read from memory
by Func_126D40 / Func_126520 (f39d: they were `static const float` stand-ins that fold into pool literals).

`extern CVec4F g_gravity4;`
0x0040A8A0 (0, -20, 0, 0) .data; defined in src/vehicle/C_vt_003B1108.cpp (esc487/esc489)

esc687 (esc568 wrapper): Func_126520 is an aligned frame; called straight from it, CTrackAudio::Func_14FC80
0x14FC80 lost its EBX `pos` to the stack in the whole-program link (hubscan: this object, depth 1).

## 0x00125100 CSlotCar::Func_125100

FUNCTION: 0x00125100 ?Func_125100@CSlotCar@@
Matches since i4a: Func_151490 takes (pos, t, flag), so the scale is pushed after the flag's compare is evaluated
(i4v's finding). The notes below are from before, when the flag came second (13; best score then).
(f4c: a __forceinline wrapper (+0x20E store, then the Func_151490 call) with the compare as its argument gives the same code (13); 12 lines in the last 15 instructions, scheduling only: the game compares the state byte in memory (`cmp byte ptr [esi+0x215],1; sete cl`) after the world-time store and loads the scale for its push after that store; ours loads the byte into a register and the scale earlier. Body, frame (and esp,-16; 0x50), branch layout, kick slot and XMM use otherwise equal; tried: state1 inline/early/ternary/char, 900 s permuter, p591: bool field / bool-only / !(!=1) / int cast / volatile ptr / scale copy / byte ptr local / 0x20E store order (all 12-13 lines); sv50_10: CONV_STACK(scale) / CONV_STACK_ASM(scale) no change; suspect: instruction selection of the byte compare, cmp-mem form when the load is not coalesced with the sete register; best score 13; this=ESI, ret 0xC)
f38d (13, unchanged; 30 more forms): `cmp byte ptr [m],imm` + setcc with instructions between them occurs once
in the game's code (here; build/agent_f38d/findpat.py lists the 10 cmp-byte-memory + setcc sites). Ours always
splits the byte load off and hoists it; the game keeps the compare whole right after the +0xFFC store and does
not hoist the `scale` reload above that store either. Same code (13): the +0x20E store before the call statement
with the compare inline / a bool local / a char local / a ternary, char / bool / bit-field / uchar-local views of
+0x215, a `vol` copy of scale, `*(&scale)`, a `float &` for the scale update. 12 (the game's cmp, mov, push, sete
order, but the byte load first and the +0xFFC store sunk behind the push): the compare before the +0xFFC store
statement. Worse: +0x20E before the time store / the kick stores 21, the compare before the kick stores 35, an
if-set bool 23, a masked dword test 14, scale's address into _mm_load1_ps 118. The x1.2 update through an inline
`float &` helper or a `float *` (scale made address-taken, to keep its reload behind the +0xFFC store): 13.
f42a (13, diagnostics only, build/agent_f42a/gen_125100.py): the byte load stays split from its compare with
the +0x20E store removed (17), the +0xFFC store removed (23), a literal scale (26) and an int-wide +0x20E store
(16), so neither store nor the scale push is what separates them. ptrescape's ESCAPES-OURS rows for ApplyForce /
Func_151490 are not the cause either (the rows are in the last 6 instructions, after both pointers are dead).
0x120F30 has the same field pair as `m_20E = (m_216 == -1)` (cmp byte [esi+0x216],0xff; sete dl; store).
The crash kick of a car: an impulse dir * 10 * mass (+0x1F0) * scale at a body point picked by the flags
(8/4: the side box extents +0x1D0/+0x1E0 along -right; 0x21/0x42: front/back +0x1D8/+0x1E8 along fwd, scale
x1.2; upside down: +0x1D4 * 0.8 along up). Flags 0x90 add the impulse to the force +0x110, otherwise only its
torque is applied (ApplyForce, then +0x110 restored). Sets the damage block's kick state (+0xCC4 -> +0xFF0,
+0xFFC time, +0x1015 |= 6 for flags without 0xE0) and plays the crash sound.

.data, not .rdata: tunables (q34x: statics of this function); loaded before the scale they multiply.

## 0x00125490 CCarView::Func_125490

h1d 229 -> MATCH: each corner in its own block with its scale factors copied to block-scoped floats first, then
`_mm_mul_ps(v, _mm_load1_ps(&f))` on them (CVec4::operator*(float) copies each factor at its product into one shared
slot; the game stores them all first, each to its own: 229 -> 48); the six corners are one array, whose dead element
stores keep the game's frame (44 -> 0). 0.707f is read as g_k3B1A20[0] at each use (a named k: 62 to 90).
FUNCTION: 0x00125490

## 0x00125BF0 C_vt_003B1188::Reset

FUNCTION: 0x00125bf0
esc141: the wheel loop indexes from `this` inside the body with an if/else store (the pointer IV is set
up after the guard), and the part loop walks a `char *b` from `this` with the absolute offsets
(base +0xD50 and the game's add-before-inc order).

## 0x00125E20 Func_125E20

FUNCTION: 0x00125e20 (t7x 141 -> MATCH, 40 builds, on m10s's scratch form of 23)
The equal arms and the volatile read are needed for the match (without: vR 136, t1 6, mag 167). COMPUTED: slotorder.py: t1's slot stands behind k5's only if
`* k5` is evaluated in front of `* t1`, so `mag` is written first and the arms of `mag += edge` keep both statements in place; `edge = 0.0f` numbers
edge in front of mag (operand order of the sum); regorder.py: with `stiff` as a web the frame time is coloured before c2.
History: i1v 498 climb builds and h3d 476 toggle combinations 141.
h2d 280 -> 141: `at = Vec4Add(up, P)` (operand order, the largest step), `G = (-1.0f / len) * mag`, the two impulse scales
written inside the product, `up` before `pivot`, fwd assigned before right, vF a const reference to the Dot result.
About 700 combinations of term parentheses, orders and named products tried. Left: the home of `right` (see w51i) and the scalar slots.
w51i (280, unchanged): the register diff starts at `right`: the game holds it in XMM3 and the Dot temp / 999.0 / vR^2 sum in XMM4 (so len
stays in XMM4 to the end: `mulss xmm0,xmm4`, `divss xmm0,xmm4`), ours holds right in XMM4 and the short webs in XMM3 (len reloaded
from its slot). Declaring `CVec4 fwd, right` first: same code; `const CMatrix &frame = i < 2 ? A : *bm` for both rows: 396 (worse);
escadd.py over g_frameTime/g_crashWheelLever/g_worldTime/g_trackAudio: no change. Lead: `right` needs a higher allocation priority than
the short temporaries (one more use?).
w49o 336 -> 280 (instruction count 358 = the game's): the two ApplyImpulse calls share their argument locals as the game does
(slots 0x148/0x158 are `imp` and `at` for both calls, `up` is reused: `CVec4 imp = right * side; .. imp = fwd * lon;`
`at = Vec4Add(pivot, up)`); the vector slot table (slotrefs.py) now agrees with the game from 0x138 up. Left: the scalar
slots (ours len at the lowest slot, the game's coneNeg/ratio/k5; the game reloads len from a register, ours from
the slot) and scheduling. Tried: 999.0f as an opaque g_k3B1A24[0] (336 -> 347: the game's two loads are separate
instances, keep the literal), `roll = radius * spin` (same code).
esc193: 596 -> 334. The driver now links with the game's inliner thresholds, so TransformPoint 0x13CA0 is called
out of line (the blockscan cluster `movaps add lea push lea mov movaps call`); the wheel radius is read from the
wheel at each use (a local gave `1/r` reciprocal-multiply CSE and a slot), and the wheel pointers are indexed per
iteration (their set-up then follows the count guard as in the game). Left: register homes of right/fwd in the
Dot block, the slip-curve and impulse blocks' scheduling; best score 334.
Older note (first attempt, written from the disassembly): the game takes car in ESI and a stack frame of 0x1e8 with
the loop's wheel pointer at [esp+0x24]; ours takes car in EBX (0x1f8), the stand-in Rotation 0x11900 is called
with the axis in ECX (the game: EAX, slot pushed) and the first spin store/clamp is folded into one store.
Not tried yet: separate store of speed/radius before MinF, a stand-in Rotation with the game's convention
(see harness/ai/C_vt_003B1204.vec4.cpp HarnessRotUser), CONV on the car pointer.
One crash step for the wheels of a wrecked car (car=ESI; from CVehicle::CrashStep 0x123000): every wheel that
is still on and not blown off (damage +0x4AC) spins down to the speed of the ground under it, and a friction
force from a slip curve (an integral of sin over the slip angle, scaled by the frame rate) is applied twice:
sideways along the wheel's right row at the wheel's contact point, and along the wheel's forward row at the
body origin (both a little above the ground, +0.1 along the body's up row). The front wheels (w < 2) use the
body matrix turned by the steering (+0x1164) and the stiff constants; the rear wheels the plain body matrix
and constants scaled by the speed.

`float vr = *(MATCH_VOLATILE float *)&vR;`
one read of the home, as in the game; a plain read 136 (t7x)

`float t1 = car ? stiff : stiff;`
equal arms: `stiff` is a web, so its product takes the copy of `inv` (t7x)

`float edge = 0.0f;`
numbered in front of `mag` (t7x)

`float mag = (car ? mc * t2 : mc * t2) * k5;`
equal arms: see the note above (t7x)

`if (car)`
equal arms (t7x)

## 0x00126520 Func_126520

h9v 491 -> 54 (stack slots only, code the same): the part's fields through `body` at each use (no tq / carInv / pm
locals: 285), one variable for each vector the game turns in place (gravity, velocity) and for the previous velocity /
force (123), the y arm's destination pointer read again (54), the axis row a variable in a later block, whose slot
Length()'s temporary then shares (m1w, 0).
FUNCTION: 0x00126520 ?Func_126520@@
History: i5v, not kept: the LookBasis arm's copy through a
`CMatrix *&` gives 38 but no longer spills the pointer before the call as the game does (0x126C6B); `v` per
arm 60, names and declaration orders of nine locals no effect; older: f39d 517 -> 497: the four part tunables 0x3EBF6C..0x3EBF78 are .data globals (g_crashPartBounce / Drag / VelDamp / SpinKeep) read from memory, not `static const float`; w52a: 517 unchanged;the game's PartIntegrate (0x122270) dt arrives in XMM2, ours XMM4 until that body's scalar-copy order matches (conv line DIFF xmm); `carInv` declared first (before `body`): 524, reverted; the game pushes ebx, then esi/edi late (shrink-wrapped) with car=EBX, carInv (&car+0x70)=EDI, slot pointer ESI, ours car=EDI, carInv=EBX; esc465 1050 -> 518: driver PIN_FUNC (ours took car in EAX; the game is all-stack, ret 0xC); the hinge-limit half rewritten from the disassembly: each kind measures and clamps in its own arm (three SignedAngleAbout sites with the .data axes kPartAxisX/F0/AE00 by address, Rotation 0x11900 + operator* 0x116E0 per limit), LengthSq inline, `.v` copies (axisRow, keep, old/pv, P/wp/vel out of the return slots), mom *= k as operator*=, the mass re-read for the velocity damping; harness: SignedAngleAbout, LookBasis (was MISSING: opaque call) and Func_14FC80 stand-ins, the driver's second PartIntegrate call site removed, PartIntegrate __stdcall (ret 4 as the game). Left: car EDI vs the game's EBX (carInv EBX vs EDI), kind kept in EDI (game reloads it from [esp+0x20]), PartIntegrate dt XMM3 vs XMM2 (its own body), Func_14FC80 pos ECX vs EBX (reading pos after the stand-in's call sent it to the stack), 73 stack-slot rows. Older: esc452: basis arms copy-construct then assign (game rep movsd + 4 movaps, tail-merged into one copy; a shared by-value helper gives one copy but scores 1065-1079) 1070 -> 1050. MVP draft from the disassembly, harness-visible (p566); car, part, dt on the stack, ret 0xC; esc193: game inliner thresholds in the driver (TransformPoint out of line) 1542 -> 1316, the torque head (mid, gravity, three tq += cross) as CVec4 operators 1316 -> 1057; the hinge-limit half (from +0x394) is still structurally off; tried: gl and lv read through .v (retslot: after TransformDirection 0x31330 the game reads [eax]), P through .v (neutral), lv-only/both variants (worse); suspect: entry homes (game car=EBX, ours ESI) and the hinge-limit half; best score 1070)
One step of a broken (state 2) part hanging on its hinge: torques at the hinge mid point (model +0xEA0/+0xEB0
part boxes) from gravity (0,-20,0) * mass, from the change of the point's velocity (* -40 mass) and a quadratic
drag (-3 |v| v), all in car space; the torque off the hinge axis (kind model +0xADC: 0 = x, 1 = y, else z) is
dropped; momentum kept at 98%; PartIntegrate; then the hinge angle is limited to [min(0, +0xB0), max(0, +0xB0)]
(a turn back past the limit, momentum * -0.7 and a bang sound for the player's car), the hinge position kept
and the basis rebuilt about the axis row from before the step.

`static const float kPartBangVolume = 100.0f;`
0x003A2928, g_k3A2928's (q37x: a name of the function leaves no constant in the file)

esc193: CVec4 operators as in the game (packed addps/mulps/cross), not per-lane scalars.

`{`
m1w: the axis row is a variable of its own in a block of its own, so it shares a stack slot with Length()'s

temporary above, as in the game (one variable with the hinge point 54, `axis` in the function's own scope 127)
esc465: the game re-reads the matrix pointer for each row and copies it with movaps (.v).

esc465: each kind measures and clamps on its own (the game has three SignedAngleAbout sites with the
.data axes passed by address, and a Rotation 0x11900 + operator* 0x116E0 per limit and kind).

`CMatrix mc = m;`
game: rep movsd copy-construct, then 4 movaps (esc452; the game tail-merges

# Matching notes: src/camera/C_vt_003AA0C4.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0015D090 CFlowTimer::Start

FUNCTION: 0x0015d090 ?Start@CFlowTimer@@
esc663: stack parameters first, mode last (the caller's evaluation order, see include/race/playerflow.h).

## 0x0015D170 CFlowTimerCamera::V02

(i1p 29 -> MATCH: the force sum as one __m128 tree (ScaleV / ScaleByRef), Length's
result bound to a reference and used from its own slot, operator-'s result read through a pointer to the temporary.
Earlier notes: h15a 29 in the harness AND in the link (was 26 / 68): the real CVec4::Length and
operator- instead of the Vec4LengthPlain / Vec4NegPlain stand-ins, of which the second had no definition in the link. Left: the negated
vector is read from its slot where the game reads it through EAX, and the order of the two products. ~85 forms: a plain `float len` 80,
two `acc +=` 102, `pl.v = _mm_mul_ps(pull.v, splat of len)` drops the second len slot but scores 31; h9a 37 -> 26: the sum bound to a const reference before it is assigned (as a plain local 37); left: Length's result copied to a second slot, neg*damp multiplied in place where the game copies it to XMM2 (the same copy as in 0x15D7C0); tried: 40 combinations of scale helpers (by reference, copy first, splat first, out parameter); h5a 37: TrackPose's spring form (74 -> 15 there) and a hill climb score 37-131 here. Structure, calls and all arms agree; pilotA: Length/neg/Lerp now out of line via Vec4*Plain stand-ins (esc174: driver stand-ins are COMDATs with the originals' bodies, 195 -> 171; acc as Vec4Add(Vec4Add(acc, pull*len), neg*damp) with pull/len locals: 125; left: the game calls Length before Neg, ours after (LTCG sinks the COMDAT call), and keeps neg*damp in XMM2 instead of a slot) and rec10/rec60 macros (R3b) fixed the prologue, remaining: frame 0x44 vs 0x34 and spill order of the acc expression; keeps the constant 2 (i180 / mode compares) in EDI and addresses rec60/rec10 by lea at use, ours hoists them into ESI/EDI; frame 0x44 vs 0x34; tried: -inlT20/-inlfcsw10 link thresholds (broke the matched Apply), pinned Update (this=ECX, stack args); esc541 121 -> 37: the tail's rec10->m_10 loaded once (`from`, 104); the Length stand-in writes a global (the game keeps Length before the opaque Neg call: callers treat 0x13C10 as memory-writing, 66); `out->pos += *(this+0x150) * dt` through a second access path (the game reloads vel after `*vel += acc`, 47); vel declared after len (lea at the Neg push, 39); LeaveSubState's real body in the driver (ESI/EDI order, 37); left: dt loaded early into XMM3 and an extra len slot copy before the pull*len splat (the game keeps neg*damp in XMM2); `pull * Length(d)` inline 79, a named damp local 104 (before the Length fix); f9b: `pull * Vec4LengthPlain(d)` as the argument again, after the Length fix: Neg is then called first (79); the game stores Length's result straight into the scale temporary's slot (ours copies len slot -> same slot) and loads pull and dt late; f42g (rocallee READONLY-WRITES on the Length stand-in is esc541's deliberate sink store, left): a `__m128 pl = (pull * Vec4LengthPlain(d)).v` temporary before the Neg call reproduces the game's direct store of Length's result into operator*'s scale slot before the call with the mulps sunk after it, but every sum form around it is worse than 37 because dt's load and splat then move up to the Neg return: 3-sum of __m128 / two `acc.v = add` / `acc += CVec4(pl)` 94, Vec4Add over CVec4(pl) 39, nd inline or a CVec4 nd 56, the whole `(..) * dt` as intrinsics 61, `CVec4 pl` named 116, two `acc +=` statements 130)
Mode 2 counts its own clock (f16C); progress p runs from f164 over f168. The state at i174 is asked for the
end pose (+0x60) every frame. Once p reaches 1 the end pose is taken over (mode-2 shots keep damping the
position towards it) and the states are released; before that p is eased by i180 and the pose is blended from
the start record (+0x10) towards the end record (+0x60).

`float s;`
esc635: i180 > 3 leaves it unset; the game's default (ja 0x15D60B) reads [esp+0x18] unset too

`float from = rec10->m_10;`
esc541: loaded once into a register (game 0x15D683)

## 0x0015D7C0 CFlowTimer::TrackPose

FUNCTION: 0x0015d7c0 (i1p 15 -> MATCH: the sum as one __m128 tree with ScaleV, bound to a const reference before it is
assigned. Earlier notes: h9a unchanged, 15 forms of the damped sum (const references as in 0x15D340: 16+) and every
one-step edit; h5a 74 -> 15: the velocity through an accessor at each use (a pointer or reference
local 50), both force terms in one Vec4Add nest, `vel += acc * dt`. Left: the game copies the damping term to another
register (`movaps xmm3,xmm2` after its mulps; 0x15D340 has the same copy), ours has no copy; about 900 builds
(h5a: hill climb over statement order, scale and sum spellings, named / array / helper damping terms). Earlier: convention, pose copies and both vcalls match; the spring maths schedules differently: the game computes goal-pos with goal first, stores the gain/len splat temps early but multiplies d*gain*len after -vel*damp, ours multiplies d*gain first; goal is the game's uninitialised aligned local at [esp+0x30]; m27: `s = d * gain; s *= len` (scaled in place) 70 -> 47 diff lines, the multiplies now come after -vel*damp as in the game; left: dt is hoisted into XMM5 (game reads [ebp+0xc] twice, late) and the final adds pair differently; tried: sub intrinsic vs d=goal;d-=*pos, d scaled in place, -vel*damp first as a named local (57-58); f10b (score 74): the game also RELOADS *vel right after storing it (`movaps [eax],xmm1; movaps xmm1,[eax]`) and puts both dt splats in one slot [esp+0x1c]; `*vel += acc * dt` 73 (same rows, not kept), a `CVec4 step = *vel; step *= dt` copy 88 (dword copy)) ?TrackPose@CFlowTimer@@
f42b (74 holds): `*pos += (*vel += acc) * dt` 88, a named copy of operator+='s returned value 88, *vel read
through a second access path 89, the damped term as a named local before the gain term 104 (also with d scaled
in place), one sum expression 137. The reload after the *vel store is not the by-value return of operator+=.
Refreshes the pose records at +0xB0 and +0x100 (copied from +0x10 / +0x60 while their flags are set,
otherwise asked from the flow's states 0x178 / 0x17C), then damps *pos towards `goal` as a spring
with the velocity at +0x150 (goal is read uninitialised in the original).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

(q38x) The basis of a Catmull-Rom curve (the camera editor's names have "Catmull" among the blends); nothing reads it.

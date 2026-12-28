# Matching notes: src/vehicle/contactimpulse.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The impulse between two bodies at a contact (0x10F8D0).
Part of entitytable.cpp until q22x (row 370 of config/xcu/row_functions.csv).

## 0x0010F8D0 Func_10F8D0

f38o, Func_10F8D0 (22 holds, 10 variants): `sum.v = _mm_add_ps(ca.v, cb.v)`, ca accumulated in place, `sum = ca`
then the add, cb as an __m128 added second: 23 each; cb copied through a second named local 22; cb assigned after
its declaration or as an __m128 added first 41; cb before the wa1 / ra1 shuffles 79, before ImpactSpin 124; the
mass order a-then-b 22 (register rows only).
h5v (22 holds; a climb over the statement orders and 14 forms): the two crosses and the sum through reference-returning
assignment helpers 22-41. 0x10A490 ends in the same instructions and misses the same two movaps copies.
h8v (22 -> MATCH): `CVec4 ca, cb;` declared together, cb assigned from ImpactAngular, ca computed after it, the sum from
Vec4Add(ca, cb) (the game's two movaps copies, 2); the denominator built by three statements, b's 1 / mass first (0).
The notes above and below are the history before that.
FUNCTION: 0x0010f8d0 Func_10F8D0 (h8v MATCH; w21a: the twins 0x1220F0/0x106720 are the one-body form of ImpactSpin/ImpactAngular already used here and say nothing about the ca/cb sum; re-measured: ImpactSpin x2 + Vec4Cross(wb, rb) + Vec4Cross(wa, ra) + Vec4Add(ca, cb) 86 (ra1 shuffle late), explicit wa1/ra1 + Vec4Add(ca, cb) 57, `CVec4 sum = ImpactAngular(..); sum = Vec4Add(sum, ca)` 41, current form 22; also the mass divides: game divides a (ECX) first, ours b first (register rows only); esc585: still 22, the only rows are the two crosses' schedule
(the game finishes cb's subps and copies it to XMM3 before ca's products; ours interleaves them); the natural
forms are far worse: two ImpactAngular calls + Vec4Add(ca, cb) 111, Vec4Add of the two calls 126, ImpactSpin +
cb + Vec4Cross(wa, ra) 86; ca's subps folded into the add with cb (`_mm_add_ps(ca, cb.v)`, also as a named
__m128) 23; convention (ECX/EAX + 6 stack, ret 0x18) and the two-body formula match 0x106720's shape; the schedule differs: the game keeps n in xmm1 throughout, loads every pointer through EDX (ours uses ESI, frame 0x2c vs 0x20) and shares one shuffled-n between both cross products; tried: n copy local, both crosses first, helper args inline; esc304 (score 22): the game finishes cb's subps before ca's muls and adds `ca + cb` (movaps xmm0,ca; addps xmm0,cb), but Vec4Add(ca, cb) scores 57; cb after wa2, cb first (45 lines), p1 product local, ra2 before wa2, 1/a + 1/b mass order: all the same 16 lines)
Two-body version of 0x106720: the impulse along n between bodies a (ECX) and b (EAX) at the contact
points pa/pb for the closing velocity vel. Writes n * -|j| to out and returns j.

(dp1) g_vecUp is kYAxis of worldaxes.h in this file: the row has the header's three vectors (0x40A8B0-0x40A8DF) and nothing behind them. The ai files, the
effects and the traffic, all of them later in the link order, read this copy; an inline function of a header would do that (see app/setstate.cpp).

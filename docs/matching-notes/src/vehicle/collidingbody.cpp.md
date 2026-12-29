# Matching notes: src/vehicle/collidingbody.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

vehicle/collidingbody. Part of rigidbody.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

One row of a 3x3 matrix from its components (f2c: the diagonal set-up of 0x109190 is three of these; the
stores through the row reference keep the m_basis load below them and the plain `this`-relative operands).

## 0x00109CE0 CollectSurfaceCallback

Builds the probe point (matrix position, w = radius) and opens the contact lock. esc83: the matrix
arrives as an argument (`mov eax,[edi+0x204]` early, then `lea esi,[eax+0x30]`); written inline in the
caller the load is folded into `mov esi,[..]; add esi,0x30` next to its first use.

## 0x0010A490 Func_10A490

FUNCTION: 0x0010a490
i8p 6 -> MATCH: one block from the box tensor to the two cross products, one `d` for both spaces, `tmp` declared in that block.
Older notes: (6; h8v 25 -> 6: ca / cb declared together outside w's block, the sum initialised from
Vec4Add(ca, cb) after it (the game's two movaps copies), force written with the intrinsic. Left: only r and tmp hold each
other's slots; 65 forms tried (declaration orders, names, chained copies, inline helpers, second temps). h4e 133 -> 25: d and w each in their own block (disjoint lifetimes: they share the
game's slot 0x30, a function-scope matrix never does) and one `rxn` for both arms (99), then the order of the two
crosses and of the j sum by a hill climb over the statement orders (25). Left: r and tmp hold each other's slots (game
r 0x90, tmp 0xC0; declaration order, `rt = r = ..`, `res` for the second product too: no change) and two movaps copies
at the final ca + cb (as Vec4Add or with a second copy of ca: 98-115). Earlier, 133: h2e no gain worth keeping, 45 forms: one CMat3 w for d / t / w with a single result temp, the rotation in an inline RotateInertia(CMat3 *w, m), gives the game's frame, r and tmp slots (190) but w at 0x20 under rxn (game rxn 0x20, w 0x30); computing both M (r x n) products before the two crosses with r, the game's order, on top 175; a block for d / r / rt / t 132; box tensor + rotation as one inline (253), returned by value (306), row * float operators (265-287). Next: what puts rxn below w. w14d no change (133): game slots d/t/w 0x30 (one object), rxn 0x20 (gap filler below it), rt 0x60, r 0x90, tmp 0xC0; ours with d reused (196) puts d at 0x20, rxn 0x50, tmp 0x90, r 0xC0; separate tmp1/tmp2 (191), reuse into a `t` while d stays (151), a `CMat3 &w = d` alias (196) and stmtsweep over the d zero stores (no gain), permuter 130 (not applicable); esc398: the game's d, t and w share one slot (esp+0x30; rt 0x60, r 0x90, the Mat3Mul result tmp 0xC0): reusing d for both products (`d = *Mat3Mul(&tmp, rt, d); d = *Mat3Mul(&tmp, d, r);`) gives the game's 0xEC frame but scores 196 (r/tmp slots swapped, d at 0x20, the MaxF x/y/z slots shifted; declaration order of tmp/r/rt/d and `CMat3 &t = d` references change nothing); a d-only block (142) or everything in a block (135) did not share; next: why r and tmp swap with the reused d. esc368: 135 -> 133 with the out-pointer Mat3Mul and one shared tmp result (t = *Mat3Mul(&tmp, ..)); writing straight into t/w was 199; esc225: Mat3Mul 0x109040 MATCHes with the game's convention now and is a COMDAT (365 -> 339); body is the 0x10F8D0 formula plus the inline R*D*R^T and its structure/ops match the game; differs: the game keeps the zero constant in XMM1 (ours XMM7) with the MaxF temporaries in other slots (x/y/z at esp+0xc/0x18/0x14) and frame 0xEC vs 0xFC; tried: x2/y2/z2 locals vs inline squares; permuter candidate)
The two-body impulse of 0x10F8D0 with the second body's inverse inertia built here from its box extents
(R * diag * R^T, mass of the first car) instead of read: returns j and writes n * -|j| to force. The game passes the
restitution in the `stamp` slot (a float's bits).

## 0x0010A960 Func_10A960

`CRumbleHead g_rumbleHead;`
0x005A3AA0 (q34x: from rigidbody.cpp; it stands among this file's start-up values)

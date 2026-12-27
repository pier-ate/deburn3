# Matching notes: include/core/matrix.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

w7a: frame = the game's. diag is the n*n local reused (its slot, not the negation's) and `ns`
is its own local (`n *= s` in place made n the highest-count slot: the 96 layout).

h15c: all three products are computed before the first store (37 -> 0)

0x00011B10: rotation part to a unit quaternion (x, y, z, w), Shoemake's method.
(i1p) The elements are read through the by-value accessors: VC then keeps the written order of the sums, which
it canonicalises for plain member or array reads (6 -> MATCH).

0x000FF270 (this=ESI; src/net/networkplayer.cpp): re-orthonormalises the rotation rows. A member, not a
free Orthonormalise(CMatrix *): after a member call VC re-leas a local matrix's address for the next use, as
the game's callers 0x16003A / 0x15CDC2 / 0x160666 do (esc562, esc564).

q4x: the elements through the accessors, as in GetQuat. The two bodies are then the same code and the linker folds
them; with array elements (12 rows off) the final link had both. q17x: and mat.row written out at each place: a local
pointer to it still left a second copy.

dst[i] = src[i].xyz * m (with translation) for i < count, in SSE asm: the body of render/trailend's
TransformPointsSSE 0x38C00, which the game also inlines (matrix rows in XMM4-XMM7, `dec ecx; jnz`
loop over ESI/EDI, the pointers read from EBP-frame locals): 0x1170B0 (MATCH), 0x156F20, 0x3AAD0,
0x107950, 0x11AC30 and twice in 0x1239C0 (esc120). dst may be src (in place).
HAND-ASM: Criterion's inline asm (the loop shape and XMM4-XMM7 pinning are not VC 7.1 output).

matching (k2v): the nine products by name through the by-value accessors, then the rows in order

# Matching notes: src/app/mathcopies.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00013D10 HEADER_INLINE

FUNCTION: 0x00013d10 ?ToMatrix@CQuat@@
(k2v 76 -> MATCH: the nine products named first, by-value accessors. Earlier notes: h10c: 100 -> 76, h9c's climbed order now in core/matrix.h: no
other function of the 20 TUs that use it changes; 1,650 more climbed orders stop at 76. h9c: 1,100 climbed orders of the inline in core/matrix.h reach 86 from 100, not kept (shared header): frame, products and stores match; register allocation differs: the game re-reads s.z/s.y from memory for the w products. Product order tried in 15 variants)

## 0x00013E50 CQuatPos::ToMatrix

FUNCTION: 0x00013e50 ?ToMatrix@CQuatPos@@
Matches since the quaternion product is the member CQuat::ToMatrix (slot pointer set up first).
A plain (not inline) function of this module: no game call site inlines it (see core/matrix.h).
h5f: the reference local makes the call memory-opaque to its callers in the whole-program link, as in the game
(0x42BC0, 0x156D50, 0x156F20, 0x15BEF0); with `pos.v` read through `this` LTCG sees that only the result is written.

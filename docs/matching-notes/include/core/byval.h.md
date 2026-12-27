# Matching notes: include/core/byval.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Get(v.x): a float member read through a `const float &` parameter and handed back by value, the counterpart of CVec4::GetX()
.. GetW() (core/vec4.h, i1p) for CVec2 components and plain float members. To VC 7.1 `Get(v.x) * k` is not `v.x * k`: the
by-value result is a value of its own, so the written operand order of sums and products is kept and the registers come
out as in the game (i2p: 0x4F220 14 -> 0; a CVec2 member accessor scores 30 there). It lives in a header of its own because
one more inline in core/vec2.h or core/maths.h can flip ordering ties in files that never use it.

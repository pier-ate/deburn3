# Matching notes: src/gamemodes/normaliselength.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0002C0D0 HEADER_INLINE

FUNCTION: 0x0002c0d0
Vector in EAX, length returned in XMM0. Same body as CVec4::Normalise (0x11640) plus the length
stored through a float local; the 1.0f it splats is this module's own kVec4One copy (0x386194).
A header inline (include/core/vec4.h), out of line in every caller: a COMDAT (esc175, esc229).

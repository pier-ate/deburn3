# Matching notes: include/core/basis.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Orthonormal-basis helpers that return a CMatrix through a hidden slot passed in EBX.

LookBasis (0x000BFB50, src/frontend/widgets/carstats.cpp) and MakeBasis (0x00121C00,
src/traffic/C_vt_003B1188.cpp) take their two vectors in EAX/ECX and the hidden return slot directly
in EBX. LTCG only keeps the slot in EBX when no pre-inlining direct caller holds an aligned object, and the
CMatrix result temporary of `m = LookBasis(..)` / `CMatrix m = LookBasis(..)` is one (esc232; same mechanism
as the esc43/esc44 EBX re-homing). So every caller goes through the forwarding __forceinline wrappers below:
`return f(..)` passes the caller's slot straight through and holds no object of its own. A direct call
anywhere in the program (final link) or the harness pushes the slot for all callers. The wrappers must be
really inlined: not at a call site under `#pragma inline_depth(0)`.

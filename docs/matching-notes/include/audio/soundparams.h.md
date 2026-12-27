# Matching notes: include/audio/soundparams.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The same block built by the audio engine's own constructor: a plain (not inline) function,
0x001CD180 in src/cg1/audio/audioengine.cpp (this=EAX), with the same defaults as the inline
CSoundParams() above. Under /Ob1 a plain function is never inlined across files, so every
`CgsSoundParams params;` is an out-of-line `call 0x1CD180`, and since it is an ordinary LTCG
function (not a COMDAT copy of a header inline) callers know its exact clobbers (EAX, ECX,
XMM0-XMM2): they keep EDX/XMM3+ live across it (0x152330, 0x150480). Callers that expand the
defaults inline (~110 functions) use CSoundParams; callers that `call 0x1CD180` (17 sites in 16
functions, never mixed within one function) use this type (esc39, ltcg-matching.md).
Harnesses whose targets construct one link harness/common/cgssoundparams.h.

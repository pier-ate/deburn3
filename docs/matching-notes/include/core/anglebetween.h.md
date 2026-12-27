# Matching notes: include/core/anglebetween.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x000FF160 (a = EAX, b = ECX, result in XMM0): normalise copies, clamped dot, acos (ACosDeg inlined).
esc227: an out-of-line COMDAT in the game: its callers assume it clobbers every XMM register
(ClassifyAxes 0x17AEC0 reloads 40.0f after each call, 0x125D70's float stays on the stack, R8). As a
plain function the final link knew its real clobbers and kept values in XMM5/XMM6. esc229 moved the body
here from networkplayer.cpp (where an `inline` definition with plain declarations elsewhere was an ODR
mismatch); the callers' harness stand-ins went with it.

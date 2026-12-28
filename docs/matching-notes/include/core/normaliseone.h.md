# Matching notes: include/core/normaliseone.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The 1.0 that CVec4::Normalise (0x11640) and CVec4::NormaliseLength (0x2C0D0) divide by, for the files that need a copy of such a body of their own
(q27x). It is krUnitScale of core/consts/unitscale.h, of which every file has one; an inline function's is that of the first file that uses the
function (docs/research/final-link.md "q24x" 3), so the game reads app/carviewer.cpp's (0x3832AC) wherever Normalise is expanded, and roaddebug.cpp's
(0x386194) for NormaliseLength. A copy that names krUnitScale itself reads its own file's. These two functions are used in app/carviewer.cpp and
roaddebug.cpp first, like the two bodies.
Include it behind core/vec4.h.

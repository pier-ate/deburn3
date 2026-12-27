# Matching notes: include/core/maths.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

atan in degrees; out-of-line copy at 0x000BFAE0. The files that use it have core/anglesdeg.h in front, whose copy reads the game's named
constant; this one stays for the others (q24x: every file counts its symbols, and the count decides ties).

Linear interpolation between two endpoints (esc38). The step goes in its own statement: written as
one expression `a + (b - a) * t` with constant endpoints, VC folds `x * -c + d` into `d - x * c`
(movss d; subss), while the game multiplies by the negative constant and adds the end point from
memory (`mulss [-0.2]; addss [1.2]`, 0xC4450). The odd constants this leaves in .rdata
(0.20000005 = 1.2f - 1.0f) are the sign that a lerp between literal end points was used.

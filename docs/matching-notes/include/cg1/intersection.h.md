# Matching notes: include/cg1/intersection.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x001B0C00 (tri=EAX, out=EDI, box=ESI): clips a triangle against the box on the x, z and y
axes in turn; returns the corner count of the result in `out`, 0 when less than a triangle is
left. esc256: out is declared FIRST: the game's call site (0x11AD90 in 0x11AC30) sets up tri (EAX)
before out (EDI), and call sites evaluate right to left in declaration order (R9); 0x11AC30 MATCH.

0x001B1050 (b=ECX, a=EDX, box=EDI, c and out on the stack, caller-pop; not decompiled): does the
triangle (a, b, c) touch the box; out receives its normal.
The order is the callers' evaluation order, right to left (h4e: 0x1073E0).

# Matching notes: include/ai/aiavoidance.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Free space (0..8) and cover value of a channel. p5x: inline functions, defined in aiavoidance.cpp, whose GenerateTarget is the only user; the
out-of-line copies it calls are 0x16C370 / 0x16C390 (this=EAX, index=ECX). Second bodies FreeSpaceAt / CoverValueAt stood for them before.

`void AddBox(const CMatrix *m, const CVec4 &v, bool a, bool b, int kind, const CVec4 *box);`
0x16E5E0 (this=ESI, ret 0x18; b read as a byte, esc467)

0x1705F0 (this=ESI): resets one AI driver (callers 0x1A9EC0 and 0x1A9F00). `index` is unused: LTCG drops the argument,
but the callers' loops still count it up in a stack slot nothing reads (h13v: 0x1A9C50 17 -> 0).

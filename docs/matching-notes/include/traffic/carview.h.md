# Matching notes: include/traffic/carview.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x00121560 (this=ESI, boost=EDI, three stack dwords, ret 0xC; result in ST0): the drive force.
m16v: boost stands behind wheel (0x11F38C / 0x11F3B4 evaluate autoBox, boost, wheel in that order).

`int *z = &m_74;`
esc144: the four zeros through a pointer (game order, 0x1214A0)

0x00121B50 (this=ECX, one stack argument, ret 4; x = XMM2, y on the stack): picks the gear ratio into
m_result and returns the gear index it stopped at (EAX). esc230: one name (SelectGear was a B3_MVP-only twin).

0x00108F90 (m=EAX): transposes in place. 0x00109040 (out=EAX, a=EDX, b on the stack, ret 4; returns out).
esc368: an out-pointer API (RwMatrixMultiply style), not a by-value return: callers pass one named result
matrix to both products and read it back through the returned pointer (0x121EB0 6 -> 2: the game's
single shared result slot; a by-value return gives each call its own temporary slot).

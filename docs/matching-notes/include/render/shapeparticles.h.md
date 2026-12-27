# Matching notes: include/render/shapeparticles.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x3C0D0: this ECX, pos EAX, vel EDX, spin EDI, height XMM5, the rest on the stack (ret 0xC)
esc228: the stack params first, the register ones after them, pos (EAX) last (116 -> 114).
h16b: vel before spin, as the call at 0x1839A5 sets them up (EDI = spin loaded before EDX = vel).

0x3C390: draws one pool (pool in EDI, time on the stack, caller-pop: a free function, not a
member; esc432).

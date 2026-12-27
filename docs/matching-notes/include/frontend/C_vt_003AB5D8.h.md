# Matching notes: include/frontend/C_vt_003AB5D8.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0xE2880: this on the stack, list=EAX, pivot=ECX, anchor on the stack, height=XMM0, ret 8.
0xE2880: this and anchor on the stack, list=EAX, pivot=ECX, height=XMM0, ret 8. esc224: declared
with the register params after the stack one and list (EAX) last; (pivot, list, anchor, height)
gave list=ECX/pivot on the stack (57), (anchor, pivot, list, height) the game's entry (12 -> MATCH).

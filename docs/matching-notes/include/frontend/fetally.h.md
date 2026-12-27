# Matching notes: include/frontend/fetally.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0xB7A30 (text=EAX, t=ECX, five stack arguments, ret 0x14): sets the prompt state of the tally; mode 0-13.
Declared (t, parent, text, ...): the game's call sites evaluate text BEFORE parent (the stack arguments right
of it first: case 14 of 0xB5D80 loads m_c0, then the text, then the layer), so text sits right of parent
(f26a: 0xB5D80 340 -> 279; (parent, .., t) 371 and (parent, t, text, ..) 314 are worse). text stays in EAX.

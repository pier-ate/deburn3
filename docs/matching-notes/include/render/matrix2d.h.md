# Matching notes: include/render/matrix2d.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x48090: dst and src on the stack (caller pops), count in ECX, matrix in EAX. dst may equal src.
esc263: m before count (R9): every game call site sets ECX=count before EAX=m.

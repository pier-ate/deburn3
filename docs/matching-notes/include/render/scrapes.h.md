# Matching notes: include/render/scrapes.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x44EF0: this in EDX, emitter in EDI, the rest on the stack (ret 0x10). A member of the manager, not of the
emitter: the callers set up EDI before EDX (h4b: 0x186030).

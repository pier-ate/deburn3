# Matching notes: src/renderware/src/bacamera.c

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001D7D90 CameraBuildPerspClipPlanes

FUNCTION: 0x001D7D90
ONLY-MATCHING: the number of brackets in the statements for x, y and z that are written out below. Each pair adds one to the count that
decides the order of the float operands behind it (docs/research/renderware-matching.md, "Rules from the open core files (rw3b)"). With
the header's macros everywhere 3 of 176 operand orders are wrong. The original had something else there that counts the same

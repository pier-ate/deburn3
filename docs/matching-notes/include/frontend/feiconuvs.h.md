# Matching notes: include/frontend/feiconuvs.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

(q18x) The start-up code of the sheet (0x269CC0) builds both corners on the stack, in the same two places for every
rectangle: a local array with initialisers (187 of 187 instructions). Two named corners change places after the first one.

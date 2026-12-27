# Matching notes: src/input/rumbletuning.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

An int variable: registered by hand (0x1AEDB0 plus the entry set-up), inlined at each use.
esc230: __forceinline: the harness expands `inline` here, the whole-program link kept it out of line.

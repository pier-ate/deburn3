# Matching notes: include/race/playerflow.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x0015D090: this, 0xC and a flag on the stack (ret 0xC), mode in EAX, i170 in ECX, f168 in XMM0.
esc663: declared stack parameters first and mode last: arguments are evaluated right to left, and the
game's one caller (0x167150) computes mode first, then loads f168, then builds the i180 flag.

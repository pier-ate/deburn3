# Matching notes: include/world/trafficjunction.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`bool JunctionAllClear(CTrafficJunction *j, int lane);`
0x0019C4A0 (j=ECX, lane=EAX; lane -1 = every lane; esc454: lane last, the game's callers set EAX before ECX)

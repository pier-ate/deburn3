# Matching notes: include/debug/entitylayout.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The whole entity manager (0x0060EA00) as far as its constructor 0x1A9930 (this=ESI) sets it up: the vehicle records (debug/entitymgr_types.h), the
Crash Breaker state and the racers. q30x: the members have the game's classes, so the constructor stores their real tables 0x3B122C, 0x3B11A0,
0x3B1204 and 0x3B11C8; before, they were placeholder classes with empty slots, and no racer did anything in a linked game (tools/slotcmp.py).

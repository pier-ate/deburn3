# Matching notes: include/gamemodes/carparts.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x12AD60 (this=EBX, car=EAX, ret 0x10): fire the part effect for the racer's snapshot id. One 64-bit id, not two
ints: that is what gives its caller 0x23DE0 the game's registers (m5b).

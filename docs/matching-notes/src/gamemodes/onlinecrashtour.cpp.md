# Matching notes: src/gamemodes/onlinecrashtour.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "net/sessionhost.h"`
IsSessionHost (esc41)

## 0x00027DE0 C_vt_003A9280::V02

FUNCTION: 0x00027de0
f13b 210 -> MATCH: the player count is read ONCE into a local in each of the four loops (the game keeps it in
EBX/EDX and does not re-read it after Post), and g_game.current is read before the V62 call. With the count
in registers EBX is no longer free function-wide, so VC stops hoisting 15 into it and hoists 1 per case.
The mode's state machine (per frame): the online flow of 0x3A9280. States: 0 start, 1 music up, 2 net
clock, 3/4 owner/guest sync, 5 idle lobby, 6 racing, 7 front end ready, 9 saved block, 10 owner tells the
guests, 11 wait for every guest, 12 lap check, 13 wait again, 15 leave, 16 load the next screen, 17 done.

## 0x00028440 C_vt_003A9280::Slot63

---- gamemodes_010.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x00028440
Slot 63.

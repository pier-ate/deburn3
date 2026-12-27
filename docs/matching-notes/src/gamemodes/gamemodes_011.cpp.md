# Matching notes: src/gamemodes/gamemodes_011.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "net/sessionhost.h"`
IsSessionHost (esc41)

## 0x000284E0 C_vt_003A9EA0::V02

FUNCTION: 0x000284e0
f13b 125 -> MATCH: the player count read once into a local in both loops (as 0x27DE0); the "hoisted
constants" of the old note were a consequence (EBX free function-wide), not a source difference.
The mode's state machine (per frame): the online flow of a group C race. States: 0 start, 1 music up,
2 wait for the net clock, 3/4 owner/guest sync, 5 idle lobby, 6 racing, 7 front end ready,
8 saved block, 10 owner tells the guests, 11 wait for every guest, 12 leave, 13 done.

## 0x00028900 CModeCRacing::ResetForRace

---- gamemodes_012.cpp before the merge (tools/filemerge.py) ----
FUNCTION: 0x00028900
Slot 27 of 0x3A9280, 0x3A98A0 and 0x3A9EA0; tail-calls the base (0x241E0).

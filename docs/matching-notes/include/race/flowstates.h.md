# Matching notes: include/race/flowstates.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The states of a player's flow that keep little or nothing of their own (q28x: from their source files). CPlayerFlow's state objects
(race/playerflow.h) are constructed in g_game's file (game/gameobj.cpp, 0x15900), which therefore holds the tables 0x3A9044 .. 0x3AA0DC.
Each state's messages are handled in the file named after its table. Names are placeholders.

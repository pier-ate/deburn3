# Matching notes: include/game/snapshotin.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The incoming race snapshot of an online game (k2x): two pointers inside g_game (0x004A71A0), +0x2DFA4 and +0x2DFA8.
As globals of their own nothing in the program stores into them, so the whole-program link took loads of them out of the
memory order and exchanged the two loads of ReceiveSnapshot's memcpy (0x2AEC0 / 0x2AEC6). TODO(header): members of CB3Game
(game/raceobj.h, in pad2D7B8).

# Matching notes: include/gamemodes/racestats.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`unsigned counts[15];`
+0x14 (q17x: 15, not 14: the game counts, compares and saves +0x4C too, 0x1B58E 0x1D40A 0x1B96D;

0x0044CFBC (once g_goalSet here) is g_profile in game/savegame.h: the game stores the record address
0x44CB20 into it (0x15CC9, 0x161D5). CGoalSet is only the goal view of that SProfileRecord (esc315).
The goals reached so far: g_calculatedData.m_targetMet (profile/calculateddata.h).

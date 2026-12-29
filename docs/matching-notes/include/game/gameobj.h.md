# Matching notes: include/game/gameobj.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

p79_game additions.
0x0060EA28 (once g_entityClockFlag) is g_raceClock.m_running (CRaceClock +0x28, gamemodes/onlinemodeglobals.h): esc315
retired the alias; write the field so the clock and its callers share one latch.

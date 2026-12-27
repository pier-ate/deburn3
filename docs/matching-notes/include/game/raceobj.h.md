# Matching notes: include/game/raceobj.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`CB3Game() {}`
dp1: puts g_game into LTCG's block of start-up objects, as in the game; its real constructor 0x15790 is ConstructRaceObj

esc91: the frame clock block (Init 0x15A60, Update 0x165F0), real members since store order
follows aliasing (esc87 rule).

esc91: the two local players' name slots (Init 0x15A60, LoadStep 0x15F10, Update 0x165F0).

esc91: the start-up load buffers and flags (LoadStep 0x15F10).

esc131: the track list as a member (was the separate global g_trackList 0x004D3000). The game
addresses it and crashSetup2P from the one base 0x4A71A0: 0x5FB20 schedules its loads only
when both are members (esc130 experiment).

esc91: 0x2e1e8..0x2e214 as real members (were pad7). Byte/word stores through a char*-derived
pointer alias every other this-relative load and pin the schedule (esc87 rule, 0x16D00).

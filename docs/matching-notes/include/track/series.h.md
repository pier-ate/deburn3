# Matching notes: include/track/series.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The race set-up block at CB3Game::current + 8 (placeholder; CStageBase in game/raceobj.h keeps
these bytes opaque). esc131: was `struct CRaceSetup`, renamed because that name is the set-up
class of game/eventrequest.h, which game/raceobj.h now includes (g_game.crashSetup2P).

The race-task base the series (vtable 0x3A962C) and single-race (0x3A987C) tasks share; only the slot
the game calls by name is declared. Never instantiated, so its vtable is discarded, but its slot 6
"abandon" (body ICF-folded into SeriesAbort 0x2D300) stays virtual and so keeps thiscall: CSeries::Slot6
0x2D530 sets ECX (`mov ecx,esi`) before the tail jmp, and CSingleRace::Slot6 0x2D7A0 is a forwarder
override (`jmp 0x2D300`). esc227: as a plain member, LTCG dropped the unused `this` in the final link.

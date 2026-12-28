# Matching notes: src/core/gamedata.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Tables and globals that no .cpp file can define beside its code yet (b7x): the harness of the file that owns them in the game keeps
them under other terms (an object without /GL, storage behind a linker alias, a stand-in file several drivers share), because its
matches need a table whose values or whose definition the compiler cannot see. The whole-program link gets them from here.
Data only, and no project header, so that the declared names keep their decoration whatever bound a header gives them. The structs
below are the ones of the headers named beside them. In the game each object lies in the .rdata / .data of the file that uses it.
(q31x) The menu texts, the UI paths, the music preset, the score tables, the volume scales and two texts went to the files between whose data
the game has them: C_vt_003AB518, assets/events, audio/musicplayer, score, vehicleaudiomgr, audio/trackaudio, playercarrumble, profile/records, C_vt_003AB5A0.

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
(q37x) Gone from here: the -3 and the pi/2 (headers' constants of render/shadow.cpp and net/redteamcount.cpp), the boost flame's rows (a static of
BoostFlameSide0, render/hudboostbar.cpp) and "Ghost car" (a plain text in world/b3world.cpp).
(q38x) In the game these are unnamed literals of the linker's pool. The files that read them by name need the read (an operand of the match) and nobody
defined the names, so every link made a stand-in with the value; here the compiler sees the value as well.

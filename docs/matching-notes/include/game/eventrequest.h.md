# Matching notes: include/game/eventrequest.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

o4x: ONE object of 0x178 bytes in the game (Reset 0x5E6C0 clears it to the end through one pointer). The front end's names for its
parts (g_gameMode, g_gameSubMode, g_tourSetup, g_tourTrack, g_tourEvent, g_tourPairs, g_fe_463B70, g_flowMessage, ..) are IN_OBJECT macros
in the headers of their users: never define them as globals of their own, SetupOnlineRace 0x5FD30 reads here what the flow states wrote there.

`int   m_30;`
+0x30 the player slot (0/1) being shown (0x463B20: 0x71AF0's header; m18w)

`void *m_lobbySlot;`
+0x118 (o4x: Reset clears five ids, this and nine ints; flowscreens.h's g_fe_463C08, series.h's g_seriesInfo)

`bool  m_176;`
+0x176 set when a language is picked (0x463C66: languageselect.cpp; m18w)

The team-crash set-ups for one and two local players (0x004D45D0; 0x004D4798, which is also
game/raceobj.h's g_special) and their rules objects; the online set-up (0x004D4968).
The two-player set-up is the member g_game.crashSetup2P (game/raceobj.h, esc131); all three are places in g_game (n16x).

// How many events against each other each of two players at one console has won (0x004D4960 / 0x004D4964): races, Road Rages and
// Double Impact, but not Team Crush, for which the names are wrong (Team Crush has no winner). A draw counts for both. They are the
// last member of the two-player stage. The Fill..Results functions of frontend/loadscreen.cpp add each result, "Multiplayer" in the
// main menu clears both, and the bar and the results row "TOTAL WINS" show them.
//
// Always reach the numbers through this header: a second extern name for 0x004D4960 would be a second object.
#ifndef GAME_TEAMCRASHTALLY_H
#define GAME_TEAMCRASHTALLY_H

#include "game/b3game.h"                // g_game.crashSetup2P
#include "app/racetask.h"               // CB3TwoPlayerSplitScreenStage

#define g_teamCrashWins (((CB3TwoPlayerSplitScreenStage *)&g_game.crashSetup2P)->m_wins)

#endif

// How many rounds of a crash event each of two players at one console has won (0x004D4960 / 0x004D4964): the last member of
// the two-player stage. The load screen adds each round's result, the menu flow clears both, and the widgets show them.
//
// Always reach the numbers through this header: a second extern name for 0x004D4960 would be a second object.
#ifndef GAME_TEAMCRASHTALLY_H
#define GAME_TEAMCRASHTALLY_H

#include "game/b3game.h"                // g_game.crashSetup2P
#include "app/racetask.h"               // CB3TwoPlayerSplitScreenStage

#define g_teamCrashWins (((CB3TwoPlayerSplitScreenStage *)&g_game.crashSetup2P)->m_wins)

#endif

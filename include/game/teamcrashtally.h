// The running round totals of the two sides in a two-player crash event (0x004D4960 / 0x004D4964), the last 0x10
// bytes of the two-player set-up g_game.crashSetup2P. The load screen adds each round's two result flags
// (`m_numbers[0] += block->m_E1; m_numbers[1] += block->m_E2`, src/frontend/loadscreen.cpp), the flow's state 9
// clears both (C_vt_003AC12C.cpp), and the tally widgets print them (0xCD5E0, 0xE68F0) or test them (0x7A030).
//
// The offset must stay split into 0x190 + 0x38 (0xCD5E0), so the game probably has an object at +0x190
// (0x004D4928); what it is is not known. Always reach the numbers through this header: a second extern name for
// 0x004D4960 would be a second object.
#ifndef GAME_TEAMCRASHTALLY_H
#define GAME_TEAMCRASHTALLY_H

#include "game/raceobj.h"               // g_game.crashSetup2P

struct STeamCrashTally                  // g_game.crashSetup2P + 0x190 (0x004D4928)
{
    char pad00[0x38];
    int  m_numbers[2];                  // +0x38 (0x004D4960)
};

struct CTeamCrashSetupView              // a view of g_game.crashSetup2P (0x004D4798)
{
    char            pad000[0x190];
    STeamCrashTally m_tally;            // +0x190
};

// The tally of the two-player team-crash set-up; index it as `TeamCrashTally().m_numbers[i]`.
#define TeamCrashTally() (((CTeamCrashSetupView *)&g_game.crashSetup2P)->m_tally)

#endif

// The two tally numbers of the two-player team-crash set-up (0x004D4960 / 0x004D4964 = g_game + 0x2D7C0;
// f42d / f42h). They lie 8 bytes past g_game.crashSetup2P's CRaceSetup part (0x1C0 bytes at 0x004D4798) and
// end where g_onlineSetup (0x004D4968) starts, so the set-up object is 0x1D0 bytes in the game: a class with
// CRaceSetup's layout plus 0x10 bytes (g_crashSetup1P 0x004D45D0 spans 0x1C8 bytes the same way).
//
// What they count: the load screen's result blocks add each round's two result flags to them
// (`m_numbers[0] += block->m_E1; m_numbers[1] += block->m_E2`, src/frontend/loadscreen.cpp, three sites), the
// flow's state 9 clears both (C_vt_003AC12C.cpp), and the tally widgets print them (0xCD5E0, 0xE68F0) or test
// them for > 0 (0x7A030): the running round totals of the two sides.
//
// The compiled code reads them as a NESTED member whose innermost offset is 0x38 (LayoutTexts 0xCD5E0:
// `mov eax,0x4D4928; sub eax,this` .. `mov ecx,[eax+edi]` shares the `0x38 + 4i` induction value of the
// widget's own `numbers[i]` at +0x38), so the view below splits the offset 0x1C8 as 0x190 + 0x38. The code
// does not tell what the object at +0x190 (0x004D4928, inside SRaceSetupData::trackPath of the declared
// layout) is; the split is the only one that reproduces 0xCD5E0, and the other users (screens_012 0x7A030,
// C_vt_003AB500 0xE68F0, C_vt_003AC12C's state 9) compile the same with it as with a stand-alone `int [2]`
// or a raw `(char *)&g_game + 0x2D7C0` (f42h: every TU re-scored, 0 changed; relink f42h_r2 +0x7A030, 0 lost).
// src/frontend/loadscreen.cpp still uses the raw g_game offset: its harness is unchanged with the view, but the
// relink that replaced its object (f42h_r1) lost FormatWithText 0x62B00, not yet separated from a plain
// recompile of that TU (scratch copy with the view: build/agent_f42h/loadscreen.tally.cpp).
// One declaration for every user: a second extern name for 0x004D4960 would be a second object in the
// whole-program link (esc644).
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

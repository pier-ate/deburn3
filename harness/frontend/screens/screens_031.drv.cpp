// Harness driver for src/frontend/screens/screens_031.cpp.
#include "frontend/randomunlock.h"

char        g_unlocked[kNumUnlockables];
const CgsID g_unlockableIds[kNumUnlockables] = { 1, 2, 3 };
CRandom     g_feRandom;

struct CScreenStub
{
    char  m_pad[0x1E8];
    CgsID m_id;                         // +0x1E8
};
CgsID g_picks[8];
int   g_numPicks;

extern "C" __declspec(dllexport) void HarnessEntry(CScreenStub *screen)
{
    // 0x6B4E6: fill a table.
    for (int i = 0; i < g_numPicks; i++)
        g_picks[i] = PickRandomUnlocked();
    // 0x78E48: store into a screen.
    screen->m_id = PickRandomUnlocked();
}

// Game object TU (provisional; config/tu_split.csv tu 6, 0x15510-0x17750, .CRT$XCU segment 0).
#include "game/raceobj.h"

CRaceObj g_race;                        // 0x004A71A0, constructed by this TU's .CRT$XCU segment 0

// FUNCTION: 0x000172d0
int CRaceObj::Check2d0()
{
    if (flag && g_paused)
        return 0;
    return 1;
}

// FUNCTION: 0x000172f0
void CRaceObj::Set2f0(CFeLoader *t)
{
    if (mode == 5) {
        thing = t;
        state = 6;
    }
}

// FUNCTION: 0x00017370
bool CRaceObj::Is370()
{
    if (current && current->owner == reinterpret_cast<CTask *>(&series))
        return true;
    return false;
}

// FUNCTION: 0x00017390
bool CRaceObj::Is390()
{
    if (current && current == &g_special)
        return true;
    return false;
}

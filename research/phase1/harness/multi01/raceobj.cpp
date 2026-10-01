// Phase 1 multi-file harness test: methods in their own file, as in the game
// TARGET 0x000172d0 ?Check2d0@CRaceObj@@QAEHXZ
// TARGET 0x000172f0 ?Set2f0@CRaceObj@@QAEXPAUCThing@@@Z
// TARGET 0x00017370 ?Is370@CRaceObj@@QAE_NXZ
// TARGET 0x00017390 ?Is390@CRaceObj@@QAE_NXZ
#include "raceobj.h"

bool     g_paused;
CLink    g_special;
CRaceObj g_race;
CThing   g_thing;

int CRaceObj::Check2d0()
{
    if (flag && g_paused)
        return 0;
    return 1;
}

void CRaceObj::Set2f0(CThing *t)
{
    if (mode == 5) {
        thing = t;
        state = 6;
    }
}

bool CRaceObj::Is370()
{
    if (current && current->owner == &sub)
        return true;
    return false;
}

bool CRaceObj::Is390()
{
    if (current && current == &g_special)
        return true;
    return false;
}

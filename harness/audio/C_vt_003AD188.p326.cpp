// 0x17370 CRaceObj::Is370 (this=ECX, leaf): copy of the matching body in src/game/gameobj.cpp for 0x1407B0.
#include "game/raceobj.h"
bool CRaceObj::Is370()
{
    if (current && current->owner == reinterpret_cast<CTask *>(&series))
        return true;
    return false;
}

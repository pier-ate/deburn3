// 0x17370 CB3Game::IsInSeries (this=ECX, leaf): copy of the matching body in src/game/gameobj.cpp for 0x1407B0.
#include "game/b3game.h"
bool CB3Game::IsInSeries()
{
    if (current && current->owner == reinterpret_cast<CChallenge *>(&series))
        return true;
    return false;
}

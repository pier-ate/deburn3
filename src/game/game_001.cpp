// Menu input queries on CInput, part 1 (config/tu_split.csv tu 7, 0x17750-0x17910).
//
// Each query asks GetPads (0x17BB0, game_002) for the pads that belong to a player and tests
// one auto-repeat state of their menu view (CPad::menu.rep[i].pressed). The ones the front end
// uses to pick the controlling pad also record which pad it was in m_b38.
#include "game/input.h"

// FUNCTION: 0x00017750
bool CInput::ActivePadsConnected()
{
    for (char i = 0; i < kNumPlayers; i++) {
        if (m_b3b[i] && pads[padOfPlayer[i]].device->port == -1)
            return false;
    }
    return true;
}

// FUNCTION: 0x00017790
bool CInput::MenuAccept(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[4].pressed) {
            m_b38 = i;
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x000177d0
bool CInput::MenuSelect(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[5].pressed) {
            m_b38 = i;
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x00017810
bool CInput::MenuBack(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[6].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017850
bool CInput::MenuUp(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuUp].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017890
bool CInput::MenuDown(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuDown].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x000178d0
bool CInput::MenuLeft(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuLeft].pressed)
            return true;
    }
    return false;
}

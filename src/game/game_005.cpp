// Rumble state and input initialisation (config/tu_split.csv tu 11, 0x17FF0-0x18110).
#include "game/input.h"
#include "frontend/fefade.h"

// FUNCTION: 0x00017ff0
void CInput::SetLargeHold(char player, float level, unsigned mask)
{
    if (rumbleOff || g_noFrontEndReturn || g_feFade.m_screen)
        return;
    if (CanRumble(player, mask) && level != largeHold[player])
        largeHold[player] = level * 0.9f;
}

// FUNCTION: 0x00018050
bool CInput::Init()
{
    for (char i = 0; i < kNumPads; i++) {
        pads[i].Init(i, &g_padDevices[i]);
        rumbleOn[i] = false;
    }
    for (char p = 0; p < kNumPlayers; p++) {
        padOfPlayer[p] = p;
        m_b3b[p] = 0;
        smallMotor[p] = 0.0f;
        largeMotor[p] = 0.0f;
        largeHold[p] = 0.0f;
        smallTime[p] = 0.0f;
        largeTime[p] = 0.0f;
        largeAmount[p] = 0.0f;
        largeFade[p] = 0.0f;
        stop[p] = false;
        m_b80[p] = -1.0f;
        m_b88[p] = -1.0f;
    }
    m_b38 = false;
    rumbleOff = false;
    return true;
}

// Menu input queries on CInput, part 2, and the pad list they all use (config/tu_split.csv
// tu 8, 0x17910-0x17C50).
#include <string.h>
#include "game/input.h"

// FUNCTION: 0x00017910
bool CInput::MenuRight(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuRight].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017950
bool CInput::MenuPressed19(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[19].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017990
bool CInput::MenuPressed10(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[10].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x000179d0  (NONMATCHING: the two hoisted constants load in the other order: the original loads the dead zone before zeroing XMM1)
// Analogue value 12 of the player's pads, optionally only on the frame it was pressed.
bool CInput::ButtonAPressed(char player, bool edge)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->PressValue(12, edge) > 0.0f) {
            m_b38 = i;
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x00017a70
bool CInput::MenuPressed12(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[12].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017ab0
bool CInput::MenuPressed13(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[13].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017af0
bool CInput::MenuPressed16(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[16].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017b30
bool CInput::MenuPressed17(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[17].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017b70  (NONMATCHING: test eax,eax where the original tests AL; needs CPad::IsComboHeld to return bool, see below)
// Matches once IsComboHeld (app_006, 0x21210) is declared `bool` and written as one
// `return a && b && ...;` expression: that still gives the callee's mov eax,1 / xor eax,eax and
// makes this caller test AL (checked in a scratch build; app_006 keeps matching).
bool CInput::AnyComboHeld()
{
    CPad *list[kNumPads];
    GetPads(list, -1);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->IsComboHeld())
            return true;
    }
    return false;
}

// FUNCTION: 0x00017bb0
// The pads a player may use: every pad for player -1; the player's own pad once one is
// assigned; otherwise every pad that no active player has claimed.
void CInput::GetPads(CPad *out[kNumPads], char player)
{
    if (player < 0) {
        for (char i = 0; i < kNumPads; i++)
            out[i] = &pads[i];
        return;
    }
    if (m_b3b[player]) {
        memset(out, 0, sizeof(CPad *) * kNumPads);
        out[padOfPlayer[player]] = &pads[padOfPlayer[player]];
        return;
    }
    for (char i = 0; i < kNumPads; i++)
        out[i] = &pads[i];
    for (char p = 0; p < kNumPlayers; p++) {
        if (m_b3b[p])
            out[padOfPlayer[p]] = 0;
    }
}

// Menu input queries on CInput, part 2, and the pad list they all use (config/tu_split.csv
// tu 8, 0x17910-0x17C50).
#include <string.h>
#include "game/input.h"
#include "core/rdataconst.h"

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

// FUNCTION: 0x000179d0 ?ButtonAPressed@CInput@@QAE_N_ND@Z
// esc11 constant-hoist order: matches with the dead zone as an extern const (g_k384A80, defined in a nogl harness file), not the kPadDeadZone constexpr (ddcb5)
// Analogue value 12 of the player's pads, optionally only on the frame it was pressed.
bool CInput::ButtonAPressed(bool edge, char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        CPad *pad = list[i];
        if (pad) {
            CPadDevice *device = pad->device;
            float v = 0.0f;
            if (device->connected) {
                v = device->value[12];
                if (edge && !device->JustPressed(12))
                    v = 0.0f;
            }
            if (Abs(v) > g_k384A80)
                pad->lastActive = g_timeNow;
            if (v > 0.0f) {
                m_b38 = i;
                return true;
            }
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

// FUNCTION: 0x00017b70
// Tests AL because CPad::IsComboHeld (app_006, 0x21210) returns bool (written as one
// `return a && b && ...;` expression, which still gives the callee's mov eax,1 / xor eax,eax).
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

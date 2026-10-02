// Per-frame pad update and pad activity helpers on CInput (config/tu_split.csv tu 12,
// 0x18110-0x182E0).
#include "game/input.h"

extern float g_timeStep;                // 0x004AE1FC

// FUNCTION: 0x00018110
// Clears every pad's menu axes and auto-repeat states.
bool CInput::ResetMenus()
{
    for (char i = 0; i < kNumPads; i++) {
        CMenuInput &menu = pads[i].menu;
        menu.x = 0.0f;
        menu.y = 0.0f;
        for (char r = 0; r < kMenuNumRepeats; r++) {
            menu.rep[r].pressed = 0;
            menu.rep[r].held = 0;
            menu.rep[r].last = 1.0f;
            menu.rep[r].timer = 0.0f;
        }
    }
    return true;
}

// FUNCTION: 0x00018170
void CInput::Update()
{
    OutputRumble();
    for (char i = 0; i < kNumPads; i++) {
        if (pads[i].AnyButton())
            pads[i].lastActive = g_timeNow;
        pads[i].menu.Update(&pads[i], g_timeStep);
    }
}

// FUNCTION: 0x000181c0
// Seconds since the player's pads last saw any input.
float CInput::IdleTime(char player)
{
    float idle = 100000000.0f;
    CPad *list[kNumPads];
    GetPads(list, player);
    float now = g_timeNow;
    for (char i = 0; i < kNumPads; i++) {
        if (list[i]) {
            float t = now - list[i]->lastActive;
            if (t < idle)
                idle = t;
        }
    }
    return idle;
}

// FUNCTION: 0x00018210
void CInput::MarkActive(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i])
            list[i]->lastActive = g_timeNow;
    }
}

// FUNCTION: 0x00018250
void CInput::StopRumble()
{
    if (rumbleOff) {
        SetRumbleEnabled(false);
        rumbleOff = false;
    }
    for (char p = 0; p < kNumPlayers; p++)
        stop[p] = true;
    OutputRumble();
}

// FUNCTION: 0x00018280
// Button 20 went down this frame on one of player 0's pads.
bool CInput::StartPressed()
{
    bool pressed = false;
    CPad *list[kNumPads];
    GetPads(list, 0);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i])
            pressed = pressed || (list[i]->device->connected && list[i]->device->JustPressed(20));
    }
    return pressed;
}

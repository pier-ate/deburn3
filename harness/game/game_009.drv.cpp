// Harness driver for src/game/game_009.cpp: call sites shaped like the originals.
#include "game/input.h"

volatile float g_timeNow;               // 0x004AE200
float g_timeStep;                       // 0x004AE1FC
const int g_menuButtons[31] = {         // 0x00384168
    2, 3, 0, 1, 16, 16, 13, 18, 21, 12, 19, 19, 22, 23, 20, 21,
    22, 23, 18, 18, 18, 19, 18, 0, 1, 2, 3, 22, 23, 18, 19,
};
float g_aiScale;                        // 0x0047A1B0
volatile float g_sink;

// 0x20CE0 stand-in (AnyButton, this=EAX): same body as the real one (app_003).
bool CPad::AnyButton()
{
    if (device->connected) {
        for (int i = 0; i < kPadNumButtons; i++)
            if (fabsf((float)Down(i)) != 0.0f)
                return true;
    }
    return false;
}

struct CPads { char pad[0x518]; CPad pads[4]; };

// 0x18170: per pad, AnyButton then menu.Update(pad, dt) with edx = &pad->menu, edi = pad
void UpdatePads(CPads *in)
{
    CPad *pad = in->pads;
    for (int n = 4; n; n--, pad++) {
        if (pad->AnyButton())
            pad->lastActive = g_timeNow;
        pad->menu.Update(pad, g_timeStep);
    }
}

#pragma inline_depth(0)
// 0x16cc03: push (x / k * 2); push 5.0f; call MaxF (cdecl)
float Scale(float x)
{
    return MaxF(5.0f, x / g_aiScale * 2.0f);
}
#pragma inline_depth()

extern "C" __declspec(dllexport) void HarnessEntry(CPads *in, float x)
{
    UpdatePads(in);
    g_sink = Scale(x);
}

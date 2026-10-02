// Harness driver for src/app/app_006.cpp: call sites shaped like the originals.
#include "game/input.h"

volatile float g_timeNow;               // 0x004AE200 (timer TU)

CPad *g_padList[4];
unsigned char g_buttons;
float g_fire = 0.5f;
volatile int g_sink;

// 0x17BB0: fills a list of the pads that belong to a player (-1 = all four).
CPad g_pads[4];
void GetPads(CPad **list, char player)
{
    if (player < 0) {
        for (int i = 0; i < 4; i++)
            list[i] = &g_pads[i];
    }
}

// 0x17B70: loop over four pads (char counter), call with ecx = pad, test al,al
bool AnyPadCombo()
{
    CPad *pads[4];
    GetPads(pads, -1);
    for (char i = 0; i < 4; i++)
        if (pads[i] && pads[i]->IsComboHeld())
            return true;
    return false;
}

extern "C" __declspec(dllexport) void HarnessEntry(CPad *pad)
{
    // 0x1180b9: mov ecx,esi; call; comiss xmm0,xmm2 (the caller ran out of inlining budget)
#pragma inline_depth(0)
    if (pad->Button16() > g_fire)
        g_buttons |= 4;
#pragma inline_depth()
    if (AnyPadCombo())
        g_sink = 1;
}

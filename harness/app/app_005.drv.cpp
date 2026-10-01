// Harness driver for src/app/app_005.cpp: call sites shaped like the originals.
#include "game/input.h"

volatile float g_timeNow;               // 0x004AE200 (timer TU)

CPad g_pads[4];
char g_curPad;                          // 0x004AED45
unsigned char g_buttons;
volatile int g_sink;
float g_fire = 0.5f;                    // 0x3A69C4

extern "C" __declspec(dllexport) void HarnessEntry(CPad *pad)
{
    // 0x118041..0x118067: player car buttons, compared with a threshold
    g_sink = (int)pad->Button14();
    if (pad->Button17() > g_fire)
        g_buttons |= 1;
    if (pad->Button18() > g_fire)
        g_buttons |= 2;
    if (pad->Button18() > g_fire)
        g_buttons |= 0x10;
    // 0x2bb49: movsx esi,[0x4aed45]; imul esi,0x188; add esi,pads; mov ecx,esi; call; ucomiss 0
    CPad *p = &g_pads[g_curPad];
    if (p->Button18() != 0.0f)
        g_sink = 8;
    // 0x27857: call; ucomiss [0x3b16e0]
    if (p->Button19Press() != 0.0f)
        g_sink = 9;
}

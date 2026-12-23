// Harness driver for src/cg1/timer/timer.cpp. The XAPI counters are in timer.xapi.nogl.cpp and the 64-bit CRT
// helpers come from harness.py's support library: both are native code in the game, so neither may be /GL here.
#include "common/pin.h"
#include "cg1/frametimer.h"

struct CGameStub { char m_pad[0x2E198]; CFrameTimer m_timer; char m_pad2[0x40]; int m_frames; bool m_hiRate; };
CGameStub g_gameStub;
extern "C" __declspec(dllexport) void HarnessEntry(int pal)
{
    if (pal)
        g_gameStub.m_timer.Init(20.0f, 100.0f);
    else
        g_gameStub.m_timer.Init(16.666666f, 100.0f);
    if (g_gameStub.m_hiRate)
        g_gameStub.m_frames = g_gameStub.m_timer.Update(2, 8);
    else
        g_gameStub.m_frames = g_gameStub.m_timer.Update(1, 4);
}

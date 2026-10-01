// Harness driver for src/cg1/timer/timer.cpp.
#include "common/pin.h"
#include "cg1/frametimer.h"

// xapilib.lib is ordinary machine code: standard stdcall.
LARGE_INTEGER g_qpc;
BOOL WINAPI QueryPerformanceFrequency(LARGE_INTEGER *f) { f->QuadPart = 733333333; return TRUE; }
BOOL WINAPI QueryPerformanceCounter(LARGE_INTEGER *c) { *c = g_qpc; return TRUE; }
PIN_FUNC(QueryPerformanceFrequency);
PIN_FUNC(QueryPerformanceCounter);

struct CGameStub { char m_pad[0x2E198]; CFrameTimer m_timer; char m_pad2[0x40]; int m_frames; bool m_hiRate; };
CGameStub g_game;
extern "C" __declspec(dllexport) void HarnessEntry(int pal)
{
    if (pal)
        g_game.m_timer.Init(20.0f, 100.0f);
    else
        g_game.m_timer.Init(16.666666f, 100.0f);
    if (g_game.m_hiRate)
        g_game.m_frames = g_game.m_timer.Update(2, 8);
    else
        g_game.m_frames = g_game.m_timer.Update(1, 4);
}

// CRT 64-bit helpers (the harness links /NODEFAULTLIB); bodies don't matter.
extern "C" __declspec(naked) void _allmul() { __asm ret 16 }
extern "C" __declspec(naked) void _alldiv() { __asm ret 16 }

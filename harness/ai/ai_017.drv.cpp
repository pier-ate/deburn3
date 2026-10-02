// Harness driver for src/ai/ai_017.cpp: call sites shaped like the originals.
#include "ai/aiplanner.h"

float g_worldTime;                      // 0x0060EA20
// A member of the world object in the game, whose address is taken: pin it so stores through
// pointers may alias it (otherwise VC schedules the load above them).
float *volatile g_worldTimePin = &g_worldTime;

// 0x176090 (ai_016): the real body, a leaf touching ECX/EDX/XMM0 only (callers keep `this` in EAX).
void CAIPlanner::ResetLanes()
{
    m_1f8 = 2;
    m_1fc = 2;
    m_node218 = m_node;
    m_node210 = m_node;
    m_1f4 = 5;
    m_1f3 = 0;
    m_214 = -1;
    m_216 = -1;
    m_2a4 = -1;
    m_2a6 = -1;
    m_220.v = _mm_setzero_ps();
    m_230.v = _mm_setzero_ps();
    m_240.v = _mm_setzero_ps();
    for (int i = 0; i < 3; i++) {
        m_260[i] = -1;
        m_264[i] = -1;
        m_26c[i] = 16;
    }
    m_250.v = _mm_setzero_ps();
}

struct CDriver
{
    char       pad[0x19C0];
    CVec4      a, b;                    // +0x19C0
    char       pad2[0x1A00 - 0x19E0];
    CAIPlanner planner;                 // +0x1A00
};

// 0x171681: xorps; lea eax,[esi+0x1a00]; movaps [esi+0x19c0],xmm0; movaps [esi+0x19d0],xmm0; call
extern "C" __declspec(dllexport) void HarnessEntry(CDriver *d)
{
    d->a.v = _mm_setzero_ps();
    d->b.v = _mm_setzero_ps();
    d->planner.Reset();
}

// Harness driver for src/ai/aiplannerreset.cpp: call sites shaped like the originals.
#include "ai/aiplanner.h"

// A member of the world object in the game, whose address is taken: pin it so stores through
// pointers may alias it (otherwise VC schedules the load above them).
float *volatile g_worldTimePin = &g_worldTime;

// 0x176090 (ai/aiplanner): the real body, a leaf touching ECX/EDX/XMM0 only (callers keep `this` in EAX).
void CAIPlanner::ResetLanes()
{
    m_cornerStage = 2;
    m_cornerKind = 2;
    m_cornerEndNode = m_node;
    m_targetNode = m_node;
    m_cornerSide = 5;
    m_wideApex = 0;
    m_cornerStartNode = -1;
    m_cornerApexNode = -1;
    m_unusedCornerNode = -1;
    m_cornerSearchNode = -1;
    m_cornerStart.v = _mm_setzero_ps();
    m_cornerApex.v = _mm_setzero_ps();
    m_cornerExit.v = _mm_setzero_ps();
    for (int i = 0; i < 3; i++) {
        m_edgeSegs[i] = -1;
        m_edgeNodes[i] = -1;
        m_edgeSides[i] = 16;
    }
    m_exitDir.v = _mm_setzero_ps();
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

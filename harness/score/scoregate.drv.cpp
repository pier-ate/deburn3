// Harness driver for src/score/scoregate.cpp: call sites shaped like the originals.
#include "score/scoregate.h"

struct CScoreState
{
    char           pad000[0x290];
    CScoreGateRef *ref290;              // +0x290
    CScoreGateRef *ref294;              // +0x294
    char           pad298[0x2A0 - 0x298];
    CMoveSegment   seg;                 // +0x2A0
    char           pad2C0[0x2DC - 0x2C0];
    int            count;               // +0x2DC
    char           pad2E0[0x2E4 - 0x2E0];
    CScoreGateRef *refs;                // +0x2E4
};

volatile int g_sink;

// 0x1944a0: mov eax,[esi+0x290]; test; je; lea ecx,[esi+0x2a0]; call; test al,al
// 0x1945ba: lea eax,[eax+edi*8]; lea ecx,[esi+0x2a0]; call; test al,al
extern "C" __declspec(dllexport) void HarnessEntry(CScoreState *s)
{
    if (s->ref290 && !CrossedGate(s->ref290, &s->seg))
        g_sink = 1;
    if (s->refs && CrossedGate(&s->refs[s->count], &s->seg))
        s->count++;
}

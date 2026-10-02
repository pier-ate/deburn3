// Harness driver for src/camera/C_vt_003AA118.cpp.
#include "camera/flowblend.h"

static void (*volatile g_fp)();
volatile int g_sink;
float g_blendFrom0, g_blendFrom1, g_blendFrom3;

void CFlowBlend::Reset() {}
void CFlowBlend::V01() {}
bool CFlowBlend::Begin(float t) { return t > 0; }
void CFlowBlend::V03(float t) { g_sink = (int)t; }
void CFlowBlend::Update(float t, int a) { g_sink = (int)t + a; }
void C_vt_003AA118::Update(float t, int a) { g_sink = (int)t - a; g_fp(); }
void CFlowSink::V00() {}
void CFlowSink::V01() {}
void CFlowSink::Notify(void *what) { g_sink = (int)what; g_fp(); }

C_vt_003AA118 g_blends[2];

extern "C" __declspec(dllexport) void HarnessEntry(int i, CFlowBlend *b, float t)
{
    g_blends[i].Start(0, 1);            // 0x1680db: add eax,0x500; mov edx,1; xor ecx,ecx
    g_blends[i].Start(1, 1);
    b->Reset();
    if (b->Begin(t))
        g_sink = 1;
}

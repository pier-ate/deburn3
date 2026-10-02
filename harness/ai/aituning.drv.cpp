// Harness driver for src/ai/aituning.cpp: one caller (0x16538: mov eax,0x47A140; call).
#include "ai/aituning.h"

CAITuning g_aiTuning;                   // 0x0047A140
volatile int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(int x)
{
    g_aiTuning.Init();
    g_sink = x;
}

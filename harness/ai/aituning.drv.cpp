// Harness driver for src/ai/aituning.cpp: one caller (0x16538: mov eax,0x47A140; call).
#include "ai/aituning.h"
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k3A69B4 = 0.2f;    // 0x003A69B4
extern const float g_k3A7F34 = 10.0f;   // 0x003A7F34
extern const float g_k3A7950 = 20.0f;   // 0x003A7950
extern const float g_k3A7964 = 30.0f;   // 0x003A7964
extern const float g_k3A5600 = 0.8f;    // 0x003A5600
extern const float g_k3A292C = 200.0f;  // 0x003A292C
extern const float g_k3A795C = 25.0f;   // 0x003A795C
extern const float g_k3A69B8 = 0.95f;   // 0x003A69B8

CAITuning g_aiTuning;                   // 0x0047A140
volatile int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(int x)
{
    g_aiTuning.Init();
    g_sink = x;
}

// Harness driver for src/camera/camera_008.cpp.
#include "camera/enginedsp.h"
#include "core/conv.h"

static void (*volatile g_fp)();
volatile int g_dspSink;
volatile float g_dspF;

CEngineDsp g_engineDsp;

// SetGains/SetParam/Commit: the real bodies (camera_008.dsp.cpp).
SDspSettings g_settings[4];
extern "C" __declspec(dllexport) void HarnessEntry(int k, int player)
{
    // 0x14996c: mov edi,[esp+0x20]; mov eax,edi; mov ecx,ebx; call; inc edi
    for (int i = 0; i < k; i++)
        UpdateEngineDsp(&g_settings[i], player++);
}

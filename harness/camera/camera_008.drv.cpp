// Harness driver for src/camera/camera_008.cpp.
#include "camera/enginedsp.h"
#include "core/conv.h"

static void (*volatile g_fp)();
volatile int g_dspSink;
volatile float g_dspF;

CEngineDsp g_engineDsp;

// SetGains/SetParam: the real bodies (camera_008.dsp.cpp). Commit (0x152CC0): this=ESI, never written.
void CDspFilter::Commit()
{
    if (m_mode == 1) {
        g_fp();
        g_dspSink = m_param[2];
        g_dspSink = m_sampleRate;
    }
}

SDspSettings g_settings[4];
extern "C" __declspec(dllexport) void HarnessEntry(int k, int player)
{
    // 0x14996c: mov edi,[esp+0x20]; mov eax,edi; mov ecx,ebx; call; inc edi
    for (int i = 0; i < k; i++)
        UpdateEngineDsp(player++, &g_settings[i]);
}

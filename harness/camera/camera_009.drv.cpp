// Harness driver for src/camera/camera_009.cpp.
#include "audio/sound3d.h"

CRacerSlotRec g_slotCars[8];
void *volatile harness_escape = g_slotCars;

// 0x1CCDD0 (this=EAX, ret AL) and 0x1CC3E0 (this=EAX, params=EDI): leaf-like stand-ins.
static void (*volatile g_fp)();
volatile int g_voiceSink;
bool CVoice::IsPlaying()
{
    g_voiceSink = *(int *)this;
    g_fp();
    return g_voiceSink != 0;
}
const void *volatile g_escParams;
void CVoice::SetParams(const CSoundParams *soundParams)
{
    const CSound3DParams *params = (const CSound3DParams *)soundParams;
    g_escParams = params;   // the real 0x1CC3E0 keeps the block's address: callers keep dead stores (esc21)
    g_voiceSink = *(int *)this;
    for (int i = 0; i < g_voiceSink; i++) {
        g_fp();
        g_voiceSink += params->flags + i;
    }
    g_voiceSink = params->priority;
}

int      g_sink;
float    g_gain[2], g_scale;
CRacer  *g_racer;
CSound3D *g_voice;
extern "C" __declspec(dllexport) void HarnessEntry(int k)
{
    // 0x149961: ebx=voice, eax=gain, esi=racer, push scale
    ((CEngineVoice *)g_racer)->Update3D(g_gain, g_voice, g_scale);
    ((CEngineVoice *)(g_racer + k))->Update3D(g_gain + 1, g_voice + k, 1.0f);
}

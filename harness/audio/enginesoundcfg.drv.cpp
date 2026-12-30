// Harness driver for src/audio/enginesoundcfg.cpp.
#include "audio/engineaudio.h"
extern const float g_k38994C = 2.2369363f;  // 0x0038994C (rdataconst.h)
extern const float g_k3A5600 = 0.8f;        // 0x003A5600 (rdataconst.h)
#include "vehicle/carentity.h"

CEngineAudioParams g_params;
float g_sink;

void UseParams(const CEngineAudioParams *p) { g_sink = p->rpm + p->turboLevel; }

extern "C" __declspec(dllexport) void HarnessEntry(char *base, int *offsets, int n,
                                                   CEngineAudioSource *src, float f)
{
    // 0x3130A: lea edi,[eax+esi]; mov [ebx],edi; call 0x159470
    for (int i = 0; i < n; i++) {
        if (offsets[i]) {
            CEngineSoundCfg *s = (CEngineSoundCfg *)(base + offsets[i]);
            offsets[i] = (int)s;
            s->Relocate();
        }
    }
    // 0x14977E: push [esp+..]; mov eax,esi; lea edx,[esp+..]; call
    CEngineAudioParams p;
    GetEngineParamsOf(&p, *src, f);
    UseParams(&p);
    CEngineAudioParams q;
    GetEngineParamsOf(&q, *src, f * 2.0f);
    UseParams(&q);
}

// Harness driver for src/audio/enginecurves.cpp.
#include "camera/trackdata.h"
#include "audio/enginesoundcfg.h"

struct CTrackLoader { char pad[0x574]; CTrackData *data; int f578; };
char *g_trackTables[4];                 // 0x73A164..

struct CEngineAudioState : CEngineSoundEval { char pad[0x34]; CEngineSoundCfg *cfg; };
float g_outputs[4][CURVE_OUTPUTS];
float g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(CTrackLoader *ld, CEngineAudioState *st,
                                                   const float *inputs)
{
    // 0x18B779: mov ecx,[edi+0x574]; mov [edi+0x578],0; call; then copy tables to globals
    ld->f578 = 0;
    ld->data->Relocate();
    g_trackTables[0] = (char *)ld->data;
    g_trackTables[1] = ld->data->roadPoints;
    // 0x1498E2: mov ecx,[ebp+0x34]; lea edx,[esp+..]; push edx; mov eax,ebx; push eax; push ecx; call
    float out[4][CURVE_OUTPUTS];
    st->EvaluateCurves(st->cfg, inputs, out);
    g_sink = out[0][3];
    st->EvaluateCurves(st->cfg, inputs + 8, g_outputs);
}

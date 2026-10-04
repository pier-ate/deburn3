// Harness driver for src/audio/audio_019.cpp.
#include "audio/dspfilter.h"
#include "camera/enginedsp.h"
#include "audio/soundmgr.h"
#include "common/conv.h"

int g_soundEngineTable2[4];
static void (*volatile g_fp)();
static volatile int g_si;
int SDspFilterSlot::Create(int index, void *effects, int id, int idArg)
{
    CONV_STACK(idArg);
    g_si = index << (int)this;
    int t = g_si;
    g_fp();
    ((int *)effects)[0] = id;
    ((int *)effects)[1] = id;
    g_si = idArg + t;
    g_si = t;
    g_si = t * 3;
    return t + g_si;
}

struct CDspPair { char pad[0xB8]; CDspFilter a; char pad2[0x12C - 0xB8 - sizeof(CDspFilter)]; CDspFilter b; };
CDspPair g_dsp[2];                      // 0x411C20 + player offset
struct CFxParams { int pad[6]; float gainB; char pad2[4]; float values[8]; };

extern "C" __declspec(dllexport) void HarnessEntry(int player, CFxParams *p, float gainA)
{
    ((CEngineDsp *)&g_dsp[player])->Init(p);   // 0x135089 (this=ESI, effects=EAX)
    // 0x159250: lea esi,[ebx+0xB8]; push [edi+0x18]; mov ecx,esi; call 0x152B50 (a in XMM0)
    CDspFilter *f = &g_dsp[player].a;
    f->SetGains(gainA * 0.5f, p->gainB);
    // 0x159304: push [edi]; mov eax,ebx; call 0x152BE0 (this in ESI), ids 0..
    for (int id = 0; id < 8; id++)
        f->SetParam(id, p->values[id]);
#pragma inline_depth(0)
    g_dsp[player].b.m_gainA = g_dsp[player].b.ToFixed(gainA);
#pragma inline_depth()
}

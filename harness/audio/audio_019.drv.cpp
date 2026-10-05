// Harness driver for src/audio/audio_019.cpp.
#include "audio/dspfilter.h"
#include "camera/enginedsp.h"
#include "audio/soundmgr.h"
#include "common/conv.h"
#include "common/pin.h"
#include "audio/sound3d.h"
#include "core/random.h"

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

// 0x20BC00 / 0x20BCB0: RenderWare DSP calls outside LTCG (cdecl, all arguments on the stack).
extern "C" void RwDspSetPosition(int handle, const CVec3f *pos) { g_si = handle; g_si = (int)pos->x; g_fp(); }
extern "C" void RwDspSetValue(int handle, int value) { g_si = handle + value; g_fp(); }
PIN_FUNC(RwDspSetPosition); PIN_FUNC(RwDspSetValue);
// p278: the RenderWare-side calls of SDspFilterSlot::Create (0x152800), cdecl outside LTCG.
#include "cg1/audioengine.h"
extern "C" void RwDspSetValueF(int handle, float value) { g_si = handle; g_si = (int)value; g_fp(); }
extern "C" void Rw20BC60(int handle, float value) { g_si = handle; g_si = (int)value; g_fp(); }
extern "C" void Rw20BC40(int handle, float value) { g_si = handle; g_si = (int)value; g_fp(); }
extern "C" int Rw20B450(int p, void *block, int a, int b, int c) { g_si = p + a + b + c; g_si = *(int *)block; g_fp(); return g_si; }
extern "C" int Rw1F6370(int a, int b) { g_si = a + b; g_fp(); return g_si; }
extern "C" int Rw1F63B0(int obj, int a, int b) { g_si = obj + a + b; g_fp(); return g_si; }
extern "C" int Rw1F5AA0(int obj) { g_si = obj; g_fp(); return g_si; }
extern "C" void Rw20C2D0(void *obj, int arg) { g_si = (int)obj + arg; g_fp(); }
extern "C" void RwVoiceSetChannelLevel(void *voice, int channel, float level) { g_si = (int)voice + channel; g_si = (int)level; g_fp(); }
PIN_FUNC(RwDspSetValueF); PIN_FUNC(Rw20BC60); PIN_FUNC(Rw20BC40); PIN_FUNC(Rw20B450); PIN_FUNC(Rw1F6370);
PIN_FUNC(Rw1F63B0); PIN_FUNC(Rw1F5AA0); PIN_FUNC(Rw20C2D0); PIN_FUNC(RwVoiceSetChannelLevel);
CRacerSlotRec g_slotCars[4];

struct CDspPair { char pad[0xB8]; CDspFilter a; char pad2[0x12C - 0xB8 - sizeof(CDspFilter)]; CDspFilter b; };
CDspPair g_dsp[2];                      // 0x411C20 + player offset
struct CFxParams { int pad[6]; float gainB; char pad2[4]; float values[8]; };

extern "C" __declspec(dllexport) void HarnessEntry(int player, CFxParams *p, float gainA)
{
    ((CEngineDsp *)&g_dsp[player])->Init(p);   // 0x135089 (this=ESI, effects=EAX)
    // 0x159250: lea esi,[ebx+0xB8]; push [edi+0x18]; mov ecx,esi; call 0x152B50 (a in XMM0)
    ((CEngineDsp *)&g_dsp[player])->Func_152720();   // 0x13F0F2 (this=ESI)
    CDspFilter *f = &g_dsp[player].a;
    f->SetGains(gainA * 0.5f, p->gainB);
    // 0x159304: push [edi]; mov eax,ebx; call 0x152BE0 (this in ESI), ids 0..
    for (int id = 0; id < 8; id++)
        f->SetParam(id, p->values[id]);
#pragma inline_depth(0)
    g_dsp[player].b.m_gainA = g_dsp[player].b.ToFixed(gainA);
#pragma inline_depth()
}

// 0x152CC0 Commit: 0x20A1B0 (RW DSP, cdecl) and the globals it reads.
int g_dspJitterBase = 0xF;
unsigned g_dspJitterRange = 0xA;
CRandom g_rand47A078;
void RwDspPushParam(int handle, SDspParam *param) { g_si = handle; g_si = (int)param; g_si = *(int *)param->data; g_fp(); }
PIN_FUNC(RwDspPushParam);
extern "C" __declspec(dllexport) void HarnessCommit(CDspFilter *f) { f->Commit(); }

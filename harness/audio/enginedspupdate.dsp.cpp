// The real CDspFilter::SetGains/SetParam (src/audio/dspfilter.cpp) as callees of audio/enginedspupdate.
#include "../../src/audio/dspfilter.cpp"

// dspfilter.cpp also defines 0x1528E0 (p77_aud), which uses these; audio/enginedspupdate never calls it.
#include "camera/enginedsp.h"
#include "audio/soundmgr.h"
extern int g_soundEngineTable2[];
static void (*volatile g_c8dspfp)();
// SDspFilterSlot::Create 0x152800 is now built from dspfilter.cpp everywhere (esc469); its RenderWare
// callees stay unresolved here (audio/enginedspupdate never calls it).

// dspfilter.cpp's 0x152720 (p96_aud) calls these; audio/enginedspupdate never calls it.
#include "common/pin.h"
extern "C" void RwDspSetPosition(int handle, const CVec3f *pos) { g_c8dspfp(); (void)handle; (void)pos; }
extern "C" void RwDspSetValue(int handle, int value) { g_c8dspfp(); (void)handle; (void)value; }
PIN_FUNC(RwDspSetPosition); PIN_FUNC(RwDspSetValue);
// The RenderWare-side callees of the real SDspFilterSlot::Create (cdecl, outside LTCG).
#include "cg1/audioengine.h"
extern "C" void RwDspSetValueF(int handle, float value) { g_c8dspfp(); (void)handle; (void)value; }
extern "C" void Rw20BC60(int handle, float value) { g_c8dspfp(); (void)handle; (void)value; }
extern "C" void Rw20BC40(int handle, float value) { g_c8dspfp(); (void)handle; (void)value; }
extern "C" int Rw20B450(int p, void *block, int a, int b, int c) { g_c8dspfp(); return p + a + b + c + (int)block; }
extern "C" int Rw1F6370(int a, int b) { g_c8dspfp(); return a + b; }
extern "C" int Rw1F63B0(int obj, int a, int b) { g_c8dspfp(); return obj + a + b; }
extern "C" int Rw1F5AA0(int obj) { g_c8dspfp(); return obj; }
extern "C" void Rw20C2D0(void *obj, int arg) { g_c8dspfp(); (void)obj; (void)arg; }
extern "C" void RwVoiceSetChannelLevel(void *voice, int channel, float level) { g_c8dspfp(); (void)voice; (void)channel; (void)level; }
PIN_FUNC(RwDspSetValueF); PIN_FUNC(Rw20BC60); PIN_FUNC(Rw20BC40); PIN_FUNC(Rw20B450); PIN_FUNC(Rw1F6370);
PIN_FUNC(Rw1F63B0); PIN_FUNC(Rw1F5AA0); PIN_FUNC(Rw20C2D0); PIN_FUNC(RwVoiceSetChannelLevel);

// Externals of the real CDspFilter::Commit (0x152CC0): 0x20A1B0 (RW DSP, cdecl) and its globals.
#include "common/pin.h"
#include "core/random.h"
static void (*volatile g_commitFp)();
static volatile int g_commitSink;
extern int g_dspJitterBase;
extern unsigned g_dspJitterRange;
extern CRandom g_rand47A078;
void RwDspPushParam(int handle, SDspParam *param) { g_commitSink = handle; g_commitSink = (int)param; g_commitSink = *(int *)param->data; g_commitFp(); }
PIN_FUNC(RwDspPushParam);

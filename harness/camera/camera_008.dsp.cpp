// The real CDspFilter::SetGains/SetParam (src/audio/audio_019.cpp) as callees of camera_008.
#include "../../src/audio/audio_019.cpp"

// audio_019.cpp also defines 0x1528E0 (p77_aud), which uses these; camera_008 never calls it.
#include "camera/enginedsp.h"
#include "audio/soundmgr.h"
int g_soundEngineTable2[4];
static void (*volatile g_c8dspfp)();
int SDspFilterSlot::Create(int index, void *effects, int id, int idArg)
{
    g_c8dspfp();
    return index + id + idArg + (int)effects;
}

// audio_019.cpp's 0x152720 (p96_aud) calls these; camera_008 never calls it.
#include "common/pin.h"
extern "C" void RwDspSetPosition(int handle, const CVec3f *pos) { g_c8dspfp(); (void)handle; (void)pos; }
extern "C" void RwDspSetValue(int handle, int value) { g_c8dspfp(); (void)handle; (void)value; }
PIN_FUNC(RwDspSetPosition); PIN_FUNC(RwDspSetValue);
CRacerSlotRec g_slotCars[8];

// Externals of the real CDspFilter::Commit (0x152CC0): 0x20A1B0 (RW DSP, cdecl) and its globals.
#include "common/pin.h"
#include "core/random.h"
static void (*volatile g_commitFp)();
static volatile int g_commitSink;
int g_dspJitterBase = 0xF;
unsigned g_dspJitterRange = 0xA;
CRandom g_rand47A078;
void RwDspPushParam(int handle, SDspParam *param) { g_commitSink = handle; g_commitSink = (int)param; g_commitSink = *(int *)param->data; g_commitFp(); }
PIN_FUNC(RwDspPushParam);

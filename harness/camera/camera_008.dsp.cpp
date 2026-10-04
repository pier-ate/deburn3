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

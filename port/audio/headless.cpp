// PC port: the RenderWare Audio calls the game makes that are not ported yet (the RW-side device, listener, output
// paths and channel levels, hardware-voice parameters, the looped "channel" handles, streams, DSP): every call
// succeeds, creators hand out zeroed dummy objects, streams report "stopped". C names with the original's cdecl
// convention (the game calls them outside LTCG); the parameter types are the port's own (the game's headers
// declare them with placeholders). Ported so far: wave dictionaries (port/rw/audio/rwawave.cpp) and one-shot
// sounds on the mixer (port/rw/audio/rwasound.cpp); docs/research/pc-port.md "Audio".
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {
bool TraceOn()
{
    static int on = -1;
    if (on < 0)
        on = getenv("B3_AUDIOLOG") != NULL;
    return on != 0;
}
#define ATRACE(...) do { if (TraceOn()) fprintf(stderr, "audio: " __VA_ARGS__); } while (0)
// zeroed objects for handles the game keeps and passes back (it reads a few fields of some directly)
struct Dummy { unsigned char bytes[0x400]; };
Dummy s_dummies[256];
unsigned s_nextDummy;

void *NewDummy()
{
    Dummy *d = &s_dummies[s_nextDummy++ % 256];
    memset(d, 0, sizeof *d);
    return d;
}
}

extern "C" {
// ---- device, frames, listener (0x1F5810..0x1F7A90, 0x209FF0, 0x20A1F0, 0x20B3D0)
// PORT 0x001F5990 AudioOpenDevice
int AudioOpenDevice(int, int) { return 1; }
// PORT 0x001F5880 AudioDeviceReset
void AudioDeviceReset() {}
// PORT 0x0020B3D0 AudioMixerReset
void AudioMixerReset() {}
// PORT 0x00209FF0 AudioLoadDspImage
void *AudioLoadDspImage(int, const void *, int, int, int) { return NewDummy(); }
// PORT 0x001F7150 AudioCreateListener
int AudioCreateListener(int, int, int, int) { return (int)(size_t)NewDummy(); }
// PORT 0x001F7A90 AudioCreateListenerObj
void *AudioCreateListenerObj(int, int, int) { return NewDummy(); }
// PORT 0x001F77C0 AudioListenerPrepareA
void AudioListenerPrepareA(int) {}
// PORT 0x001F7810 AudioListenerPrepareB
void AudioListenerPrepareB(int) {}
// PORT 0x0020A1F0 AudioAttachEffects
void AudioAttachEffects(void *, void *) {}
void AudioSetI3DL2Listener(void *, const void *) {}
// PORT 0x001F7800 AudioSetListenerMode
void AudioSetListenerMode(int) {}

// PORT 0x001F5F30 RwAudioFree
void RwAudioFree(void *, int, int) {}

// ---- hardware-voice parameters (the port never hands out hardware voices: port/rw/audio/rwasound.cpp), 3D
// PORT 0x001F5A30 RwHandleRelease
void RwHandleRelease(int) {}
// PORT 0x001FBBB0 RwSoundGetParam
int RwSoundGetParam(void *, int, int, int) { return 0; }
// PORT 0x001FBB40 RwSoundSetParam
void RwSoundSetParam(void *, int, int, float) {}
// PORT 0x001FBAE0 RwSoundSetVec
void RwSoundSetVec(void *, int, int, const float *) {}
// PORT 0x0020BC20 RwSoundSetVelocity
void RwSoundSetVelocity(int, const float *) {}
// PORT 0x0020BC00 RwDspSetPosition
void RwDspSetPosition(int, const float *) {}
// PORT 0x001FACB0 RwVoiceSetMixFlag
void RwVoiceSetMixFlag(void *, int) {}
// PORT 0x0020BC40 Rw20BC40
void Rw20BC40(int, float) {}
// PORT 0x0020BC60 Rw20BC60
void Rw20BC60(int, float) {}
// PORT 0x0020C280 Rw20C280
int Rw20C280(int) { return 0; }
// PORT 0x001F8580 Rw1F8580
void Rw1F8580(int, unsigned *out) { if (out) *out = 0; }
// PORT 0x001F8B10 Rw1F8B10
int Rw1F8B10(int, const void *, int) { return 0; }
// PORT 0x001F9050 Rw1F9050
int Rw1F9050(int, int, int, int, int) { return (int)(size_t)NewDummy(); }
// PORT 0x001F9350 Rw1F9350
void Rw1F9350(int h, int a) { ATRACE("Rw1F9350 %x %x %s\n", h, a, a ? (const char *)(a - 0x100) : ""); }
// PORT 0x001FA7D0 Rw1FA7D0
int Rw1FA7D0(int, int) { return 0; }
// PORT 0x001FB1A0 Rw1FB1A0
void Rw1FB1A0(int, int) {}
// PORT 0x001FBE70 Rw1FBE70
void Rw1FBE70(void *, void *, int) {}

// ---- streams (state 0 = stopped; the game treats 5..6 as playing)
// PORT 0x001F9310 RwStreamCmd_1F9310
void RwStreamCmd_1F9310(int, int) {}
// PORT 0x001F9220 RwStreamGetInfo
void RwStreamGetInfo(int, void *) {}
// PORT 0x001F9400 RwStreamGetState
int RwStreamGetState(int) { return 0; }
// PORT 0x001F9670 RwStreamGetVoice
void RwStreamGetVoice(int, void *) {}
// PORT 0x001F94A0 RwStreamQuery
void RwStreamQuery(int, void *) {}
// PORT 0x001F9170 RwStreamRequest
void RwStreamRequest(int, void *) {}
// PORT 0x001F93C0 RwStreamSetState
void RwStreamSetState(int h, int s) { ATRACE("RwStreamSetState %x %d\n", h, s); }
// PORT 0x001F9410 RwStreamSetVoiceLevel
void RwStreamSetVoiceLevel(int, void *) {}
// PORT 0x001F9460 RwStreamSetVolume
void RwStreamSetVolume(int, float) {}
}

// a DSP parameter block for a voice's filter (include/audio/dspfilter.h; C++ linkage there)
struct SDspParam;
void RwDspPushParam(int, SDspParam *) {}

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
// AudioLoadDspImage, AudioSetI3DL2Listener, RwDspPushParam: port/rw/audio/rwadevice.cpp
// PORT 0x001F77C0 AudioListenerPrepareA
void AudioListenerPrepareA(int) {}
// PORT 0x001F7810 AudioListenerPrepareB
void AudioListenerPrepareB(int) {}
// PORT 0x0020A1F0 AudioAttachEffects
void AudioAttachEffects(void *, void *) {}
// AudioCreateListener, AudioSetListenerMode: port/rw/audio/rwa3d.cpp

// PORT 0x001F5F30 RwAudioFree
void RwAudioFree(void *, int, int) {}

// ---- hardware-voice parameters (the port never hands out hardware voices: port/rw/audio/rwasound.cpp), 3D
// PORT 0x001F5A30 RwMixLevelsDestroy
void RwMixLevelsDestroy(int) {}
// PORT 0x001FBBB0 RwSoundGetParam
int RwSoundGetParam(void *, int, int, int) { return 0; }
// PORT 0x001FBB40 RwSoundSetParam
void RwSoundSetParam(void *, int, int, float) {}
// PORT 0x001FBAE0 RwSoundSetVec
void RwSoundSetVec(void *, int, int, const float *) {}
// RwSoundSetVelocity, RwDspSetPosition, RwaVoiceSetMinDistance, RwaVoiceSetMaxDistance (voice-handle 3D): port/rw/audio/rwavoice.cpp
// PORT 0x001FACB0 RwVoiceSetMixFlag
void RwVoiceSetMixFlag(void *, int) {}
// PORT 0x001F8580 RwaClassInitParams
void RwaClassInitParams(int, unsigned *out) { if (out) *out = 0; }
// PORT 0x001F8B10 RwaClassFindByUUID
int RwaClassFindByUUID(int, const void *, int) { return 0; }
// PORT 0x001FB1A0 RwaSoundSetMixLevels
// (routes a pool sound to its output path; the game calls it only with surround speakers: CSoundPlayer::Init)
void RwaSoundSetMixLevels(int sound, int path) { ATRACE("RwaSoundSetMixLevels sound %x path %x (surround routing)\n", sound, path); }
// PORT 0x001FBE70 RwaSoundManagerSetVoices
void RwaSoundManagerSetVoices(void *, void *, int) {}

// streams (RwStream*, RwaStreamCreate, RwaStreamOpen, RwaVoiceGetWave, RwaWaveGetSamplesFromBytes): port/rw/audio/rwastream.cpp
}

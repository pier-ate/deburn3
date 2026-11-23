// PC port: RenderWare Audio (the RW-side sound device, banks, voices, streams and DSP calls the game makes) as a
// headless back end: no output, every call succeeds, creators hand out zeroed dummy objects, banks load as empty
// sound lists, streams report "stopped". C names with the original's cdecl convention (the game calls them outside
// LTCG); the parameter types are the port's own (the game's headers declare them with placeholders). The real
// mixer (SDL3 audio, Xbox ADPCM, the DSP effects) replaces this file.
#include <string.h>

namespace {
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

struct EmptyList { unsigned count; void *entries[1]; };
EmptyList s_emptyList;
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
// PORT 0x001F5810 AudioBeginFrame
void AudioBeginFrame() {}
// PORT 0x001F5840 AudioEndFrame
void AudioEndFrame() {}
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

// ---- banks and sound lists
// PORT 0x001F6D40 RwBankOpen
void RwBankOpen(const char *, void *, int, int, int, int, int, void *owner)
{
    // the owner's +0x00 list and +0x2C status (src/cg1/audio/audioengine.cpp SBankOwner): status 0 = pending,
    // so the game polls; the poll then reports done with an empty list
    if (!owner)
        return;
    *(void **)owner = &s_emptyList;
    *(int *)((char *)owner + 0x2C) = 0;
}
// PORT 0x001F70C0 RwBankPoll
int RwBankPoll(void *) { return 0x100; }   // done (BankRead marks the bank loaded: state 0x100)
// PORT 0x001F6890 RwBankFinish
void RwBankFinish(void *) {}
// PORT 0x001F65A0 RwListCount
unsigned RwListCount(void *) { return 0; }   // every list is s_emptyList
// PORT 0x001F6590 RwListGet
void *RwListGet(void *, unsigned) { return 0; }
// PORT 0x001F6720 RwListFree
void RwListFree(void *) {}
// PORT 0x001F68D0 RwListDestroy
void RwListDestroy(void *) {}
// PORT 0x001F5F30 RwAudioFree
void RwAudioFree(void *, int, int) {}
// PORT 0x001F6C40 RwAudioFunc_1F6C40
// The bank list's load owner (CSoundBankList::Init stores RwAudioFunc_1F6C40(0) at +0: BankRead reads its +0x2C
// status): with no argument, a fresh zeroed owner.
void *RwAudioFunc_1F6C40(void *arg) { return arg ? arg : NewDummy(); }

// ---- voices and sounds
// PORT 0x0020B450 Rw20B450
int Rw20B450(int, void *, int, int, int) { return (int)(size_t)NewDummy(); }
// PORT 0x001F5A30 RwHandleRelease
void RwHandleRelease(int) {}
// PORT 0x0020BEB0 RwSoundDetachHandle
void RwSoundDetachHandle(void *, int) {}
// PORT 0x0020BCD0 RwSoundGetGain
float RwSoundGetGain(void *) { return 0.0f; }
// PORT 0x001FBBB0 RwSoundGetParam
int RwSoundGetParam(void *, int, int, int) { return 0; }
// PORT 0x0020BDB0 RwSoundGetPosition
int RwSoundGetPosition(void *) { return 0; }
// PORT 0x0020BD20 RwSoundHandleBusy
int RwSoundHandleBusy(void *) { return 0; }
// PORT 0x001FB140 RwSoundSetCallback
void RwSoundSetCallback(void *, void *) {}
// PORT 0x0020BC80 RwSoundSetFrequency
void RwSoundSetFrequency(int, float) {}
// PORT 0x0020BDC0 RwSoundSetLooped
void RwSoundSetLooped(int, int) {}
// PORT 0x0020C290 RwSoundSetPan
void RwSoundSetPan(int, float) {}
// PORT 0x001FBB40 RwSoundSetParam
void RwSoundSetParam(void *, int, int, float) {}
// PORT 0x0020BD30 RwSoundSetPosition
void RwSoundSetPosition(void *, int) {}
// PORT 0x001FBAE0 RwSoundSetVec
void RwSoundSetVec(void *, int, int, const float *) {}
// PORT 0x0020BC20 RwSoundSetVelocity
void RwSoundSetVelocity(int, const float *) {}
// PORT 0x001FB100 RwSoundStop
void RwSoundStop(void *, int) {}
// PORT 0x0020BCE0 RwSoundStopHandle
void RwSoundStopHandle(void *, int) {}
// PORT 0x0020BC00 RwDspSetPosition
void RwDspSetPosition(int, const float *) {}
// PORT 0x0020BCB0 RwDspSetValue
void RwDspSetValue(int, int) {}
void RwDspSetValueF(int, float) {}
// PORT 0x001F5A10 RwVoiceSetChannelLevel
void RwVoiceSetChannelLevel(void *, int, float) {}
// PORT 0x001FACB0 RwVoiceSetMixFlag
void RwVoiceSetMixFlag(void *, int) {}
// PORT 0x0020BC40 Rw20BC40
void Rw20BC40(int, float) {}
// PORT 0x0020BC60 Rw20BC60
void Rw20BC60(int, float) {}
// PORT 0x0020C280 Rw20C280
int Rw20C280(int) { return 0; }
// PORT 0x0020C2D0 Rw20C2D0
void Rw20C2D0(void *, int) {}
// PORT 0x001F5AA0 Rw1F5AA0
int Rw1F5AA0(int) { return 0; }
// PORT 0x001F6370 Rw1F6370
int Rw1F6370(int, int) { return 0; }
// PORT 0x001F63B0 Rw1F63B0
int Rw1F63B0(int, int, int) { return 0; }
// PORT 0x001F8580 Rw1F8580
void Rw1F8580(int, unsigned *out) { if (out) *out = 0; }
// PORT 0x001F8B10 Rw1F8B10
int Rw1F8B10(int, const void *, int) { return 0; }
// PORT 0x001F9050 Rw1F9050
int Rw1F9050(int, int, int, int, int) { return (int)(size_t)NewDummy(); }
// PORT 0x001F9350 Rw1F9350
void Rw1F9350(int, int) {}
// PORT 0x001FA7D0 Rw1FA7D0
int Rw1FA7D0(int, int) { return 0; }
// PORT 0x001FAFA0 Rw1FAFA0
int Rw1FAFA0(int, int, int, int, int) { return (int)(size_t)NewDummy(); }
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
void RwStreamSetState(int, int) {}
// PORT 0x001F9410 RwStreamSetVoiceLevel
void RwStreamSetVoiceLevel(int, void *) {}
// PORT 0x001F9460 RwStreamSetVolume
void RwStreamSetVolume(int, float) {}
}

// a DSP parameter block for a voice's filter (include/audio/dspfilter.h; C++ linkage there)
struct SDspParam;
void RwDspPushParam(int, SDspParam *) {}

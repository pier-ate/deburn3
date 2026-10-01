// Sound manager (provisional), global g_soundMgr at 0x0040B310 (vtable 0x3AD174, classes.md).
// Its engine-level update (0x1CA530) lives in the audio engine core (0x1C9600-0x1CE1F0); the
// per-frame service wrapper below brackets it with the RenderWare-audio-side frame calls
// 0x1F5810/0x1F5840 (cdecl, outside LTCG).
#ifndef AUDIO_SOUNDMGR_H
#define AUDIO_SOUNDMGR_H

#include "audio/soundparams.h"

extern "C" void AudioBeginFrame();      // 0x001F5810 (RW audio side; sets 0x41B41C)
extern "C" void AudioEndFrame();        // 0x001F5840 (clears 0x41B41C, counts frames in 0x41B418)

// RW-audio-side DSP set-up (0x1F5990, 0x1F5880, 0x20B3D0, 0x209FF0; cdecl, outside LTCG).
struct CDspImageDesc;
extern "C" int   AudioOpenDevice(int a, int b);                         // 0x001F5990
extern "C" void  AudioDeviceReset();                                    // 0x001F5880
extern "C" void  AudioMixerReset();                                     // 0x0020B3D0
extern "C" void *AudioLoadDspImage(int a, const CDspImageDesc *desc, int b, int c, int d); // 0x00209FF0
extern int g_audioDevice;               // 0x003C1068

extern float g_sfxVolumeScale;          // 0x003EBFCC
extern float g_audio3EBFD0;             // 0x003EBFD0
extern float g_audioTime;               // 0x004AE200 (also the pad activity timestamp, pilot-render)
extern int   g_audio4D53AC;             // 0x004D53AC
extern float g_audio4AE1FC;             // 0x004AE1FC

class CSoundMgr
{
public:
    // vtable 0x003AD174 (I18: five slots, no arguments).
    virtual void Slot0();               // 0x001356E0
    virtual void Slot1();               // 0x00135710
    virtual void Slot2();               // 0x001CA780
    virtual void LoadEffects();         // 0x0014A4E0: loads Sound/DSP/B3XboxFx.bin (b3xboxfx.cpp)
    virtual void DisableEffects();      // 0x0014A6A0: m_effectsOn = false

    // 0x001CA530: this in EAX, four stack arguments, ret 0x10. Updates the listeners, the active
    // voices and streams, then the player at +0x534.
    void UpdateEngine(float sfxVolume, float b, float time, float d);

    // Header inline; out-of-line copy at 0x001354A0 (this in ESI). Also inlined at 0x16E40,
    // 0x170B0, 0x71000 (twice) and 0x135500 (twice).
    void Service()
    {
        AudioBeginFrame();
        UpdateEngine(m_sfxVolume * (1.0f / 255.0f) * g_sfxVolumeScale, g_audio3EBFD0, g_audioTime,
                     (float)g_audio4D53AC * g_audio4AE1FC);
        AudioEndFrame();
    }

    bool          m_surround;           // +0x0004 (XGetAudioFlags reported Dolby surround)
    char          m_pad0005[0x4E4 - 0x5];
    CSoundBankList m_banks;             // +0x04E4 (0x0040B7F4), was g_soundBanks
    CSoundPlayer  m_player;             // +0x0534 (0x0040B844), was g_soundPlayer
    char          m_pad2DC4[0x2DFC - 0x2DC4];
    void         *m_effects;            // +0x2DFC DSP effect image from 0x209FF0
    char          m_pad2E00[4];
    bool          m_effectsOn;          // +0x2E04
    char          m_pad2E05[0x6B64 - 0x2E05];
    unsigned char m_sfxVolume;          // +0x6B64 (0..255)
};

extern CSoundMgr g_soundMgr;            // 0x0040B310

#endif

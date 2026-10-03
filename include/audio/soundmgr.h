// Sound manager (provisional), global g_soundMgr at 0x0040B310 (vtable 0x3AD174, classes.md).
// Its engine-level update (0x1CA530) lives in the audio engine core (0x1C9600-0x1CE1F0); the
// per-frame service wrapper below brackets it with the RenderWare-audio-side frame calls
// 0x1F5810/0x1F5840 (cdecl, outside LTCG).
#ifndef AUDIO_SOUNDMGR_H
#define AUDIO_SOUNDMGR_H

#include "audio/soundparams.h"
#include "audio/musicplayer.h"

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
extern float g_audio4A1EF0;             // 0x004A1EF0
extern float g_sfxGainCScale;           // 0x003EC424 (0.3)
extern int   g_audio3F9D04;             // 0x003F9D04
extern float g_audio4AE1FC;             // 0x004AE1FC

// Engine-core sub-objects of the manager (audio engine core, 0x1C9600-0x1CE1F0; placeholders).
struct CSoundStreams                    // CSoundMgr+0x8
{
    void StopAll();                     // 0x001CE1F0 (this=EBX)
    char m_pad[0x4E4 - 0x8];
};

struct CStreamVoice;                    // audio/trackaudio.h

struct CVoicePool                       // CSoundMgr+0x2DC4
{
    void StopAll();                     // 0x001CC0C0 (this=EAX)
    void Release(CStreamVoice *voice);  // 0x001CC010 (this=EAX, voice on the stack, ret 4)
    char m_pad[0x2DFC - 0x2DC4];
};

// The music player sits inside the manager at +0x62D8 (g_musicPlayer, 0x004115E8;
// audio/musicplayer.h). m_music below stays a byte range: CMusicPlayer's known fields run to
// +0x5F8, past the manager fields that follow m_music, so the two layouts disagree somewhere.

class CSoundMgr
{
public:
    // vtable 0x003AD174 (I18: five slots, no arguments).
    virtual void Slot0();               // 0x001356E0: pauses the voices and the music stream
    virtual void Slot1();               // 0x00135710: resumes them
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
        float volume = m_sfxVolume * (1.0f / 255.0f);
        UpdateEngine(volume * g_sfxVolumeScale, g_audio3EBFD0, g_audioTime,
                     (float)g_audio4D53AC * g_audio4AE1FC);
        AudioEndFrame();
    }

    // Header inline; out-of-line copy at 0x001356A0 (this in ESI, tail jump to AudioEndFrame).
    // Also inlined at 0x135500 and 0x135240.
    void StopAll()
    {
        ((CMusicPlayer *)m_music)->Stop();
        AudioBeginFrame();
        m_player.StopAll();
        m_voicePool.StopAll();
        m_streams.StopAll();
        AudioEndFrame();
    }

    // Applies an SFX gain to the three mix levels (inlined in 0x135500 and 0x135740).
    void SetSfxGains(float gain)
    {
        m_sfxGainB = gain * 0.85f;
        float c = g_sfxGainCScale * gain;
        m_sfxGain = gain;
        m_sfxGainC = c;
    }

    bool Shutdown();                    // 0x00135500 (this=EAX)
    void SetSfxVolume(float volume);    // 0x00135740 (this=ESI, ret 4)
    bool IsIdle();                      // 0x001CA5A0 (this=ESI)
    void PauseVoices();                 // 0x001CA680 (this=ECX)
    void ResumeVoices();                // 0x001CA710 (this=ECX)
    void Func_1CA620();                 // 0x001CA620 (this on the stack, ret 4): releases listeners, voices and streams

    bool          m_surround;           // +0x0004 (XGetAudioFlags reported Dolby surround)
    char          m_pad0005[3];
    CSoundStreams m_streams;            // +0x0008
    CSoundBankList m_banks;             // +0x04E4 (0x0040B7F4), was g_soundBanks
    CSoundPlayer  m_player;             // +0x0534 (0x0040B844), was g_soundPlayer
    CVoicePool    m_voicePool;          // +0x2DC4
    void         *m_effects;            // +0x2DFC DSP effect image from 0x209FF0
    int           m_2e00;               // +0x2E00 (0x17 after loading, 0x18 after Shutdown)
    bool          m_effectsOn;          // +0x2E04
    char          m_pad2E05[0x4794 - 0x2E05];
    float         m_sfxGain;            // +0x4794
    float         m_sfxGainB;           // +0x4798 0.85 x
    float         m_sfxGainC;           // +0x479C g_sfxGainCScale x
    char          m_pad47A0[0x62D8 - 0x47A0];
    char          m_music[0x6370 - 0x62D8]; // +0x62D8 CMusicPlayer (0x004115E8)
    void         *m_musicStream;        // +0x6370 its CMusicStream::m_stream (IDirectSoundStream)
    char          m_pad6374[0x63A4 - 0x6374];
    unsigned long m_musicFlags;         // +0x63A4 its CMusicStream::m_flags (0x10: stopped)
    char          m_pad63A8[0x6B50 - 0x63A8];
    void         *m_bank;               // +0x6B50 the loaded generic bank (0x1C9C80)
    int           m_6b54;               // +0x6B54
    int           m_6b58;               // +0x6B58
    int           m_6b5c;               // +0x6B5C
    int           m_6b60;               // +0x6B60
    unsigned char m_sfxVolume;          // +0x6B64 (0..255)
    bool          m_6b65;               // +0x6B65
};
extern CSoundMgr g_soundMgr;            // 0x0040B310

#endif

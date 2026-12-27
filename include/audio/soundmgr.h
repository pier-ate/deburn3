// Sound manager (provisional), global g_soundMgr at 0x0040B310 (vtable 0x3AD174, classes.md).
// Its engine-level update (0x1CA530) lives in the audio engine core (0x1C9600-0x1CE1F0); the
// per-frame service wrapper below brackets it with the RenderWare-audio-side frame calls
// 0x1F5810/0x1F5840 (cdecl, outside LTCG).
#ifndef AUDIO_SOUNDMGR_H
#define AUDIO_SOUNDMGR_H

#include "core/inobject.h"
#include "audio/soundparams.h"
#include "cg1/audiostream.h"           // CAudioStreamPool (m_streams)
#include "audio/musicplayer.h"
#include "audio/vehicleaudiomgr.h"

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
#define g_audioTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200 (also the pad activity timestamp, pilot-render)
#define g_audio4D53AC IN_OBJECT(g_game, 0x2e20c, int *)  // 0x004D53AC
extern float g_audio4A1EF0;             // 0x004A1EF0
extern float g_sfxGainCScale;           // 0x003EC424 (0.3)
#define g_timeStep IN_OBJECT(g_game, 0x705c, float *)  // 0x004AE1FC

// ---- p21_aud additions (names are placeholders) ----
struct CGameOptions;                    // input/options.h
struct CFileDevice;                     // core/loadqueue.h
struct CEngineDsp;                      // camera/enginedsp.h

// RW-audio-side listener calls (cdecl, outside LTCG; CSoundMgr::Init, 0x135040).
extern "C" int  AudioCreateListener(int a, int b, int c, int d);    // 0x001F7150 (returns the listener handle)
extern "C" void AudioListenerPrepareA(int handle);                  // 0x001F77C0
extern "C" void AudioListenerPrepareB(int handle);                  // 0x001F7810

// Engine set-up block built on the stack by CSoundMgr::Init and handed to InitEngine (0x1CA350).
struct SSoundConfig                     // 0x4C bytes
{
    int          m_00;                  // +0x00 11
    const void  *m_04;                  // +0x04 table 0x3EBFE0
    int          m_08;                  // +0x08 2
    int          m_0c;                  // +0x0C 4
    int          m_10;                  // +0x10 2
    int          m_14;                  // +0x14 value of the lock at 0x3FA69C (0 if not acquired)
    int          m_18;                  // +0x18 that lock's third word (0x3FA6A4)
    CFileDevice *m_1c;                  // +0x1C g_fileDevice
    int          m_20, m_24;            // +0x20 (not written)
    const void  *m_28;                  // +0x28 table 0x47A064
    int          m_2c;                  // +0x2C 2
    int          m_30, m_34, m_38, m_3c, m_40, m_44;   // +0x30 0x13 .. 0x18
    bool         m_surround;            // +0x48
};

extern const char *g_sfxBankPath;       // 0x003EBFC8 ("sound\generic.awd")
extern const char *g_sfxVolumeCfg;      // 0x003EBFD4 ("../export/ValueDB/Sound/Voice.cfg")
extern const char *g_sfxVolumeGroup;    // 0x003EBFD8 ("Sound/Voice")
extern int g_soundEngineTable[];        // 0x003EBFE0
extern int g_soundEngineTable2[];       // 0x0047A064

// Engine-core sub-objects of the manager (audio engine core, 0x1C9600-0x1CE1F0; placeholders).
// CSoundMgr+0x8 is the stream pool (cg1/audiostream.h, src/cg1/audio/audiostream.cpp): StopAll
// 0x001CE1F0 (this=EBX). The name CSoundStreams is kept for the manager's view.
typedef CAudioStreamPool CSoundStreams;

struct CStreamVoice;                    // audio/trackaudio.h

struct CVoicePool                       // CSoundMgr+0x2DC4
{
    void StopAll();                     // 0x001CC0C0 (this=EAX)
    void Release(CStreamVoice *voice);  // 0x001CC010 (this=EAX, voice on the stack, ret 4)
    void Init(int count, void *effects, int unitScale);   // 0x001CBE00 (count=EAX, this on the stack, ret 0xC; p102)
    char m_pad[0x2DFC - 0x2DC4];
};

// The music player sits inside the manager at +0x62D8 (g_musicPlayer, 0x004115E8;
// audio/musicplayer.h). m_music below stays a byte range: CMusicPlayer's known fields run to
// +0x5F8, past the manager fields that follow m_music, so the two layouts disagree somewhere.

// The cg1 engine base of CSoundMgr (esc56): its own slots 0-2 are 0x1CA680 (pause), 0x1CA710 (resume) and
// 0x1CA780 (CSoundMgr's slot 2, not overridden). CSoundMgr overrides 0 and 1 and calls these qualified; the
// base is never instantiated, so its vtable is discarded and neither address appears in the XBE. Being
// virtual, they keep thiscall (R1: this=ECX, as in the game). A view: CSoundMgr does not derive from it.
class CAudioMgrBase
{
public:
    virtual void Pause();               // 0x001CA680
    virtual void Resume();              // 0x001CA710
};

class CSoundMgr
{
public:
    // vtable 0x003AD174 (I18: five slots, no arguments).
    virtual void Slot0();               // 0x001356E0: pauses the voices and the music stream
    virtual void Slot1();               // 0x00135710: resumes them
    virtual bool Slot2();               // 0x001CA780 (returns the byte at +0x2E05)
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
                     (float)g_audio4D53AC * g_timeStep);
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

    // p21_aud (0x135040-0x135350, src/audio/soundmgr.cpp).
    void Init();                        // 0x00135040 (this=EDI): opens the engine, one listener, registers "Master Sfx Volume"
    bool Start();                       // 0x00135240 (this=EAX): takes the locks, loads the generic bank, stops everything
    void ApplyOptions(const CGameOptions *options);     // 0x00135350 (this=EAX, options=EBX): volumes, mono flag, soundtrack flags
    bool OpenEngine(int a, int b, int c, int d);        // 0x001CA4A0 (this=EDI, four stack arguments, ret 0x10)
    void InitEngine(const SSoundConfig *config);        // 0x001CA350 (this=ESI, ret 4)

    bool Shutdown();                    // 0x00135500 (this=EAX)
    void SetSfxVolume(float volume);    // 0x00135740 (this=ESI, ret 4)
    bool IsIdle();                      // 0x001CA5A0 (this=ESI)
    void PauseVoices() { ((CAudioMgrBase *)this)->CAudioMgrBase::Pause(); }     // 0x001CA680 (esc56)
    void ResumeVoices() { ((CAudioMgrBase *)this)->CAudioMgrBase::Resume(); }   // 0x001CA710 (esc56)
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
    char          m_pad2E05[0x2E10 - 0x2E05];
    CVehicleAudioMgr m_vehicleAudio;    // +0x2E10 (0x0040E120): constructed out of line (0x134F80, start-up entry 0x2BB180), the rest by LTCG
    char          m_pad3F58[0x4794 - 0x3F58];
    float         m_sfxGain;            // +0x4794
    float         m_sfxGainB;           // +0x4798 0.85 x
    float         m_sfxGainC;           // +0x479C g_sfxGainCScale x
    char          m_pad47A0[0x62D8 - 0x47A0];
    char          m_music[0x6370 - 0x62D8]; // +0x62D8 CMusicPlayer (0x004115E8)
    void         *m_musicStream;        // +0x6370 its CMusicStream::m_stream (IDirectSoundStream)
    char          m_pad6374[0x63A4 - 0x6374];
    unsigned long m_musicFlags;         // +0x63A4 its CMusicStream::m_flags (0x10: stopped)
    char          m_pad63A8[0x68D4 - 0x63A8];
    int           m_musicMode;          // +0x68D4 (0x00411BE4) 1/2/3 set by the event page screens, 4 by the car screens (was g_fe_411BE4)
    char          m_pad68D8[0x6905 - 0x68D8];
    char          m_6905;               // +0x6905 (0x00411C15) cleared when m_musicMode changes (was g_fe_411C15)
    char          m_pad6906[0x6B38 - 0x6906];
    void         *m_engineBank;         // +0x6B38 bank of the engine wheel sounds (UpdateEngine 0x136610)
    char          m_pad6B3C[0x6B50 - 0x6B3C];
    void         *m_bank;               // +0x6B50 the loaded generic bank (0x1C9C80)
    int           m_6b54;               // +0x6B54
    int           m_6b58;               // +0x6B58
    int           m_6b5c;               // +0x6B5C
    int           m_6b60;               // +0x6B60
    unsigned char m_sfxVolume;          // +0x6B64 (0..255)
    bool          m_6b65;               // +0x6B65
    char          m_pad6b66[0x6B70 - 0x6B66];   // dp1: the next object stands at 0x411E80; no code reads the last 8 bytes
};
extern CSoundMgr g_soundMgr;           // 0x0040B310

#endif

// The sound manager, g_soundMgr at 0x0040B310 (vtable 0x3AD174): everything that makes a sound is a part of it. The audio
// engine it runs is src/cg1/audio/ (0x1C9600-0x1CE1F0), on top of RenderWare Audio.
#ifndef AUDIO_SOUNDMGR_H
#define AUDIO_SOUNDMGR_H

#include "core/inobject.h"
#include "audio/soundparams.h"
#include "cg1/audiostream.h"           // CAudioStreamPool (m_streams)
#include "cg1/spheretree.h"            // CPool
#include "audio/musicplayer.h"
#include "audio/vehicleaudiomgr.h"

extern "C" void AudioBeginFrame();      // 0x001F5810 (RW audio side; sets 0x41B41C)
extern "C" void AudioEndFrame();        // 0x001F5840 (clears 0x41B41C, counts frames in 0x41B418)

// RenderWare Audio's DSP set-up (0x1F5990, 0x1F5880, 0x20B3D0, 0x209FF0; cdecl).
struct CDspImageDesc;
extern "C" int   AudioOpenDevice(int a, int b);                         // 0x001F5990
extern "C" void  AudioDeviceReset();                                    // 0x001F5880
extern "C" void  AudioMixerReset();                                     // 0x0020B3D0
extern "C" void *AudioLoadDspImage(int a, const CDspImageDesc *desc, int b, int c, int d); // 0x00209FF0
extern "C" int   _rwaOpenResult;        // 0x003C1068 (src/renderware/audio/core/rwacore.c)

extern float g_sfxVolumeScale;          // 0x003EBFCC
extern float g_soundPitchScale;             // 0x003EBFD0
#define g_audioTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200 (also the pad activity timestamp)
#define g_lastStepFrames IN_OBJECT(g_game, 0x2e20c, int *)  // 0x004D53AC
extern float g_engineVolumeScale;             // 0x004A1EF0
extern float g_sfxGainCScale;           // 0x003EC424 (0.3)
#define g_timeStep IN_OBJECT(g_game, 0x705c, float *)  // 0x004AE1FC

struct CGameOptions;                    // input/options.h
struct CFileDevice;                     // core/loadqueue.h
struct CEngineDsp;                      // camera/enginedsp.h

// RenderWare Audio's listener calls (cdecl; CSoundMgr::Init, 0x135040).
extern "C" int  AudioCreateListener(int a, int b, int c, int d);    // 0x001F7150 (returns the listener handle)
extern "C" void AudioListenerPrepareA(int handle);                  // 0x001F77C0
extern "C" void AudioListenerPrepareB(int handle);                  // 0x001F7810

// Engine set-up block built on the stack by CSoundMgr::Init and handed to InitEngine (0x1CA350).
struct SSoundConfig                     // 0x4C bytes
{
    int          m_numBankSlots;                  // +0x00 11
    const void  *m_bankSlotSizes;                  // +0x04 g_soundEngineTable: a row {address, size, taken} for each slot
    int          m_numStreamVoices;                  // +0x08 2, the voices of the CVoicePool
    int          m_streamPieces;                  // +0x0C 4, the parts of a voice's memory
    int          m_numStreams;                  // +0x10 2
    int          m_streamMemory;                  // +0x14 value of the lock at 0x3FA69C (0 if not acquired)
    int          m_streamMemorySize;                  // +0x18 that lock's third word (0x3FA6A4)
    CFileDevice *m_fileDevice;                  // +0x1C g_fileDevice
    int          m_effects, m_listeners;            // +0x20 (not written)
    const void  *m_soundObject;                  // +0x28 table 0x47A064
    int          m_mode;                  // +0x2C 2
    int          m_mix10, m_mix14, m_mix18, m_mix1c, m_mix20, m_mix24;   // +0x30 0x13 .. 0x18, mix bins of DirectSound
    bool         m_surround;            // +0x48
};

extern const char *g_sfxBankPath;       // 0x003EBFC8 ("sound\generic.awd")
extern const char *g_sfxVolumeCfg;      // 0x003EBFD4 ("../export/ValueDB/Sound/Voice.cfg")
extern const char *g_sfxVolumeGroup;    // 0x003EBFD8 ("Sound/Voice")
extern int g_soundEngineTable[];        // 0x003EBFE0
extern int g_soundFilterOutputs[];       // 0x0047A064

// The engine's parts of the manager.
// CSoundMgr+0x8 is the stream pool (cg1/audiostream.h, src/cg1/audio/audiostream.cpp): StopAll
// 0x001CE1F0 (this=EBX). The name CSoundStreams is kept for the manager's view.
typedef CAudioStreamPool CSoundStreams;

struct CStreamVoice;                    // audio/trackaudio.h

struct CSlotEntry;                      // cg1/audioengine.h

// The voices that play streams, CSoundMgr+0x2DC4: the free ones, those that play, and the audio memory cut into slots, one for
// each voice. One voice may also take all slots at once, for a long recording.
struct CVoicePool
{
    void StopAll();                     // 0x001CC0C0 (this=EAX)
    void Release(CStreamVoice *voice);  // 0x001CC010 (this=EAX, voice on the stack, ret 4)
    void Init(int count, void *effects, int unitScale);   // 0x001CBE00 (count=EAX, this on the stack, ret 0xC)

    CPool       m_nodes;                // +0x00 the voices, each a CStreamVoice behind an SPoolNode
    CPool      *m_pool;                 // +0x14 = &m_nodes
    SPoolNode  *m_active;               // +0x18 the voices in use
    int         m_count;                // +0x1C
    int         m_slotSize;             // +0x20 set by CSlotTable::Layout
    CSlotEntry *m_slots;                // +0x24
    int         m_base;          // +0x28 the start of the memory: the place of a voice that has all slots
    void       *m_memory;               // +0x2C of the nodes
    int         m_soleVoice;            // +0x30 the voice that has all slots, or 0
    char        m_pad34[4];
};
typedef char CheckSize_CVoicePool[sizeof(CVoicePool) == 0x38 ? 1 : -1];

// CSoundMgr names some members of the objects inside it once more. The music player (CMusicPlayer, audio/musicplayer.h;
// g_musicPlayer, 0x004115E8) begins at +0x62D8: m_music is only its start, and m_musicStream, m_musicFlags, m_djMenuMode
// (its +0x5FC) and m_djDone (its +0x62D) are its members too. The race's audio (CAudioGame, audio/audiogame.h) begins at
// +0x2E10 with m_vehicleAudio: m_engineBank is its m_trackBank, and m_quiet its m_quiet.

// The engine's base class of CSoundMgr: its slots 0-2 are 0x1CA680 (pause), 0x1CA710 (resume) and 0x1CA780 (CSoundMgr's
// slot 2, not overridden). CSoundMgr overrides 0 and 1 and calls these qualified. They must stay virtual. CSoundMgr is
// not declared as derived from it here, although it is in the game.
class CAudioMgrBase
{
public:
    virtual void Pause();               // 0x001CA680
    virtual void Resume();              // 0x001CA710
};

// The sound manager. Packed to 4: m_vehicleAudio holds 64-bit ids, and the compiler would leave 4 bytes free behind the vtable
// pointer. In the game that pointer belongs to the base class, which avoids this.
#pragma pack(push, 4)
class CSoundMgr
{
public:
    // vtable 0x003AD174.
    virtual void PauseAll();               // 0x001356E0: pauses the voices and the music stream
    virtual void UnpauseAll();               // 0x00135710: resumes them
    virtual bool IsPaused();               // 0x001CA780 (returns the byte at +0x2E05)
    virtual void LoadEffects();         // 0x0014A4E0: loads Sound/DSP/B3XboxFx.bin (b3xboxfx.cpp)
    virtual void DisableEffects();      // 0x0014A6A0: m_effectsOn = false

    // 0x001CA530: this in EAX, four stack arguments, ret 0x10. Updates the listeners, the active
    // voices and streams, then the player at +0x534.
    void UpdateEngine(float sfxVolume, float b, float time, float d);

    // Runs the audio engine once; called every frame. Must stay inline: the game expands it at 0x16E40, 0x170B0, 0x71000
    // (twice) and 0x135500 (twice) and calls a copy at 0x001354A0 (this in ESI) elsewhere.
    void Service()
    {
        AudioBeginFrame();
        float volume = m_sfxVolume * (1.0f / 255.0f);
        UpdateEngine(volume * g_sfxVolumeScale, g_soundPitchScale, g_audioTime,
                     (float)g_lastStepFrames * g_timeStep);
        AudioEndFrame();
    }

    // Stops all sound. Must stay inline: expanded at 0x135500 and 0x135240, with a copy at 0x001356A0 (this in ESI).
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

    // src/audio/soundmgr.cpp
    void Init();                        // 0x00135040 (this=EDI): opens the engine, one listener, registers "Master Sfx Volume"
    bool Start();                       // 0x00135240 (this=EAX): takes the locks, loads the generic bank, stops everything
    void ApplyOptions(const CGameOptions *options);     // 0x00135350 (this=EAX, options=EBX): volumes, mono flag, soundtrack flags
    bool OpenEngine(int a, int b, int c, int d);        // 0x001CA4A0 (this=EDI, four stack arguments, ret 0x10)
    void InitEngine(const SSoundConfig *config);        // 0x001CA350 (this=ESI, ret 4)

    bool Shutdown();                    // 0x00135500 (this=EAX)
    void SetSfxVolume(float volume);    // 0x00135740 (this=ESI, ret 4)
    bool ReleaseSlots();                      // 0x001CA5A0 (this=ESI)
    void PauseVoices() { ((CAudioMgrBase *)this)->CAudioMgrBase::Pause(); }     // 0x001CA680
    void ResumeVoices() { ((CAudioMgrBase *)this)->CAudioMgrBase::Resume(); }   // 0x001CA710
    void ReleaseEngine();                 // 0x001CA620 (this on the stack, ret 4): releases listeners, voices and streams

    bool          m_surround;           // +0x0004 (XGetAudioFlags reported Dolby surround)
    char          m_pad0005[3];
    CSoundStreams m_streams;            // +0x0008
    CSoundBankList m_banks;             // +0x04E4 (0x0040B7F4)
    CListenerSet  m_listeners;          // +0x0520 (0x0040B830)
    CSoundPlayer  m_player;             // +0x0534 (0x0040B844)
    CVoicePool    m_voicePool;          // +0x2DC4
    void         *m_effects;            // +0x2DFC DSP effect image from 0x209FF0
    int           m_openState;               // +0x2E00 (0x17 after loading, 0x18 after Shutdown)
    bool          m_effectsOn;          // +0x2E04
    char          m_pad2E05[0x2E10 - 0x2E05];
    CVehicleAudioMgr m_vehicleAudio;    // +0x2E10 (0x0040E120): constructed by 0x134F80 in start-up code (0x2BB180)
    char          m_pad3F58[0x4794 - 0x3F58];
    float         m_sfxGain;            // +0x4794
    float         m_sfxGainB;           // +0x4798 0.85 x
    float         m_sfxGainC;           // +0x479C g_sfxGainCScale x
    char          m_pad47A0[0x62D8 - 0x47A0];
    char          m_music[0x6370 - 0x62D8]; // +0x62D8 CMusicPlayer (0x004115E8)
    void         *m_musicStream;        // +0x6370 its CMusicStream::m_stream (IDirectSoundStream)
    char          m_pad6374[0x63A4 - 0x6374];
    unsigned long m_musicFlags;         // +0x63A4 its CMusicStream::m_flags (0x10 = MUSICF_HELD: the music player has paused it)
    char          m_pad63A8[0x68D4 - 0x63A8];
    int           m_djMenuMode;          // +0x68D4 (0x00411BE4) 1/2/3 set by the event page screens, 4 by the car screens
    char          m_pad68D8[0x6905 - 0x68D8];
    char          m_djDone;               // +0x6905 (0x00411C15) cleared when m_djMenuMode changes
    char          m_pad6906[0x6B38 - 0x6906];
    void         *m_engineBank;         // +0x6B38 bank of the engine wheel sounds (UpdateEngine 0x136610)
    char          m_pad6B3C[0x6B4D - 0x6B3C];
    char          m_quiet;               // +0x6B4D 1 while the pause menu is open over an online race that goes on
    char          m_pad6B4E[0x6B50 - 0x6B4E];
    void         *m_bank;               // +0x6B50 the loaded generic bank (0x1C9C80)
    int           m_bankMemory;               // +0x6B54
    int           m_voiceMemory;               // +0x6B58
    int           m_6b5c;               // +0x6B5C written, never read
    int           m_6b60;               // +0x6B60 written, never read
    unsigned char m_sfxVolume;          // +0x6B64 (0..255)
    bool          m_6b65;               // +0x6B65 written, never read
    char          m_pad6b66[0x6B70 - 0x6B66];   // the next object stands at 0x411E80; no code reads the last 8 bytes
};
#pragma pack(pop)
typedef char CheckSize_CSoundMgr[sizeof(CSoundMgr) == 0x6B70 ? 1 : -1];
extern CSoundMgr g_soundMgr;           // 0x0040B310

#endif

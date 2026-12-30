// The game's side of the sound system, at 0x0040E120 = CSoundMgr+0x2E10: the sounds of cars, traffic and the world, the sound
// effects and the music. Set up by 0x0013E980 (src/audio/audiogame.cpp), which CSoundMgr's set-up (0x135040) calls.
//
// It begins with audio/vehicleaudiomgr.h's g_vehicleAudioMgr (whose CVehicleAudioSet is 8 bytes too long: the sound-bank
// container below starts at +0xC68) and holds g_sfx (+0x3440) and g_musicPlayer (+0x34C8).
#ifndef AUDIO_AUDIOGAME_H
#define AUDIO_AUDIOGAME_H

#include "audio/sfxplayer.h"
#include "audio/musicplayer.h"
#include "camera/enginedsp.h"

struct CVehicleAudioSet;                // audio/vehicleaudiomgr.h

// The recorded engine sounds of the racers' cars, six sets in all: a car takes one when its sound is set up and keeps it until
// that is stopped, near or far.
// +0xC68: the wave-dictionary bank (+0x08, 0xC8 bytes) and five CVehicleSoundSlots (+0xD0,
// stride 0xD0). 0x0014A490 initialises them (this=EAX).
struct CVehicleSoundBanks
{
    void Init();                        // 0x0014A490 (this=EAX)
    char m_pad[0x1150 - 0xC68];
};

// CAudioGame's two parts at these offsets under names of their own: 0x1150 is the sounds of the world, CTrackAudio of
// audio/trackaudio.h (0x0040F270); 0x1A90 the traffic and ambient sounds, CAmbientSlots of audio/trafficaudio.h.
struct CTrackAudioPlace
{
    void Init();                        // 0x0014B3D0 (this=ESI)
    void Release();                     // 0x0014CEC0 (this=EAX)
    void LoadTuningDefaults();                 // 0x0014A710 (this=EAX; called by Init)
    bool Prepare();                 // 0x0014B600 (this on the stack, ret 4; called by CAudioGame::PrepareStep)
    char m_pad[0x1A90 - 0x1150];
};
// The sounds of traffic, of wrecks that slide and of the surroundings: CAmbientSlots, of which only the size matters here.
struct CAmbientSlotsPlace
{
    void Init();                        // 0x001434E0 (this=EAX; registers Sound/*.cfg values)
    void Update();                 // 0x00145F60 (this on the stack, ret 4; called by CVehicleAudioMgr::UpdateGameAudio)
    char m_pad[0x3440 - 0x1A90];
};

// CAudioGame::m_prepareStage, the steps of PrepareStep between LOADSTEP_BEGIN (the music player) and LOADSTEP_READY.
enum EAudioPrepareStep
{
    AUDIOPREP_STREAMS      = 2,         // lets go of the ident and the crash streams
    AUDIOPREP_EFFECTS      = 3,         // the banks of the effects
    AUDIOPREP_BANKS        = 4,         // the track's and the game mode's bank
    AUDIOPREP_STOP_VOICES  = 5,         // and sets the number of listeners
    AUDIOPREP_NOTHING_1    = 6,
    AUDIOPREP_NOTHING_2    = 7,
    AUDIOPREP_PROXIMITY    = 8,         // clears the times of the proximity sounds
    AUDIOPREP_WORLD        = 9,         // trackaudio.cpp
    AUDIOPREP_TRAFFIC      = 10,        // trafficaudio.cpp
    AUDIOPREP_FINISH       = 11
};

// CAudioGame::m_groupMask: what goes on in the race. g_streamGroupDefs has the volumes of the groups for each bit.
enum EAudioScene
{
    AUDIOSCENE_ALWAYS       = 0x001,
    AUDIOSCENE_BOOST        = 0x002,    // a local player boosts
    AUDIOSCENE_ONCOMING     = 0x004,    // .. drives in the oncoming lanes
    AUDIOSCENE_CRASHED      = 0x008,    // .. has crashed
    AUDIOSCENE_SLOW_MOTION  = 0x010,
    AUDIOSCENE_DRIFT        = 0x020,    // a local player drifts
    AUDIOSCENE_AIR          = 0x040,    // .. is in the air
    AUDIOSCENE_RIVAL_NEAR   = 0x080,    // an AI racer is within 10
    AUDIOSCENE_TRAFFIC      = 0x100,    // a sound of the traffic is heard
    AUDIOSCENE_ENGINES_DUCK = 0x200,    // a message, a slam or an explosion has just made the engines quieter
    AUDIOSCENE_DJ           = 0x400,    // the DJ's stream plays
    AUDIOSCENE_QUIET        = 0x800     // the race waits
};

// Everything that is heard in a race apart from RenderWare's own part. There is one, inside g_soundMgr; it lives as long as the
// game, and only its banks change with the track and the event.
struct CAudioGame
{
    unsigned int       m_groupMask;     // +0x00 what goes on in the race, EAudioScene: sets the volumes of the stream groups (0x13F610)
    int                m_prepareStage;  // +0x04 ELoadStep, EAudioPrepareStep
    int                m_numListeners;            // +0x08 (1 after Init)
    float              m_duckTime;      // +0x0C until this time the engines are quieter (0x0040E12C, g_engineDuckTime)
    char               m_vehicles[0xC68 - 0x10];   // +0x10 CVehicleAudioSet (Init 0x137F50, this=EDI)
    CVehicleSoundBanks m_banks;         // +0xC68
    CTrackAudioPlace     m_trackAudio;          // +0x1150
    CAmbientSlotsPlace     m_ambientAudio;          // +0x1A90
    CSfxPlayer         m_sfx;           // +0x3440 (g_sfx, 0x00411560)
    float              m_lastProximityTime;          // +0x34C0
    float              m_nextProximityTime;          // +0x34C4
    CMusicPlayer       m_music;         // +0x34C8 (g_musicPlayer, 0x004115E8)
    char               m_pad3AC4[0x3B00 - 0x34C8 - sizeof(CMusicPlayer)];
    CEngineDsp         m_engineDsp;     // +0x3B00 (g_engineDsp, 0x00411C20)
    char               m_pad3CA8[0x3D28 - 0x3CA8];
    void              *m_trackBank;     // +0x3D28 the sounds of the track
    void              *m_gameBank;      // +0x3D2C the sounds of the game mode
    float              m_takeTime;      // +0x3D30 seconds left of the "take" loop
    CVoice            *m_takeVoice;     // +0x3D34 and its voice
    int                m_3D38;          // +0x3D38 only cleared
    unsigned char      m_fadeInStep;    // +0x3D3C the effects come in over ten frames; 11 = done
    bool               m_quiet;         // +0x3D3D 1 while the pause menu is open over an online race that goes on: AUDIOSCENE_QUIET

    CVehicleAudioSet *Vehicles() { return (CVehicleAudioSet *)m_vehicles; }

    void Init();                        // 0x0013E980 (this=EBX)
    void Release();                     // 0x0013F1D0 (this=ESI)
    void StartTakeLoop();               // 0x0013F2C0 (this=EDI): starts the looped "take" cue, handle at +0x3D34
    void UpdateTakeLoop();              // 0x0013F3F0 (this=EDI): fades the take loop and lowers the pitch of all else, stops it at 0
    bool PrepareStep();                 // 0x0013EA20 (this on the stack, ret 4): the staged audio prepare step (CB3World::Prepare)
};

// Set to 0 by CAudioGame::Init when still -1 and never read: probably numbers for a developers' performance display
// (app/mathcopies.cpp).
extern int g_musicMonitorId;               // 0x003EC970
extern int g_audioGameMonitorId;               // 0x003EC24C
extern float g_takeFadeSeconds;             // 0x003EC22C (.data float, 2.0; take-loop fade length)

#endif

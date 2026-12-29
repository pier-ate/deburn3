// The point in the world from which a local player hears it (vtable 0x3AD188, src/audio/listener.cpp). Two static
// instances at 0x00411E80 and 0x00411E9C (CAudioGame+0x3D60/+0x3D7C, audio/audiogame.h). Also the volumes of the groups of
// streams.
#ifndef AUDIO_LISTENER_H
#define AUDIO_LISTENER_H

#include "audio/soundparams.h"          // CVec3f
#include "audio/soundmgr.h"

class CB3PlayerCameraManager;                      // race/playerflow.h

// RenderWare Audio's listener of the sound hardware (RwaPhysListener, renderware/audio/rwalistener.h), one for all players.
struct CSoundListener
{
    char          pad00[0x68];
    float         m_dopplerFactor;               // +0x68 how much a speed changes the pitch; 0 in a crash event, else 1
    char          pad6C[4];
    unsigned int  m_flags70;            // +0x70 what changed; bit 5: m_dopplerFactor

    void SetDopplerFactor(float factor)
    {
        m_dopplerFactor = factor;
        m_flags70 |= 0x20;
    }
};

// The sound manager's one, 0x0040B840 (g_soundMgr+0x530).
inline CSoundListener *CurrentListener()
{
    return g_soundMgr.m_listeners.m_physListener;
}

// Moves the engine's listener with the player's car, or with his camera. The same object as cg1/audioengine.h's CListenerRef.
class CB3SoundListener
{
public:
    virtual void Update();              // slot 0, 0x0013FB30
    virtual bool Reset(int player);     // slot 1, 0x0013FA60

    float           m_lastTime;               // +0x04 time of the last update
    CListenerData  *m_listener;         // +0x08
    bool            m_followsCamera;               // +0x0C it is at the camera (intro, crash, replay, outro), not behind the car
    CB3PlayerCameraManager    *m_flow;             // +0x10 &g_playerFlows[player] (only when a track is chosen)
    int             m_slot;             // +0x14 the player's racer slot
    float           m_outroRise;               // +0x18 how far the listener has risen in the outro of a Road Rage, metres
};

extern CB3SoundListener g_listenerCtl[2];       // 0x00411E80, 0x00411E9C


// How loud and how high one of the 15 groups of recordings (engines, music, speech ..) is to be in one of the 12 scenes
// (EAudioScene, audio/audiogame.h). Of the scenes that are on, SelectStreamGroupLevels takes for each group the loudest of those
// marked `exclusive`, else the quietest.
struct SStreamGroupDef                       // 12 bytes, g_streamGroupDefs[scene * 15 + group] (0x004191B0)
{
    float         frequencyScale;                     // +0x00 of the pitch; 1 everywhere
    float         volume;                    // +0x04
    unsigned char exclusive;                 // +0x08 (must not be followed by named padding: the start-up function 0x2BC0F0 leaves the three bytes alone)
};
// The volumes chosen for one group of recordings.
struct SStreamGroupOut { float frequencyScale, volume; };
// The game's side of the sound (CAudioGame, audio/audiogame.h) as the choice of the volumes sees it: what goes on in the race
// (m_mask, a bit each) decides how loud each group of recordings is.
struct SStreamGroupSet
{
    unsigned int    m_mask;                  // +0x0000
    char            pad04[0x3CB0 - 4];
    SStreamGroupOut m_out[15];               // +0x3CB0
};
// The same group on the side of the player of the recordings: the pitch and volume it had when its fade began, and the chosen ones
// that it goes to. `frequencyScale` is the pitch here and above.
struct SStreamGroupSlot                      // 0x14 bytes, 0x0040DE88 (g_soundMgr.m_player + 0x2644)
{
    float            frequencyScale, volume;          // +0x00 copied from g_streamGroupLevels[group]
    SStreamGroupOut *out;                    // +0x08
    float            duration, time;         // +0x0C how long the way there takes, +0x10 what is left of it; both start at 0.1
};
extern SStreamGroupDef g_streamGroupDefs[];  // 0x004191B0
void SelectStreamGroupLevels(SStreamGroupSet *set);   // 0x0013F840 (set=EAX)
struct CAudioGame;
void __stdcall UpdateStreamGroupMask(CAudioGame *audio);   // 0x0013F610 (audio on the stack, ret 4): rebuilds the group mask (first dword), then SelectStreamGroupLevels

#endif

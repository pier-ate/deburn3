// The point in the world from which a local player hears it (vtable 0x3AD188, src/audio/sfxplayer.cpp). Two static
// instances at 0x00411E80 and 0x00411E9C (CAudioGame+0x3D60/+0x3D7C, audio/audiogame.h). Also the volumes of the groups of
// streams.
#ifndef AUDIO_LISTENER_H
#define AUDIO_LISTENER_H

#include "audio/soundparams.h"          // CVec3f
#include "audio/soundmgr.h"

class CB3PlayerCameraManager;                      // race/playerflow.h

// The audio engine's listener.
struct CSoundListener
{
    char          pad00[0x3C];
    CVec3f        m_velocity;           // +0x3C
    char          pad48[0x68 - 0x48];
    float         m_gain;                 // +0x68 1 in a race, 0 during replays
    unsigned int  m_flags6c;            // +0x6C bit 1: velocity changed
    unsigned int  m_flags70;            // +0x70 bit 5: m_gain changed

    void SetLevel(float level)
    {
        m_gain = level;
        m_flags70 |= 0x20;
    }
};

// The sound manager's current listener, 0x0040B840 (g_soundMgr+0x530, inside m_banks' bytes).
inline CSoundListener *CurrentListener()
{
    return *(CSoundListener **)&g_soundMgr.m_banks.m_pad[0x4C];
}

// Moves the engine's listener with the player's camera.
class CB3SoundListener
{
public:
    virtual void Update();              // slot 0, 0x0013FB30
    virtual bool Reset(int player);     // slot 1, 0x0013FA60

    float           m_04;               // +0x04
    CSoundListener *m_listener;         // +0x08
    bool            m_0c;               // +0x0C
    CB3PlayerCameraManager    *m_flow;             // +0x10 &g_playerFlows[player] (network races only)
    int             m_slot;             // +0x14 the player's racer slot
    float           m_18;               // +0x18
};

extern CB3SoundListener g_listenerCtl[2];       // 0x00411E80, 0x00411E9C


// Stream-group level selection (0x0013F840, this=EAX, called from 0x13F610 with the pointer on its
// stack): the first dword is the bit mask of active tracks (12 bits); the 15 group outputs sit at +0x3CB0.
struct SStreamGroupDef                       // 12 bytes, g_streamGroupDefs[track * 15 + group] (0x004191B0)
{
    float         level;                     // +0x00
    float         volume;                    // +0x04
    unsigned char exclusive;                 // +0x08 (must not be followed by named padding: the start-up function 0x2BC0F0 leaves the three bytes alone)
};
struct SStreamGroupOut { float level, volume; };
struct SStreamGroupSet
{
    unsigned int    m_mask;                  // +0x0000
    char            pad04[0x3CB0 - 4];
    SStreamGroupOut m_out[15];               // +0x3CB0
};
struct SStreamGroupSlot                      // 0x14 bytes, 0x0040DE88 (g_soundMgr.m_player + 0x2644)
{
    float            level, volume;          // +0x00 copied from g_streamGroupLevels[group]
    SStreamGroupOut *out;                    // +0x08
    float            m_0c, m_10;             // +0x0C/+0x10 reset to 0.1
};
extern SStreamGroupDef g_streamGroupDefs[];  // 0x004191B0
void SelectStreamGroupLevels(SStreamGroupSet *set);   // 0x0013F840 (set=EAX)
struct CAudioGame;
void __stdcall UpdateStreamGroupMask(CAudioGame *audio);   // 0x0013F610 (audio on the stack, ret 4): rebuilds the group mask (first dword), then SelectStreamGroupLevels

#endif

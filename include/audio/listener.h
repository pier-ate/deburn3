// Per-player 3D-audio listener control (vtable 0x3AD188, src/audio/C_vt_003AD188.cpp). Two static
// instances at 0x00411E80 and 0x00411E9C (CAudioGame+0x3D60/+0x3D7C, audio/audiogame.h), one per
// local player. Names are placeholders.
#ifndef AUDIO_LISTENER_H
#define AUDIO_LISTENER_H

#include "audio/soundparams.h"          // CVec3f
#include "audio/soundmgr.h"

class CPlayerFlow;                      // race/playerflow.h

// The engine-side listener the control drives (layout from 0x13FA60; placeholder).
struct CSoundListener
{
    char          pad00[0x3C];
    CVec3f        m_velocity;           // +0x3C
    char          pad48[0x68 - 0x48];
    float         m_68;                 // +0x68 1 in a race, 0 during replays
    unsigned int  m_flags6c;            // +0x6C bit 1: velocity changed
    unsigned int  m_flags70;            // +0x70 bit 5: m_68 changed

    void SetLevel(float level)
    {
        m_68 = level;
        m_flags70 |= 0x20;
    }
};

// The sound manager's current listener, 0x0040B840 (g_soundMgr+0x530, inside m_banks' bytes).
// TODO(header): a CSoundMgr field.
inline CSoundListener *CurrentListener()
{
    return *(CSoundListener **)&g_soundMgr.m_banks.m_pad[0x4C];
}

class C_vt_003AD188
{
public:
    virtual void Update();              // slot 0, 0x0013FB30
    virtual bool Reset(int player);     // slot 1, 0x0013FA60

    float           m_04;               // +0x04
    CSoundListener *m_listener;         // +0x08
    bool            m_0c;               // +0x0C
    CPlayerFlow    *m_flow;             // +0x10 &g_playerFlows[player] (network races only)
    int             m_slot;             // +0x14 the player's racer slot
    float           m_18;               // +0x18
};

extern C_vt_003AD188 g_listenerCtl[2];       // 0x00411E80, 0x00411E9C (p21_aud)

#endif

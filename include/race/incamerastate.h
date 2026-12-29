// A player's camera state while racing (vtable 0x3A9398, race/playerflow.h): the two views, looking back and the look at a car
// taken down. Only for src/race/incamerastate.cpp and src/game/gameobj.cpp, which constructs it: keep it out of widely included
// headers, as it has a vtable.
#pragma once
#include "cg1/statemachine.h"
#include "core/random.h"

// The normal state of a player's cameras. It only switches between them on messages; the cameras move by themselves.
class CB3PlayerCameraStateInGame : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);

    enum EPhase
    {
        PHASE_DRIVING   = 0,
        PHASE_SIGNATURE = 2                 // a signature takedown is shown
    };

    CRandom m_random;                       // +0x18 seeded by the INIT message, not read here
    float m_time;                           // +0x20 real time since the signature takedown was shown
    int   m_phase;                          // +0x24 EPhase
    int   m_numPictures;                           // +0x28 how many of its two pictures have been taken
    int   m_slot;                           // +0x2C slot of the car taken down (from the notify's b)
    bool  m_lookBack;                       // +0x30 CAMEVENT_LOOK_BACK came this frame; without it the next update ends the look back
};

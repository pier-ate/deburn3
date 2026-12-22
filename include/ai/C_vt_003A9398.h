// Private header of src/ai/C_vt_003A9398.cpp and its harness driver: the in-race flow state (vtable 0x3A9398).
// Keep it out of widely included headers (it has a vtable; RULES p534b).
#pragma once
#include "cg1/statemachine.h"
#include "core/random.h"

class C_vt_003A9398 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);

    CRandom m_random;                       // +0x18 seeded by the INIT message, not read here
    float m_time;                           // +0x20 time since the start view began (state 2)
    int   m_phase;                          // +0x24 2 = start view running
    int   m_step;                           // +0x28 0, 1 (flag set), 2 (chase camera entered)
    int   m_slot;                           // +0x2C chase camera slot (from the notify's b)
    bool  m_lookBack;                       // +0x30 notify 8 this frame
};

// What an AI driver is doing to another car (following, overtaking, attacking, flashing its lights): a state machine
// embedded at +0x170 in the driver's planner.
#ifndef AI_AIBEHAVIOUR_H
#define AI_AIBEHAVIOUR_H

#include "core/vec4.h"
#include "debug/entitymgr.h"            // g_worldTime

struct CRacer;

// The behaviour's owner as this code sees it: a racer, the same object as game/racers.h's CRacer.
struct CCarEntity;
struct CAIOwner
{
    char  m_pad0000[0x11EE];
    bool  m_boosting;                       // +0x11EE (racer+0x11EE; ai/aiarbitrator 0x16AF10)
    char  m_pad11EF[0x1650 - 0x11EF];
    int   m_target;                     // +0x1650 index into g_raceState.racers, -1 = none
    char  m_pad1654[0x18FD - 0x1654];
    bool  m_flash;                      // +0x18FD headlight flash this frame
    char  m_pad18FE[0x2440 - 0x18FE];
    CCarEntity *m_car;                  // +0x2440 (CAIDriver::m_car)
    char  m_pad2444[0x2450 - 0x2444];
    int   m_attackMode;                       // +0x2450
};
inline CAIOwner *AIOwner(CRacer *racer) { return (CAIOwner *)racer; }

// A run-until timer on the world clock.
struct CAITimer
{
    float m_end;                        // +0x00 (-1 = no end)
    float m_start;                      // +0x04

    // `dur` seconds from now, -1 = no end time
    __forceinline void Set(float dur)
    {
        m_start = g_worldTime;
        if (dur != -1.0f)
            m_end = dur + m_start;
        else
            m_end = -1.0f;
    }
};

// The behaviour: its state, its target and the pattern of the headlights.
struct __declspec(align(16)) CAIBehaviour
{
    int    m_state;                     // +0x00 (5 after Start)
    char   m_pad04[0x10 - 0x04];
    CVec4  m_aimPoint;                        // +0x10
    bool   m_aimAtTarget;                        // +0x20
    bool   m_attacking;                        // +0x21
    bool   m_matchSpeed;                        // +0x22
    bool   m_running;                        // +0x23 (1 after Reset)
    bool   m_hit;                        // +0x24
    char   m_pad25[0x28 - 0x25];
    float  m_28;                        // +0x28 (-1)
    union
    {
        CAITimer m_timer;               // +0x2C the current state's run-until timer
        struct
        {
            float m_endTime;            // +0x2C (-1 = none)
            float m_startTime;          // +0x30 (-1 = none)
        };
    };
    float  m_side;                        // +0x34
    float  m_sideGap;                        // +0x38
    float  m_aheadGap;                        // +0x3C
    bool   m_linedUp;                        // +0x40
    bool   m_canBlock;                        // +0x41
    bool   m_canMatchSpeed;                        // +0x42
    char   m_pad43[0x44 - 0x43];
    CAIOwner *m_owner;                  // +0x44
    CRacer *m_target;                   // +0x48
    float  m_flashTime;                 // +0x4C time left flashing; then the wait before the next
    float  m_flashStep;                 // +0x50 time to the next pattern bit
    unsigned m_flashPattern;            // +0x54 bit 0 = lights on, rotated every 0.05 s
    bool   m_flashing;                  // +0x58

    inline void Reset();
    bool Start(CAIOwner *owner);        // 0x169490 (ai/aibehaviourstart; this=ECX, owner=EAX, ret AL)
    void Update();                      // 0x169540 (ai/aibehaviour; this=EAX; the per-frame state machine)
    void UpdateGaps();                  // 0x16A7D0 (ai/aibehaviour; this=EAX)
    void StartFlash(int mode);          // 0x16A830 (ai_004; this=ESI, mode=EAX)
    void UpdateFlash();                 // 0x16A8C0 (ai_004; this=EAX)
    bool TryAttack();                   // 0x16A950 (ai_004; this=ESI, ret AL)
};

#endif

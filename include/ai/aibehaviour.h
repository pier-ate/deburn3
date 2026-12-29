// What an AI driver is doing to another car (attacking it, blocking it, sounding the horn): a state machine
// embedded at +0x170 in the driver's planner.
#ifndef AI_AIBEHAVIOUR_H
#define AI_AIBEHAVIOUR_H

#include "core/vec4.h"
#include "world/entitymgr.h"            // g_worldTime

struct CRacer;                          // game/racers.h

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

// CAIBehaviour::m_state: how far an attack has got.
enum EAttackState
{
    ATTACKSTATE_IDLE       = 0,         // looks for a target
    ATTACKSTATE_APPROACH   = 1,         // gets into position beside it
    ATTACKSTATE_WAIT       = 2,         // keeps the target and waits a second
    ATTACKSTATE_STEER_OUT  = 3,         // steers away from it to get room
    ATTACKSTATE_SLAM       = 4,         // slams into it
    ATTACKSTATE_COOL_DOWN  = 5,         // no attack for a while
    ATTACKSTATE_STEER_AWAY = 6,         // steers away after the hit
    ATTACKSTATE_BLOCK      = 7          // drives in front of it
};

// CAIBehaviour::StartHornSignal: how likely the driver sounds the horn. Any other value: always.
enum EHornChance
{
    HORNCHANCE_MOST = 0,                // nine times in ten; no caller
    HORNCHANCE_HALF = 1                 // half the time: both callers, in score/score.cpp
};

// The behaviour: its state, its target and the pattern of the horn (the m_horn.. members).
struct __declspec(align(16)) CAIBehaviour
{
    int    m_state;                     // +0x00 EAttackState
    char   m_pad04[0x10 - 0x04];
    CVec4  m_aimPoint;                        // +0x10
    bool   m_aimAtTarget;                        // +0x20
    bool   m_attacking;                        // +0x21
    bool   m_matchSpeed;                        // +0x22
    bool   m_mayHitThings;                        // +0x23 (1 after Reset) the car may crash into walls and traffic: while false
                                             // 0x105BD0 switches that off (m_collisionOff bits 0x18)
    bool   m_hit;                        // +0x24 this racer has slammed another; set for a player's racer only (0x1989A0,
                                             // src/score/score.cpp), so an AI driver never sees it
    char   m_pad25[0x28 - 0x25];
    float  m_28;                        // +0x28 (-1) no reader found
    union
    {
        CAITimer m_timer;               // +0x2C the current state's run-until timer
        struct
        {
            float m_endTime;            // +0x2C (-1 = none)
            float m_startTime;          // +0x30 (-1 = none)
        };
    };
    float  m_side;                        // +0x34 the sign says on which side of the target the owner is: > 0 on the left
    float  m_sideGap;                        // +0x38
    float  m_aheadGap;                        // +0x3C
    bool   m_linedUp;                        // +0x40
    bool   m_canBlock;                        // +0x41
    bool   m_canMatchSpeed;                        // +0x42
    char   m_pad43[0x44 - 0x43];
    CRacer *m_owner;                    // +0x44 the racer that behaves so
    CRacer *m_target;                   // +0x48
    float  m_hornTime;                 // +0x4C time left of the horn signal; then the wait before the next
    float  m_hornStep;                 // +0x50 time to the next pattern bit
    unsigned m_hornPattern;            // +0x54 bit 0 = CRaceProgress::hornOn, rotated every 0.05 s
    bool   m_hornSignal;                  // +0x58

    inline void Reset();
    bool Start(CRacer *owner);          // 0x169490 (ai/aibehaviourstart; this=ECX, owner=EAX, ret AL)
    void Update();                      // 0x169540 (ai/aibehaviour; this=EAX; the per-frame state machine)
    void UpdateGaps();                  // 0x16A7D0 (ai/aibehaviour; this=EAX)
    void StartHornSignal(int mode);          // 0x16A830 (this=ESI, mode=EAX: EHornChance)
    void UpdateHornSignal();                 // 0x16A8C0 (this=EAX)
    bool TryAttack();                   // 0x16A950 (this=ESI, ret AL)
};

#endif

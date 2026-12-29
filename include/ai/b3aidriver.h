// CB3AIDriver (the PS2 version's name): how fast an AI driver goes: its speed on the coming corner, catching up or waiting
// for the player, boost and drifting. The object lies at the planner's place in the car (CB3AICar+0x1A00, ai/b3aicar.h).
#ifndef AI_B3AIDRIVER_H
#define AI_B3AIDRIVER_H

#include "core/vec4.h"

struct CRacer;

// CB3AIDriver::m_difficultyType: what a hit by a player does to the driver's steering, for a while
// (CPlayerCar::GetRacingDrivingControls, vehicle/aicarphysics.cpp). The drivers' records in the event's file choose it.
enum EHitSteer
{
    HITSTEER_WRONG_WAY = 0,             // stays as it was for half the time, then full lock the wrong way
    HITSTEER_FROZEN    = 1,             // stays as it was
    HITSTEER_KEEPS     = 2              // the driver keeps control; in road rage always
};

// The one at the wheel of a computer driven car, one per CB3AICar. At the start of a race it works out a time table, when to
// pass each checkpoint in each lap at the earliest and the latest, and then drives faster or slower to stay between the two.
struct CB3AIDriver
{
    char    m_pad000[0x7A0];
    CRacer *m_racer;                    // +0x7A0 the car this driver steers
    char    m_pad7A4[0x7B0 - 0x7A4];
    CVec4   m_wantedDir;                      // +0x7B0 the direction to steer in, a copy of the planner's m_steerDir
    float   m_earliestTimes[8][8];      // +0x7C0 [checkpoint][lap] seconds from the checkpoint before (GenerateProfile)
    float   m_latestTimes[8][8];        // +0x8C0 the same for the slowest wanted
    float   m_steerAngle, m_desiredSpeed, m_steerTime, m_lastSteerAngle, m_roadTargetSpeed, m_yawRateError, m_matchedSpeed, m_catchupAccel;   // +0x9C0..0x9DC (m_steerTime in seconds)
    // +0x9E0..0x9F4. Every slam by a player adds m_aggressionGain times its strength to m_aggression, up to m_maxAggression
    // (0x1989A0, score.cpp). m_catchupEndShare is the share of the race, 0..1, after which the catching up ends.
    // m_difficultyShare is never read.
    float   m_aggression, m_difficultyShare, m_catchupEndShare, m_startAggression, m_aggressionGain, m_maxAggression;
    int     m_difficultyType;           // +0x9F8 EHitSteer
    float   m_latestTime;               // +0x9FC race time at which it should pass the checkpoint at the latest
    float   m_earliestTime;             // +0xA00 and at the earliest
    float   m_timeError;                // +0xA04 how far outside the two it was: < 0 late, > 0 early
    float   m_targetSpeed;              // +0xA08 the speed it aims for (UpdateTargetSpeed)
    float   m_catchupAllowedTime;       // +0xA0C race time from which it may catch up again: 5 s after it was taken down (0x198F75)
    unsigned char m_checkpoint;         // +0xA10 CRaceProgress::nextCheckpoint as last seen, 0xFF = none
    unsigned char m_difficulty;         // +0xA11 CalcDifficultyIndex result; never read
    bool    m_goodStart, m_driftRight, m_driftLeft, m_driftHeld, m_a16;   // +0xA12..0xA16; m_a16 is written, never read
    bool    m_wantsBoost;                      // +0xA17
    bool    m_boostGranted;                      // +0xA18
    bool    m_boostHeld;                      // +0xA19
    char    m_padA1A[0xA1C - 0xA1A];
    CRacer *m_matchedRacer;             // +0xA1C the racer whose speed was matched last, 0 = none
    float   m_lastSpeed, m_lastTargetSpeed, m_nextGrantTime;        // +0xA20..0xA28
    float   m_boostGrantTime;                      // +0xA2C world time until which its boost bar is kept full (-1 = none)
    bool    m_wasTargetAhead;                      // +0xA30
    bool    m_catchupOver;                      // +0xA31

    bool Prepare();                     // 0x1718A0 (this=ESI; also prepares the planner, called from CB3AICar::Prepare 0x1706A0)
    void GenerateProfile();             // 0x172870 (this=EAX)
    int  CalcDifficultyIndex();         // 0x1727C0 (this on the stack, ret 4)
    void Update();                      // 0x171A10 (this=EAX; also runs the planner; called from CB3AICar::Update 0x170820)
    void UpdateBoostGrant();            // 0x171D90 (this=EDI; called from Update 0x171A10)
    void UpdateTargetSpeed();           // 0x173690 (this on the stack, ret 4; called from Update 0x171A10)
    float SpeedForSteering(float speed);    // 0x172E80 (this=EAX, speed on the stack, ret 4; result XMM0)
    float LatestTimeSpeed();               // 0x172BC0 (this=EBX; result XMM0)
    float EarliestTimeSpeed();               // 0x172D20 (this=EBX; result XMM0)
    float CalcSpeedMatchSpeed(float speed); // 0x172FA0 (this=ESI, speed on the stack, ret 4; result XMM0; called from CalculateDesiredSpeed 0x1724F0)
    float CalcCatchupSpeed(float speed);    // 0x1734C0 (this and speed on the stack, ret 8; result XMM0; called from CalculateDesiredSpeed 0x1724F0)
    void CalculateSteerAngle();         // 0x171E30 (this=ESI)
    void CalculateDesiredSpeed();       // 0x1724F0 (this=EAX)
    void CheckForDrift();               // 0x171BE0 (this=ESI; sets m_driftRight/m_driftLeft/m_driftHeld from the steering angle and the racer's heading)
};

#endif

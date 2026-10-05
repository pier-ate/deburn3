// CB3AIDriver (ps2 name; the object of vtable 0x3B1204, see ai/aidriver.h for the same object as
// C_vt_003B1204). Only the fields ai_016's CB3AIDriver::* functions touch; names are placeholders.
#ifndef AI_B3AIDRIVER_H
#define AI_B3AIDRIVER_H

#include "core/vec4.h"

struct CRacer;

struct CB3AIDriver
{
    char    m_pad000[0x7A0];
    CRacer *m_racer;                    // +0x7A0 the car this driver steers
    char    m_pad7A4[0x7B0 - 0x7A4];
    CVec4   m_7b0;                      // +0x7B0 (Prepare clears it)
    int     m_7c0[0x40];                // +0x7C0 (Prepare clears it)
    int     m_8c0[0x40];                // +0x8C0 (Prepare clears it)
    float   m_9c0, m_9c4, m_9c8, m_9cc, m_9d0, m_9d4, m_9d8, m_9dc;   // +0x9C0..0x9DC
    float   m_9e0, m_9e4, m_9e8, m_9ec, m_9f0, m_9f4;                 // +0x9E0..0x9F4
    int     m_9f8;                      // +0x9F8
    float   m_9fc, m_a00, m_a04, m_a08, m_a0c;                        // +0x9FC..0xA0C
    unsigned char m_a10;                // +0xA10
    unsigned char m_difficulty;         // +0xA11 CalcDifficultyIndex result
    bool    m_a12, m_a13, m_a14, m_a15, m_a16;   // +0xA12..0xA16
    bool    m_a17;                      // +0xA17
    bool    m_a18;                      // +0xA18
    bool    m_a19;                      // +0xA19
    char    m_padA1A[0xA1C - 0xA1A];
    int     m_a1c;                      // +0xA1C
    float   m_a20, m_a24, m_a28;        // +0xA20..0xA28
    float   m_a2c;                      // +0xA2C world time at which the boost is granted (-1 = none)
    bool    m_a30;                      // +0xA30
    bool    m_a31;                      // +0xA31

    bool Prepare();                     // 0x1718A0 (this=ESI; the planner at driver+0x1A00, called from C_vt_003B1204::Slot0 0x1706A0)
    void GenerateProfile();             // 0x172870 (this=EAX; not decompiled)
    int  CalcDifficultyIndex();         // 0x1727C0 (this on the stack, ret 4)
    void Update();                      // 0x171A10 (this=EAX; the planner at driver+0x1A00; called from C_vt_003B1204::Slot1 0x170820)
    void UpdateBoostGrant();            // 0x171D90 (this=EDI; called from Update 0x171A10)
    void UpdateTargetSpeed();           // 0x173690 (this on the stack, ret 4; called from Update 0x171A10)
    float SpeedForSteering(float speed);    // 0x172E80 (this=EAX, speed on the stack, ret 4; result XMM0)
    float TargetSpeedA();               // 0x172BC0 (this=EBX, not decompiled; result XMM0)
    float TargetSpeedB();               // 0x172D20 (this=EBX, not decompiled; result XMM0)
    float CalcSpeedMatchSpeed(float speed); // 0x172FA0 (this=ESI, speed on the stack, ret 4; result XMM0; called from CalculateDesiredSpeed 0x1724F0)
    float CalcCatchupSpeed(float speed);    // 0x1734C0 (this and speed on the stack, ret 8; result XMM0; called from CalculateDesiredSpeed 0x1724F0)
    void CalculateSteerAngle();         // 0x171E30 (this=ESI; not decompiled)
    void CalculateDesiredSpeed();       // 0x1724F0 (this=EAX; not decompiled)
    void CheckForDrift();               // 0x171BE0 (this=ESI; sets m_a13/m_a14/m_a15 from the steering angle and the racer's heading)
};

#endif

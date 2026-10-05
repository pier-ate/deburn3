// CB3AIDriver (ps2 name; the object of vtable 0x3B1204, see ai/aidriver.h for the same object as
// C_vt_003B1204). Only the fields ai_016's CB3AIDriver::* functions touch; names are placeholders.
#ifndef AI_B3AIDRIVER_H
#define AI_B3AIDRIVER_H

struct CRacer;

struct CB3AIDriver
{
    char    m_pad000[0x7A0];
    CRacer *m_racer;                    // +0x7A0 the car this driver steers
    char    m_pad7A4[0xA11 - 0x7A4];
    unsigned char m_difficulty;         // +0xA11 CalcDifficultyIndex result
    char    m_padA12[0xA17 - 0xA12];
    bool    m_a17;                      // +0xA17
    bool    m_a18;                      // +0xA18
    bool    m_a19;                      // +0xA19
    char    m_padA1A[0xA2C - 0xA1A];
    float   m_a2c;                      // +0xA2C world time at which the boost is granted (-1 = none)

    int  CalcDifficultyIndex();         // 0x1727C0 (this on the stack, ret 4)
    void Update();                      // 0x171A10 (this=EAX; the planner at driver+0x1A00; called from C_vt_003B1204::Slot1 0x170820)
    void UpdateBoostGrant();            // 0x171D90 (this=EDI; called from Update 0x171A10)
    void UpdateTargetSpeed();           // 0x173690 (this on the stack, ret 4; called from Update 0x171A10)
    float SpeedForSteering(float speed);    // 0x172E80 (this=EAX, speed on the stack, ret 4; result XMM0)
    float TargetSpeedA();               // 0x172BC0 (this=EBX, not decompiled; result XMM0)
    float TargetSpeedB();               // 0x172D20 (this=EBX, not decompiled; result XMM0)
};

#endif

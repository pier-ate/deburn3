// The count of a crash event (g_world + 0x12B260 = 0x739C60, table 0x003B122C): the wrecks, what each is worth and how they are shared
// out between two players, the pickups taken, and what is known about the Crash Breaker.
#ifndef FX_BREAKERSTATE_H
#define FX_BREAKERSTATE_H

// Vtable 0x003B122C (slots 0, 2, 3, 4 = NullFunction; slot 1 = Prepare 0x17D790). The same object as CBreakerState (fx/fxtypes.h,
// g_breakerState, 0x739C60), whose m_00 is the vptr.
class CB3CrashScore
{
public:
    virtual void Construct() {}
    virtual bool Prepare();                         // 0x0017D790 (this=ECX, slot 1)
    virtual void Update() {}
    virtual void Release() {}
    virtual void Destruct() {}

    // The amounts of money over the last eight wrecks that the camera has come to (src/fx/crashtags.cpp).
    void Render();                                  // 0x0017E100 (this on the stack, ret 4): only while the camera shows the wrecks
    bool Draw();                                    // 0x0017E2F0 (this=EAX)

    int            m_pad04, m_08;                // m_08 is written (0), never read
    int            m_override;                   // +0x0C (-1: none)
    int            m_randA, m_randB;                   // +0x10 / +0x14 (constants set by Prepare)
    int            m_cars[0x42];                 // +0x018
    int            m_carValues[0x42];                  // +0x120
    float          m_shares[2][0x42];             // +0x228
    int            m_cashBonuses[2][5];               // +0x438
    int            m_460[2];                     // +0x460 written, never read
    int            m_recentCars[8];              // +0x468 ring of the last eight wrecks the camera has come to
    float          m_recentTimes[8];             // +0x488
    unsigned char  m_recentHead;                 // +0x4A8
    bool           m_multiplierPickups[2][3];               // +0x4A9
    unsigned char  m_numCars;                    // +0x4AF
    bool           m_hit[0x42];                  // +0x4B0
    unsigned char  m_numCashBonuses[2], m_breakerGiven[2], m_breakerUsed[2];        // +0x4F2
    bool           m_battleScoring, m_crashBattle, m_cooperative, m_scoreStealer;   // +0x4F8
};
typedef char CheckSize_CB3CrashScore[sizeof(CB3CrashScore) == 0x4fc ? 1 : -1];

#endif

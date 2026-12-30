// The count of a crash event (g_world + 0x12B260 = 0x739C60, table 0x003B122C): the wrecks, what each is worth and how they are shared
// out between two players, the pickups taken, and what is known about the Crash Breaker.
#ifndef FX_BREAKERSTATE_H
#define FX_BREAKERSTATE_H

// Vtable 0x003B122C (slots 0, 2, 3, 4 = NullFunction; slot 1 = Prepare 0x17D790). The object: g_crashScore (fx/fxtypes.h).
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

    void AddAward(int slot, int kind);              // 0x0017DCF0 (this=ECX, slot=EAX, ret 4)
    int  AwardTotal(int slot);                      // 0x0017DBE0 (this=ECX, slot=EAX)
    // 0x0017DD20 (this=EAX, car=ECX, the two floats and the other car on the stack, ret 0xC; caller 0x11214B).
    void ShareContact(char *car, float added, float addedOther, char *other);

    // The arrays go by player (0, 1) or by car (0..0x41).
    int            m_pad04, m_08;           // m_08 is written (0), never read
    int            m_override;              // +0x0C a total that a cheat sets in place of the real one (cheatmenu.cpp); -1: none
    int            m_randA, m_randB;        // +0x10 / +0x14 the state of the random numbers of CrashedCarValue
    int            m_cars[0x42];            // +0x018 the cars that count: addresses, m_numCars of them
    int            m_carValues[0x42];       // +0x120 the worth of each car's model; after CrashScoreRefresh that of the wreck
    float          m_shares[2][0x42];       // +0x228 how much of a car each player has crashed; only their ratio counts
    int            m_cashBonuses[2][5];     // +0x438 per player, up to 5 (9: none)
    int            m_460[2];                // +0x460 written, never read
    int            m_recentCars[8];         // +0x468 ring of the last eight wrecks the camera has come to
    float          m_recentTimes[8];        // +0x488
    unsigned char  m_recentHead;            // +0x4A8
    bool           m_multiplierPickups[2][3];   // +0x4A9 per player, by EMultiplierPickup (fx/fxtypes.h)
    unsigned char  m_numCars;               // +0x4AF
    bool           m_hit[0x42];             // +0x4B0
    unsigned char  m_numCashBonuses[2];     // +0x4F2 per player
    unsigned char  m_breakerGiven[2];       // +0x4F4 per player: CrashBreakerVehiclesRemaining has nothing left to count (no place that sets it was found)
    unsigned char  m_breakerUsed[2];        // +0x4F6 per player
    bool           m_battleScoring;         // +0x4F8 the rules of the game mode (Prepare)
    bool           m_crashBattle;           // +0x4F9
    bool           m_cooperative;           // +0x4FA
    bool           m_scoreStealer;          // +0x4FB
};
typedef char CheckSize_CB3CrashScore[sizeof(CB3CrashScore) == 0x4fc ? 1 : -1];

#endif

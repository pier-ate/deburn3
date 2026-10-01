// Game-mode rule classes (vtable family F01, 65-68 slots; docs/research/classes.md section 4,
// subsystems.md section 4). Only the members used by decompiled code are declared; the slot
// numbers in the comments are the real ones. Names are placeholders.
#ifndef GAMEMODES_GAMEMODE_H
#define GAMEMODES_GAMEMODE_H

// Per-racer state read by the rules. Racers are 0x27E0 apart in the array at 0x0073A1A8.
struct CRacer
{
    char  m_pad0[0x1170];
    bool  m_boostLocked;                // +0x1170 (tested by the override 0x29810)
    char  m_pad1[0x16C4 - 0x1171];
    float m_boost;                      // +0x16C4, boost bar fill
};

enum EBoostDrain
{
    BOOSTDRAIN_0, BOOSTDRAIN_1, BOOSTDRAIN_2, BOOSTDRAIN_3,
    BOOSTDRAIN_4, BOOSTDRAIN_5, BOOSTDRAIN_6,                    // scaled by the frame time
    BOOSTDRAIN_7, BOOSTDRAIN_8,                                  // never empty the bar completely
    BOOSTDRAIN_COUNT
};

class CGameMode
{
public:
    virtual bool Slot63();                                          // 0x23C10 (base)
    virtual void DrainBoost(CRacer *racer, int unused, int reason); // slot 64, 0x23C20 (base)
};

extern float g_frameTime;               // 0x0060EA1C (a member of the object at 0x0060EA00)

#endif

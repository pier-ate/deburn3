// Game-mode rule classes (vtable family F01, 65-68 slots; docs/research/classes.md section 4,
// subsystems.md section 4). Only the slots that decompiled TUs define or call are declared; the
// slot numbers in the comments are the real ones (config/vtable_slots.csv). Names are placeholders.
//
// One header for what were include/gamemodes/gamemode.h (base with Slot63/DrainBoost),
// include/gamemodes/moderules.h (a re-declared base with GetQueryValue/BothKindZero and the group
// B/C modes) and include/gamemodes/racer.h (racer slots); the racer layout is include/game/racers.h.
#ifndef GAMEMODES_GAMEMODE_H
#define GAMEMODES_GAMEMODE_H

#include "game/racers.h"

enum EBoostDrain
{
    BOOSTDRAIN_0, BOOSTDRAIN_1, BOOSTDRAIN_2, BOOSTDRAIN_3,
    BOOSTDRAIN_4, BOOSTDRAIN_5, BOOSTDRAIN_6,                    // scaled by the frame time
    BOOSTDRAIN_7, BOOSTDRAIN_8,                                  // never empty the bar completely
    BOOSTDRAIN_COUNT
};

// Argument of slot 57; only +0x4C is known.
struct CModeQuery
{
    char m_pad00[0x4C];
    int  m_value;                       // +0x4C
};

class CGameMode
{
public:
    // slot 57, 0x241D0 (shared by 0x3A9048, 0x3A9528, 0x3A9770, 0x3A9D50, 0x3A9FB8, 0x3AA240).
    // `this` and the first argument are unused (ret 0xC).
    virtual void GetQueryValue(int unused, const CModeQuery *query, int *out);
    virtual bool Slot63();                                          // 0x23C10 (base: return false)
    virtual void DrainBoost(CRacer *racer, int unused, int reason); // slot 64, 0x23C20 (base)
    // slot 65, 0x243A0 (0x3A9B18, 0x3A9FB8): 1 when neither racer has a nonzero kind. Returns
    // int, not bool: the game sets EAX (`mov eax,1` / `xor eax,eax`).
    virtual int  BothKindZero(const CRacer *a, const CRacer *b);
};

// Group B intermediate base (classes.md 4: V022 0x3A9770 ~ V040 0x3A9FB8, V025 0x3A99A8 ~ V030 0x3A9B18).
class CGameModeB : public CGameMode
{
public:
    virtual int  BothKindZero(const CRacer *a, const CRacer *b);
};

// Group C modes (65 slots; classes.md 4). Each overrides slot 63 with "state == 8".
class C_vt_003A9280 : public CGameMode     // g_raceObj+0x2DED0
{
public:
    virtual bool Slot63();                              // 0x28440

    char m_pad04[0x60 - 0x04];
    int  m_state;                                       // +0x60
};

class C_vt_003A98A0 : public CGameMode     // g_raceObj+0x2DF44
{
public:
    virtual bool Slot63();                              // 0x2C070

    char m_pad04[0x68 - 0x04];
    int  m_state;                                       // +0x68
};

// 0x241A0: refill a racer's boost bar and notify its slot object (callers 0x25623, 0x256DD;
// racer in EDX, tail call to slot 3).
void RefillBoost(CRacer *racer);

// Something with a vtable whose slot 3 takes no arguments; reached through g_racerSlots.
// MERGE ITEM: g_racerSlots is include/vehicle/carentity.h's g_playerSlots (0x0064B380, stride
// 0x30, object at +0x0C), so this object is the CCarEntity.
class CRacerSlotObject
{
public:
    virtual void Slot0();
    virtual void Slot1();
    virtual void Slot2();
    virtual void OnBoostRefilled();     // slot 3 (placeholder name; called by 0x241A0)
};

// 0x0064B380: per-racer slot records, 0x30 bytes each, indexed by CRaceProgress::slot.
struct CRacerSlot
{
    char              m_pad00[0x0C];
    CRacerSlotObject *m_object;         // +0x0C (0x0064B38C for slot 0); its +0xCC0 is read by 0x23CF0
    char              m_pad10[0x30 - 0x10];
};
extern CRacerSlot g_racerSlots[];       // 0x0064B380

extern float g_frameTime;               // 0x0060EA1C (a member of the object at 0x0060EA00)

#endif

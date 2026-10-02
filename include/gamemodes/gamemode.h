// Game-mode rule classes (vtable family F01, 65-68 slots; docs/research/classes.md section 4,
// subsystems.md section 4). Only the slots that decompiled TUs define or call are declared; the
// slot numbers in the comments are the real ones (config/vtable_slots.csv). Names are placeholders.
//
// One header for what were include/gamemodes/gamemode.h (base with Slot63/DrainBoost),
// include/gamemodes/moderules.h (a re-declared base with GetQueryValue/BothKindZero and the group
// B/C modes) and include/gamemodes/racer.h (racer slots); the racer layout is include/game/racers.h.
#ifndef GAMEMODES_GAMEMODE_H
#define GAMEMODES_GAMEMODE_H

#include "debug/entitymgr.h"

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
    // All 67 slots in order, so that virtual calls use the game's offsets. Unknown slots are
    // placeholders V<nn> (the harness stand-ins define them).
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06();
    virtual void OnQuit();                                          // slot 7 (+0x1C; front end)
    virtual void V08(); virtual void V09(); virtual void V10();
    virtual int  Slot11();                                          // slot 11 (+0x2C; read by 0x18E820)
    virtual void V12();
    virtual int  Slot13();                                          // slot 13 (+0x34; front end)
    virtual void V14(); virtual void V15();
    // slot 16 (+0x40): scoring flags (bit 0: events add points to the racer; bits 0-1: awards
    // carry a value). Read by the score combo (0x199D60, 0x199E10, 0x199EB0).
    virtual int  ScoreFlags();
    virtual void V17();
    // slot 18, 0x27CC0 in 0x3A93E8 and 0x3A9C40: a racer's result arrives (`this` unused, ret 8).
    virtual void OnRacerResult(CRacer *racer, const struct CRaceResult *result);
    virtual void V19(); virtual void V20(); virtual void V21();
    virtual void V22(); virtual void V23(); virtual void V24(); virtual void V25();
    virtual void V26();
    // slot 27, 0x241E0 (base; 0x3A9528, 0x3A9770, 0x3A9FB8): reset the per-player timers and the
    // race stats. Group C overrides it (0x28900) and calls the base.
    virtual void ResetForRace();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual void V36(); virtual void V37(); virtual void V38(); virtual void V39();
    virtual void V40(); virtual void V41(); virtual void V42();
    virtual float GetBoostEarnScale();                              // slot 43 (+0xAC; CBoostBar::Add; x87 return)
    virtual bool Slot44();                                          // slot 44 (+0xB0; called by 0x242E0)
    virtual void V45();
    virtual bool CanRestart();                                      // slot 46 (+0xB8; front end, 0x72xxx pause menu)
    virtual void V47(); virtual void V48();
    virtual void V49(); virtual void V50(); virtual void V51(); virtual void V52();
    virtual void V53(); virtual void V54(); virtual void V55(); virtual void V56();
    // slot 57, 0x241D0 (shared by 0x3A9048, 0x3A9528, 0x3A9770, 0x3A9D50, 0x3A9FB8, 0x3AA240).
    // `this` and the first argument are unused (ret 0xC).
    virtual void GetQueryValue(int unused, const CModeQuery *query, int *out);
    virtual void V58(); virtual void V59();
    virtual int  Slot60(int value);                                 // slot 60, 0x242D0 (base: returns value)
    virtual void V61(); virtual void V62();
    virtual bool Slot63();                                          // 0x23C10 (base: return false)
    virtual void DrainBoost(CRacer *racer, int unused, int reason); // slot 64, 0x23C20 (base)
    // slot 65, 0x243A0 (0x3A9B18, 0x3A9FB8): 1 when neither racer has a nonzero kind. Returns
    // int, not bool: the game sets EAX (`mov eax,1` / `xor eax,eax`).
    virtual int  BothKindZero(const CRacer *a, const CRacer *b);
    virtual void V66();

    int   m_04;                         // +0x04
    float m_timerA[2];                  // +0x08 (0x241E0: 0 per local player)
    float m_timerB[2];                  // +0x10 (10.0)
    float m_timerC[2];                  // +0x18 (4.0)

    void RecordGoals(const struct CRaceEvent *event, CRacer *racer);    // 0x000242E0 (this=ECX, ret 8)
};

// Group B intermediate base (classes.md 4: V022 0x3A9770 ~ V040 0x3A9FB8, V025 0x3A99A8 ~ V030 0x3A9B18).
class CGameModeB : public CGameMode
{
public:
    virtual int  BothKindZero(const CRacer *a, const CRacer *b);
};

// 0x3A93E8 (g_raceObj+0x2DC04) and 0x3A9C40 (+0x2DB54) share slot 18 (one class, or ICF).
class C_vt_003A93E8 : public CGameMode
{
public:
    virtual void OnRacerResult(CRacer *racer, const CRaceResult *result);   // 0x27CC0
};

// Group C modes (65 slots; classes.md 4). Each overrides slot 63 with "state == 8".
// Their shared slot 27 (0x28900, also in 0x3A9EA0) sets every racer's +0x13A0 to 30 before the
// base reset, so they get an intermediate base here.
class CGameModeC : public CGameMode
{
public:
    virtual void ResetForRace();                        // 0x28900
};

class C_vt_003A9280 : public CGameModeC     // g_raceObj+0x2DED0
{
public:
    virtual bool Slot63();                              // 0x28440

    char m_pad20[0x60 - 0x20];
    int  m_state;                                       // +0x60
};

class C_vt_003A98A0 : public CGameModeC     // g_raceObj+0x2DF44
{
public:
    virtual bool Slot63();                              // 0x2C070

    char m_pad20[0x68 - 0x20];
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

// g_frameTime / g_worldTime: include/debug/entitymgr.h (the 0x60EA00 object).

#endif

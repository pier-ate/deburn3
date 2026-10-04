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

struct CCarEntity;

// Argument of slot 57; only +0x4C and +0x98 are known.
struct CModeQuery
{
    char m_pad00[0x4C];
    int  m_value;                       // +0x4C
    char m_pad50[0x98 - 0x50];
    int  m_98;                          // +0x98 (read by the group C override 0x2BF70)
};

class CGameMode
{
public:
    // All 67 slots in order, so that virtual calls use the game's offsets. Unknown slots are
    // placeholders V<nn> (the harness stand-ins define them).
    virtual void V00();
    virtual bool V01();                                             // slot 1 (group C: 0x27D50 begin, returns true)
    virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06();
    virtual void OnQuit();                                          // slot 7 (+0x1C; front end)
    virtual bool V08();                                             // slot 8 (0x2BC90 in most modes: returns m_04)
    virtual bool V09();                                             // slot 9 (0x23C10 false in most; 98a0 0x2BE10)
    virtual int  V10();                                             // slot 10 (constants in 0x297E0 / 0x2BCA0 / 0x1xxx)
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
    virtual void V19(CCarEntity *car);                          // slot 19 (0x29D10 etc., ret 4)
    virtual void V20(); virtual void V21();
    virtual void V22(); virtual void V23(); virtual void V24(); virtual void V25();
    virtual void V26();
    // slot 27, 0x241E0 (base; 0x3A9528, 0x3A9770, 0x3A9FB8): reset the per-player timers and the
    // race stats. Group C overrides it (0x28900) and calls the base.
    virtual void ResetForRace();
    virtual void V28();                                              // slot 28 (0x2A040 in the online modes)
    virtual void V29();
    virtual void V30(CRacer *racer);                                 // slot 30 (0x28FD0 in 0x3AA240, ret 4)
    virtual void V31();
    virtual void V32(int a, int b);                                  // slot 32 (group C 0x283A0, ret 8)
    virtual bool V33(int id);                                        // slot 33 (group C 0x287F0, ret 4)
    virtual void V34(); virtual void V35();
    virtual void V36(); virtual void V37(); virtual void V38(); virtual void V39();
    virtual void V40(); virtual void V41(); virtual void V42();
    virtual float GetBoostEarnScale();                              // slot 43 (+0xAC; CBoostBar::Add; x87 return)
    virtual bool Slot44();                                          // slot 44 (+0xB0; called by 0x242E0)
    virtual void V45();
    virtual bool CanRestart();                                      // slot 46 (+0xB8; front end, 0x72xxx pause menu)
    virtual void V47(); virtual void V48();
    virtual void V49(int a, int b);                                  // slot 49 (group C 0x282F0, ret 8)
    virtual void V50(int a, unsigned char flags);                    // slot 50 (group C 0x282A0, ret 8)
    virtual void V51();                                              // slot 51 (group C 0x28300)
    virtual bool V52();                                              // slot 52 (group C 0x28310)
    virtual void V53(); virtual void V54(); virtual void V55(); virtual void V56();
    // slot 57, 0x241D0 (shared by 0x3A9048, 0x3A9528, 0x3A9770, 0x3A9D50, 0x3A9FB8, 0x3AA240).
    // `this` and the first argument are unused (ret 0xC).
    virtual void GetQueryValue(int unused, const CModeQuery *query, int *out);
    virtual void V58(); virtual void V59();
    virtual int  Slot60(int value);                                 // slot 60, 0x242D0 (base: returns value)
    virtual void V61();
    virtual int  V62();                                             // slot 62 (+0xF8; group C 0x28310 compares it with the lap count)
    virtual bool Slot63();                                          // 0x23C10 (base: return false)
    virtual void DrainBoost(CRacer *racer, int unused, int reason); // slot 64, 0x23C20 (base)
    // slot 65, 0x243A0 (0x3A9B18, 0x3A9FB8): 1 when neither racer has a nonzero kind. Returns
    // int, not bool: the game sets EAX (`mov eax,1` / `xor eax,eax`).
    virtual int  BothKindZero(const CRacer *a, const CRacer *b);
    virtual void V66();

    bool  m_04;                         // +0x04
    bool  m_05;                         // +0x05
    char  m_pad06[2];
    float m_timerA[2];                  // +0x08 (0x241E0: 0 per local player)
    float m_timerB[2];                  // +0x10 (10.0)
    float m_timerC[2];                  // +0x18 (4.0)

    void RecordGoals(const struct CRaceEvent *event, CRacer *racer);    // 0x000242E0 (this=ECX, ret 8)

    // Tiny slot bodies shared by the F01 vtables (one body in many classes' slots, or identical
    // bodies of different slots folded by ICF; vtable/slot lists from config/vtables.csv). Declared
    // non-virtual because the base slots above don't carry these signatures yet (MERGE ITEM);
    // the harness pins each one to its thiscall. Formerly CModeStubsA/B (p138/p142 vtstubs).
    int   ScoreFlagsAll();              // 0x00015590 slot 16 of 11 modes: -1 (gameobj)
    float BoostEarnScale1();            // 0x000155A0 slot 43 of 15 modes: 1.0 (gameobj)
    bool  Slot65True(int a, int b);     // 0x000155C0 slot 65 of 9 modes (ret 8; gameobj)
    int   Ret6();                       // 0x00015600 slots 36/37 (17 slots; gameobj)
    int   Ret13();                      // 0x00015630 0x3A9C40 slot 13, 0x3A9EA0 slot 10 (gameobj)
    int   Ret15();                      // 0x00015640 0x3A9280 slot 10, 0x3A93E8/0x3A9650 slot 13 (gameobj)
    int   Ret18();                      // 0x000156B0 0x3A9048 slot 15, 0x3A9EA0 slot 13 (gameobj)
    int   Ret3();                       // 0x00017740 21 slots (also 0x3A9154 slot 6, ICF; gameobj)
    void  NopArg(int a);                // 0x000249B0 119 slots (ret 4; gamemodes_007)
    int   RetZero();                    // 0x00024B90 76 slots (gamemodes_007)
    void  NopArgs2(int a, int b);       // 0x00024BA0 52 slots (ret 8; gamemodes_007)
    int   Ret2();                       // 0x000271E0 8 slots (gamemodes_007)
    // 0x000278A0 slot 56 of the slot-pair modes (CModeSlots and the 0x3A9170 family; ret 4):
    // the `active` byte of trigger slot i (SModeSlot at +0x20, gamemodes/modes007.h).
    unsigned char SlotActive(int i);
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
    int  Ret14();                       // 0x00024B80 slot 10 (also 0x3A9C40, 0x3AA130 slots 10/13; gamemodes_007)
};

// Group C modes (65 slots; classes.md 4). Each overrides slot 63 with "state == 8".
// Their shared slot 27 (0x28900, also in 0x3A9EA0) sets every racer's +0x13A0 to 30 before the
// base reset, so they get an intermediate base here.
class CGameModeC : public CGameMode
{
public:
    virtual void ResetForRace();                        // 0x28900
};

// The online group C modes (0x3A9280, 0x3A9EA0, 0x3A9528, 0x3AA240, 0x3A98A0): the fields up to +0x5F
// and the helpers 0x29B40 / 0x29BF0 (gamemodes_013) are common; what follows differs per class.
class CModeCOnline : public CGameModeC
{
public:
    void ResetState();                                  // 0x29B40 (this=ECX)
    void Func_29BF0();                                  // 0x29BF0 (this=ECX)
    bool Func_2A140();                                  // 0x2A140 (this=EAX): stamps m_54, tells the session
    void Func_2A160();                                  // 0x2A160 (this=EAX): clears m_51, tells the session
    bool Func_2A580();                                  // 0x2A580 (this=ESI): refreshes m_58 from the lobby, returns false
    bool Func_2B2B0();                                  // 0x2B2B0 (this=EAX): leaves to the front end if m_5d
    bool Func_29F30(int kind, CCarEntity *a, CCarEntity *b, int d);   // 0x29F30 (this=ECX, ret 0x10; not decompiled)
    void Func_29DF0(CRacer *a, CRacer *b);              // 0x29DF0 (this=ECX, ret 8; slot 23 of the group C modes; not decompiled)
    bool Func_2A060(bool a, bool b);                    // 0x2A060 (this=ESI, a=AL, b on the stack, ret 4)
    void Func_2AC30();                                  // 0x2AC30 (this=ESI): picks the lobby slot 0 player
    // Shared slot bodies of the five online group C modes (gameobj; formerly CModeStubsA).
    int   Ret7();                       // 0x000155E0 slot 36 (also 0x3A99A8 slot 10, ICF)
    bool  Slot56False(int a);           // 0x000155B0 slot 56 (ret 4)
    void  Set49();                      // 0x00015670 slot 54
    void  Set4A();                      // 0x00015680 slot 55
    // 0x29D30 (shared by 0x3A9280, 0x3A9528, 0x3A98A0, 0x3A9EA0 as slot 20; this=ECX, ret 4): the
    // car's racer is done with its boost level. Non-virtual here because CGameMode::V20 has no
    // arguments (MERGE ITEM: V20(CCarEntity *car)).
    void OnV20(CCarEntity *car);

    virtual void V19(CCarEntity *car);                  // 0x29D10 (shared with the other modes)
    virtual void V28();                                 // 0x2A040
    virtual void OnRacerResult(CRacer *racer, const CRaceResult *result);   // 0x2BFE0
    virtual void GetQueryValue(int unused, const CModeQuery *query, int *out);  // 0x2BF70

    int   m_slot[9];                                    // +0x20 -1 each (0x29B40)
    int   m_selected;                                   // +0x44 (-1: none)
    bool  m_48;                                         // +0x48 (0x29B40 clears +0x48..0x4A)
    bool  m_49;
    bool  m_4a;
    char  m_pad4b;
    short m_4c[2];                                      // +0x4C per local player (0x2BFE0)
    bool  m_50;                                         // +0x50
    bool  m_51;                                         // +0x51
    char  m_pad52[2];
    float m_54;                                         // +0x54 (-1)
    float m_58;                                         // +0x58 (-1)
    bool  m_5c;                                         // +0x5C
    bool  m_5d;                                         // +0x5D
    char  m_pad5e[2];
};
typedef char CheckSize_CModeCOnline[sizeof(CModeCOnline) == 0x60 ? 1 : -1];

// 0x3A9280 / 0x3A9EA0: a state machine in m_state and per-mode flags.
class CModeCStates : public CModeCOnline
{
public:
    int   GetM68();                                     // 0x000156C0 slot 58 of both (gameobj)

    int   m_state;                                     // +0x60
    int   m_64;                                         // +0x64
    int   m_68;                                         // +0x68
    bool  m_6c, m_6d, m_6e, m_6f, m_70, m_71, m_72, m_73;   // +0x6C..+0x73
};
typedef char CheckSize_CModeCStates[sizeof(CModeCStates) == 0x74 ? 1 : -1];

// 0x3A9528 and 0x3AA240: a state in m_state (+0x60) and their own data after it. The first
// overrides (slots 7, 50, 51) are shared by both.
class CModeCStated : public CModeCOnline
{
public:
    virtual void OnQuit();                              // 0x28E30
    virtual void V50(int selected, unsigned char flags);    // 0x2B0D0
    virtual void V51();                                 // 0x2A050
    virtual void V04();                                 // 0x29AE0
    virtual void V32(int a, int b);                     // 0x298D0 (also 0x3A9EA0's slot 32, ICF)
    virtual void V03();                                 // 0x28D70 (also 0x3A9280's and 0x3A9EA0's slot 3, ICF)

    int   m_state;                                      // +0x60
};

class C_vt_003A9528 : public CModeCStated
{
public:
    virtual bool V01();                                 // 0x29920
    virtual void V02();                                 // 0x29970 (the mode's state machine; p46_hot)
    int  Ret16();                                       // 0x00015690 slot 13 (gameobj)
    char  m_pad64[0x74 - 0x64];
};

class C_vt_003AA240 : public CModeCStated
{
public:
    virtual bool V01();                                 // 0x28950
    virtual void V02();                                 // 0x289D0 (the mode's state machine; p45_hot)
    virtual int  V10();                                 // 0x297E0 (returns 9)
    virtual int  Slot11();                              // 0x297F0 (returns 5)
    int  Ret17();                                       // 0x000156A0 slot 13 (gameobj)
    virtual void V30(CRacer *racer);                    // 0x28FD0
    // 0x29780: slot 31 of this class takes (racer, event) and pops 8; CGameMode::V31 is declared
    // without arguments, so it is a non-virtual here (MERGE ITEM: give CGameMode::V31 the signature).
    void OnEvent31(CRacer *racer, int event);           // 0x29780
    virtual void DrainBoost(CRacer *racer, int unused, int reason);    // 0x29810
    virtual void V19(CCarEntity *car);                  // 0x28FF0
    virtual int  Slot60(int value);                     // 0x29830
    // Slot 25 (0x28E50, 4 arguments, ret 0x10) and slot 20 (0x29080, ret 4) of this class; the base
    // slots are declared without arguments, so these are non-virtual (MERGE ITEM: V20 / V25 signatures).
    bool OnV25(int kind, CCarEntity *a, CCarEntity *b, int d);
    void OnV20(CCarEntity *car);
    // Slot 29 (0x28F10, ret 4) and slot 23 (0x296C0, ret 8) of this class; the base declares both
    // without arguments, so non-virtual here (MERGE ITEM: V23 / V29 signatures).
    void OnSlot29(CRacer *racer);
    void OnV23(CRacer *a, CRacer *b);

    float m_64[6];                                      // +0x64 (100.0 at start)
    int   m_7c;                                         // +0x7C
    int   m_80;                                         // +0x80
};

class C_vt_003A9280 : public CModeCStates     // g_raceObj+0x2DED0
{
public:
    virtual void V00();                                 // 0x27D40
    virtual bool V01();                                 // 0x27D50
    virtual void V02();                                 // 0x27DE0 (the mode's state machine)
    virtual void V04();                                 // 0x281C0
    virtual void V05();                                 // 0x28240
    virtual void OnQuit();                              // 0x28250
    virtual void V32(int a, int b);                     // 0x283A0
    virtual void V49(int a, int b);                     // 0x282F0
    virtual void V50(int a, unsigned char flags);       // 0x282A0
    virtual void V51();                                 // 0x28300
    virtual bool V52();                                 // 0x28310
    virtual bool Slot63();                              // 0x28440
    int  Ret19();                                       // 0x000156D0 slot 13 (gameobj)
    int  GetM64();                                      // 0x000156E0 slot 62 (gameobj)
};

class C_vt_003A9EA0 : public CModeCStates   // g_raceObj+? (shares slots 0, 4, 5 with 0x3A9280)
{
public:
    virtual bool V01();                                 // 0x28450
    virtual void V02();                                 // 0x284E0 (the mode's state machine)
    virtual void OnQuit();                              // 0x287A0
    virtual bool V33(int id);                           // 0x287F0 (also 0x3A9280's slot 33)
    virtual void V49(int a, int b);                     // 0x28840
    virtual void V50(int a, unsigned char flags);       // 0x28850
    virtual void V51();                                 // 0x28890
    virtual bool V52();                                 // 0x288A0
    virtual bool Slot63();                              // 0x28940
};

class C_vt_003A98A0 : public CModeCOnline   // g_raceObj+0x2DF44
{
public:
    virtual bool V01();                                 // 0x2B5E0
    virtual void V00();                                 // 0x2B5C0
    virtual void V02();                                 // 0x2B690 (the mode's state machine; p43_hot)
    virtual void V03();                                 // 0x2BB30
    virtual void V04();                                 // 0x2BBB0
    virtual void OnQuit();                              // 0x2BC40
    virtual void V05();                                 // 0x2BC30
    virtual void V32(int a, int b);                     // 0x2C020
    virtual bool V52();                                 // 0x2BEE0
    virtual bool V09();                                 // 0x2BE10
    virtual int  V10();                                 // 0x2BCA0
    virtual bool V33(int id);                           // 0x2BE40
    virtual void V49(int a, int b);                     // 0x2BE90
    virtual void V50(int selected, unsigned char flags);    // 0x2BE50
    virtual void V51();                                 // 0x2BED0
    virtual bool Slot63();                              // 0x2C070

    void ClearFlags();                                  // 0x2BF90 (this=ECX)
    int  Ret20();                                       // 0x00015700 slot 13 (gameobj)
    int  GetM70();                                      // 0x00015720 slot 58 (gameobj)
    unsigned char GetM11E();                            // 0x00015740 slot 61 (gameobj)
    int  GetM6C();                                      // 0x00015710 slot 62 (gameobj)
    // 0x2BCB0 (slot 17; this=ECX; p29_gm): the status line for the lobby state; non-virtual here because
    // CGameMode::V17 returns void (MERGE ITEM: V17 returns const unsigned short *).
    const unsigned short *Slot17Text();

    int   m_60;                                         // +0x60
    int   m_64;                                         // +0x64
    int   m_state;                                      // +0x68
    int   m_6c;                                         // +0x6C
    int   m_70;                                         // +0x70
    char  m_pad74[0xF4 - 0x74];
    int   m_f4[8];                                      // +0xF4 (-1: free)
    bool  m_114[8];                                     // +0x114
    bool  m_11c, m_11d, m_11e, m_11f, m_120, m_121;     // +0x11C..+0x121
    char  m_pad122[2];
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

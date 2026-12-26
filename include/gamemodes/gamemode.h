// Game-mode rule classes (vtable family F01, 65-68 slots; docs/research/classes.md section 4,
// subsystems.md section 4). Only the slots that decompiled TUs define or call are declared; the
// slot numbers in the comments are the real ones (config/vtable_slots.csv). Names are placeholders.
//
// One header for what were include/gamemodes/gamemode.h (base with Slot63/DrainBoost),
// include/gamemodes/moderules.h (a re-declared base with GetQueryValue/BothKindZero and the group
// B/C modes) and include/gamemodes/racer.h (racer slots); the racer layout is include/game/racers.h.
#ifndef GAMEMODES_GAMEMODE_H
#define GAMEMODES_GAMEMODE_H

#include "core/inobject.h"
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

class CB3GameMode
{
public:
    // All 65 slots in order, so that virtual calls use the game's offsets. Unknown slots are
    // placeholders V<nn> (the harness stand-ins define them).
    // q31x: the sixteen tables 0x3A9048 .. 0x3AA240 come from these classes now. A slot every mode overrides is pure; the other
    // defaults stand in game/gameobj.cpp, the overrides that only return a constant in the classes themselves.
    virtual void V00() = 0;
    virtual bool V01() = 0;                                         // slot 1 (group C: 0x27D50 begin, returns true)
    virtual void V02() = 0; virtual void V03() = 0;
    virtual void V04() = 0; virtual void V05(); virtual void V06();
    virtual void OnQuit() = 0;                                      // slot 7 (+0x1C; front end)
    virtual bool V08();                                             // slot 8 (0x2BC90 in most modes: returns m_04)
    virtual bool V09();                                             // slot 9 (0x23C10 false in most; 98a0 0x2BE10)
    virtual int  V10() = 0;                                         // slot 10 (constants in 0x297E0 / 0x2BCA0 / 0x1xxx)
    virtual int  Slot11();                                          // slot 11 (+0x2C; read by 0x18E820)
    virtual int  V12();                                             // slot 12 (int: 0x24B90 / 0x271E0 / 0x17740 bodies)
    virtual int  Slot13() = 0;                                      // slot 13 (+0x34; front end)
    virtual int  V14();                                             // slot 14, 0x24B90 (base: 0; also slots 11/12/17/58/62 by ICF)
    virtual int  V15();                                             // slot 15, 0x17740 (base: 3; also 21 other slots by ICF)
    // slot 16 (+0x40): scoring flags (bit 0: events add points to the racer; bits 0-1: awards
    // carry a value). Read by the score combo (0x199D60, 0x199E10, 0x199EB0).
    virtual int  ScoreFlags();
    virtual const unsigned short *V17();                            // slot 17 (0x3A98A0: 0x2BCB0 status text; base 0x24B90: NULL)
    // slot 18, 0x27CC0 in 0x3A93E8 and 0x3A9C40: a racer's result arrives (`this` unused, ret 8).
    virtual void OnRacerResult(CRacer *racer, const struct CRaceResult *result);
    virtual void V19(CCarEntity *car);                              // slot 19, 0x29D10 (base; ret 4)
    virtual void V20(CCarEntity *car) = 0;                          // slot 20 (ret 4; 0x29D30 online; 0x24960/0x26B50 read it as a racer)
    virtual void V21(CRacer *racer, int arg);                       // slot 21, 0x273D0 (base; ret 8; 0x26A70)
    virtual void V22(int a);                                        // slot 22, 0x249B0 (base: no-op, ret 4; 119 slots by ICF)
    virtual void V23(CRacer *a, CRacer *b) = 0;                     // slot 23 (ret 8; 0x273F0, 0x29DF0, 0x26B90)
    virtual void V24(int a);                                        // slot 24 (0x249B0 in every mode, ICF)
    // slot 25 (ret 0x10; 0x29F30 / 0x28E50 online, 0x27500 / 0x25970 slot-pair modes)
    virtual bool V25(int kind, CCarEntity *a, CCarEntity *b, int d) = 0;
    virtual void V26(CRacer *racer);                                // slot 26 (ret 4; 0x249D0, 0x24E30)
    // slot 27, 0x241E0 (base; 0x3A9528, 0x3A9770, 0x3A9FB8): reset the per-player timers and the
    // race stats. Group C overrides it (0x28900) and calls the base.
    virtual void ResetForRace();
    virtual void V28();                                              // slot 28 (0x2A040 in the online modes)
    virtual void V29(CRacer *racer);                                 // slot 29 (ret 4; 0x25C50, 0x28F10)
    virtual void V30(CRacer *racer);                                 // slot 30 (0x28FD0 in 0x3AA240, ret 4)
    virtual void V31(CRacer *racer, int event);                      // slot 31, 0x24BA0 (base: no-op, ret 8; 0x3AA240: 0x29780)
    virtual void V32(int a, int b);                                  // slot 32 (group C 0x283A0, ret 8)
    virtual bool V33(int id);                                        // slot 33 (group C 0x287F0, ret 4)
    virtual bool V34(); virtual bool V35();                         // slots 34/35 (0x23C10 false; 0x29800 true)
    virtual int  V36();                                             // slot 36 (int; online modes 0x155E0: 7)
    virtual int  V37();                                             // slot 37, 0x15600 (base: 6)
    virtual bool V38(); virtual bool V39();                         // slots 38-42 (0x23C10 false; 0x29800 true)
    virtual bool V40(); virtual bool V41(); virtual bool V42();
    virtual float GetBoostEarnScale();                              // slot 43 (+0xAC; CBoostBar::Add; x87 return)
    virtual bool Slot44();                                          // slot 44 (+0xB0; called by 0x242E0)
    virtual bool V45();                                             // slot 45 (0x23C10 / 0x29800)
    virtual bool CanRestart();                                      // slot 46 (+0xB8; front end, 0x72xxx pause menu)
    virtual bool V47(); virtual bool V48();                         // slots 47/48 (0x23C10 / 0x29800)
    virtual void V49(int a, int b);                                  // slot 49 (group C 0x282F0, ret 8)
    virtual void V50(int a, unsigned char flags);                    // slot 50 (group C 0x282A0, ret 8)
    virtual void V51();                                              // slot 51 (group C 0x28300)
    virtual bool V52();                                              // slot 52 (group C 0x28310)
    virtual bool V53();                                             // slot 53 (0x23C10 false; 0x3A9048: 0x24B20)
    virtual void V54(); virtual void V55();                         // slots 54/55 (base: NullFunction 0x20CD0)
    // slot 56, 0x278A0 (the slot-pair modes and the 0x3A9170 family; ret 4): the `active` byte of
    // trigger slot i (SModeSlot at +0x20, gamemodes/modes007.h). The online modes return 0 (0x155B0).
    virtual unsigned char SlotActive(int i);
    // slot 57, 0x241D0 (shared by 0x3A9048, 0x3A9528, 0x3A9770, 0x3A9D50, 0x3A9FB8, 0x3AA240).
    // `this` and the first argument are unused (ret 0xC).
    virtual void GetQueryValue(int unused, const CModeQuery *query, int *out);
    virtual int  V58();                                             // slot 58 (int; base 0x24B90)
    virtual void V59(int value);                                    // slot 59 (ret 4; base 0x249B0; 0x156F0 adds it to +0x68)
    virtual int  Slot60(int value);                                 // slot 60, 0x242D0 (base: returns value)
    virtual bool V61();                                             // slot 61 (0x23C10 false; 0x3A98A0: 0x15740)
    virtual int  V62();                                             // slot 62 (+0xF8; group C 0x28310 compares it with the lap count)
    virtual bool Slot63();                                          // 0x23C10 (base: return false)
    virtual void DrainBoost(CRacer *racer, int unused, int reason); // slot 64, 0x23C20 (base)
    // q31x: slots 65 (BothKindZero) and 66 (V66) exist in the slot-pair modes' tables only (CModeSlotsBase, modes007.h); the
    // online modes' tables end here.

    bool  m_04;                         // +0x04
    bool  m_05;                         // +0x05
    char  m_pad06[2];
    float m_timerA[2];                  // +0x08 (0x241E0: 0 per local player)
    float m_timerB[2];                  // +0x10 (10.0)
    float m_timerC[2];                  // +0x18 (4.0)

    void RecordGoals(const struct CRaceEvent *event, CRacer *racer);    // 0x000242E0 (this=ECX, ret 8)

    // The tiny slot bodies are the virtuals above. A body that sits in several slots (ICF) is
    // defined once, under the slot named in its comment: ScoreFlags 0x15590, GetBoostEarnScale
    // 0x155A0, V37 0x15600, V15 0x17740 (gameobj); V22 0x249B0, V14 0x24B90, V31 0x24BA0,
    // SlotActive 0x278A0 (gamemodes_007). The other slots holding them are ICF copies.
};

// The online group C modes (65 slots; 0x3A9280, 0x3A9EA0, 0x3A9528, 0x3AA240, 0x3A98A0): the fields up to +0x5F
// and the helpers 0x29B40 / 0x29BF0 (gamemodes_013) are common; what follows differs per class.
class CModeCOnline : public CB3GameMode
{
public:
    // esc56: 0x29B40 and 0x29BF0 are this base's own slot 0 / OnQuit overrides. Every concrete online mode
    // overrides both slots again and calls these qualified, so the base vtable is dead (neither address
    // appears in the XBE) but they stay virtual: thiscall (R1), this=ECX, as in the game.
    virtual void V00();                                 // 0x29B40 (ResetState)
    virtual void OnQuit();                              // 0x29BF0
    void ResetState() { CModeCOnline::V00(); }
    void Func_29BF0() { CModeCOnline::OnQuit(); }
    bool Func_2A140();                                  // 0x2A140 (this=EAX): stamps m_54, tells the session
    void Func_2A160();                                  // 0x2A160 (this=EAX): clears m_51, tells the session
    bool Func_2A580();                                  // 0x2A580 (this=ESI): refreshes m_58 from the lobby, returns false
    bool Func_2B2B0();                                  // 0x2B2B0 (this=EAX): leaves to the front end if m_5d
    virtual bool V25(int kind, CCarEntity *a, CCarEntity *b, int d);  // 0x29F30 (ret 0x10; slot 25 of the online modes)
    virtual void V23(CRacer *a, CRacer *b);             // 0x29DF0 (ret 8; slot 23 of the online modes)
    bool Func_2A060(bool a, bool b);                    // 0x2A060 (this=ESI, a=AL, b on the stack, ret 4)
    void Func_2AC30();                                  // 0x2AC30 (this=ESI): picks the lobby slot 0 player
    // Shared slot bodies of the five online group C modes (gameobj).
    virtual int  V36();                 // 0x000155E0: 7 (also 0x3A99A8 slot 10, ICF)
    virtual unsigned char SlotActive(int i);    // 0x000155B0: 0 (ret 4)
    virtual void V54();                 // 0x00015670: m_49 = true
    virtual void V55();                 // 0x00015680: m_4a = true
    // 0x29D30 (shared by 0x3A9280, 0x3A9528, 0x3A98A0, 0x3A9EA0 as slot 20; ret 4): the car's racer
    // is done with its boost level.
    virtual void V20(CCarEntity *car);

    virtual void V28();                                 // 0x2A040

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

// q31x: the slots 0x3A9280, 0x3A9EA0, 0x3A9528 and 0x3AA240 have in common; 0x3A98A0 overrides all four (its own state is at +0x68).
class CModeCRun : public CModeCOnline
{
public:
    virtual void V00();                                 // 0x27D40
    virtual void V03();                                 // 0x28D70
    virtual void V05();                                 // 0x28240
    virtual void V32(int a, int b);                     // 0x298D0

    int   m_state;                                      // +0x60
};

// q31x: the slots 0x3A9280, 0x3A9EA0 and 0x3A98A0 have in common (0x3A9528 and 0x3AA240 keep the base's 27 and 57).
// Slot 27 sets every racer's +0x13A0 to 30 before the base reset.
class CModeCRacing : public CModeCRun
{
public:
    virtual void ResetForRace();                        // 0x28900
    virtual void OnRacerResult(CRacer *racer, const CRaceResult *result);   // 0x2BFE0
    virtual void GetQueryValue(int unused, const CModeQuery *query, int *out);  // 0x2BF70
    virtual int  Slot11() { return 1; }                 // folded into 0x1E8760 in the game
    virtual bool V45() { return true; }                 // folded into 0x29800
};

// 0x3A9280 / 0x3A9EA0: a state machine in m_state and per-mode flags.
class CModeCStates : public CModeCRacing
{
public:
    virtual void V04();                                 // 0x281C0
    virtual bool V33(int id);                           // 0x287F0
    virtual int V58();                                  // 0x000156C0: m_68 (slot 58 of both; gameobj)
    virtual void V59(int value);                        // 0x000156F0: m_68 += value (gameobj)
    virtual bool V42() { return true; }
    virtual bool V48() { return true; }

    int   m_64;                                         // +0x64
    int   m_68;                                         // +0x68
    bool  m_6c, m_6d, m_6e, m_6f, m_70, m_71, m_72, m_73;   // +0x6C..+0x73
};
typedef char CheckSize_CModeCStates[sizeof(CModeCStates) == 0x74 ? 1 : -1];

// 0x3A9528 and 0x3AA240: a state in m_state (+0x60) and their own data after it. The first
// overrides (slots 7, 50, 51) are shared by both.
class CModeCStated : public CModeCRun
{
public:
    virtual void OnQuit();                              // 0x28E30
    virtual void V50(int selected, unsigned char flags);    // 0x2B0D0
    virtual void V51();                                 // 0x2A050
    virtual void V04();                                 // 0x29AE0
    virtual void OnRacerResult(CRacer *racer, const CRaceResult *result);   // q31x: folded into 0x24940 (C_vt_003A9048's)
};

// States of the C_vt_003A9528 mode's state machine (m_state, +0x60).
enum ModeFlowState
{
    MODE_STATE_START = 0,
    MODE_STATE_MUSIC_UP = 1,
    MODE_STATE_NET_CLOCK = 2,
    MODE_STATE_SYNC_OWNER = 3,
    MODE_STATE_SYNC_GUEST = 4,
    MODE_STATE_LOBBY_IDLE = 5,
    MODE_STATE_RACING = 6,
    MODE_STATE_FRONT_END_READY = 7,
    MODE_STATE_DONE = 8
};

class C_vt_003A9528 : public CModeCStated
{
public:
    virtual bool V01();                                 // 0x29920
    virtual void V02();                                 // 0x29970 (the mode's state machine; p46_hot)
    virtual int  Slot13();                              // 0x00015690: 16 (gameobj)
    virtual int  V10() { return 3; }                    // q31x: folded into 0x17740, 0x1F30D0, 0x1E8760, 0x24B90
    virtual int  Slot11() { return 4; }
    virtual int  V12() { return 1; }
    virtual int  V37() { return 0; }
    char  m_pad64[0x74 - 0x64];
};

class C_vt_003AA240 : public CModeCStated
{
public:
    virtual bool V01();                                 // 0x28950
    virtual void V02();                                 // 0x289D0 (the mode's state machine; p45_hot)
    virtual void ResetForRace();                        // 0x29140 (slot 27)
    virtual int  V10();                                 // 0x297E0 (returns 9)
    virtual int  Slot11();                              // 0x297F0 (returns 5)
    virtual int  Slot13();                              // 0x000156A0: 17 (gameobj)
    virtual void V30(CRacer *racer);                    // 0x28FD0
    virtual void V31(CRacer *racer, int event);         // 0x29780 (ret 8)
    virtual void DrainBoost(CRacer *racer, int unused, int reason);    // 0x29810
    virtual void V19(CCarEntity *car);                  // 0x28FF0
    virtual int  Slot60(int value);                     // 0x29830
    virtual bool V25(int kind, CCarEntity *a, CCarEntity *b, int d);    // 0x28E50 (ret 0x10)
    virtual void V20(CCarEntity *car);                  // 0x29080 (ret 4)
    virtual void V29(CRacer *racer);                    // 0x28F10 (ret 4)
    virtual void V23(CRacer *a, CRacer *b);             // 0x296C0 (ret 8)
    virtual int  V12() { return 3; }                    // q31x: folded into 0x17740, 0x29800, 0x271E0
    virtual bool V35() { return true; }
    virtual int  V37() { return 2; }
    virtual bool Slot44() { return true; }

    float m_64[6];                                      // +0x64 (100.0 at start)
    int   m_7c;                                         // +0x7C
    int   m_80;                                         // +0x80
};

class C_vt_003A9280 : public CModeCStates     // g_game+0x2DED0
{
public:
    virtual bool V01();                                 // 0x27D50
    virtual void V02();                                 // 0x27DE0 (the mode's state machine)
    virtual void OnQuit();                              // 0x28250
    virtual void V32(int a, int b);                     // 0x283A0
    virtual void V49(int a, int b);                     // 0x282F0
    virtual void V50(int a, unsigned char flags);       // 0x282A0
    virtual void V51();                                 // 0x28300
    virtual bool V52();                                 // 0x28310
    virtual bool Slot63();                              // 0x28440
    virtual int  V10();                                 // 0x00015640: 15 (also 0x3A93E8/0x3A9650 slot 13, ICF; gameobj)
    virtual int  Slot13();                              // 0x000156D0: 19 (gameobj)
    virtual int  V62();                                 // 0x000156E0: m_64 (gameobj)
    virtual int  V37() { return 4; }                    // q31x: folded into 0x1F30D0, 0x29800
    virtual bool V40() { return true; }
};

class C_vt_003A9EA0 : public CModeCStates   // g_game+0x2DE5C
{
public:
    virtual bool V01();                                 // 0x28450
    virtual void V02();                                 // 0x284E0 (the mode's state machine)
    virtual void OnQuit();                              // 0x287A0
    virtual int  Slot13() { return 18; }                // q31x: folded into 0x156B0, 0x297F0, 0x29800
    virtual int  V37() { return 5; }
    virtual bool V39() { return true; }
    virtual void V49(int a, int b);                     // 0x28840
    virtual void V50(int a, unsigned char flags);       // 0x28850
    virtual void V51();                                 // 0x28890
    virtual bool V52();                                 // 0x288A0
    virtual bool Slot63();                              // 0x28940
    virtual int  V10();                                 // 0x00015630: 13 (also 0x3A9C40 slot 13, ICF; gameobj)
};

class C_vt_003A98A0 : public CModeCRacing   // g_game+0x2DF44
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
    virtual int  Slot13();                              // 0x00015700: 20 (gameobj)
    virtual int  V58();                                 // 0x00015720: m_70 (gameobj)
    virtual void V59(int value);                        // 0x00015730: m_70 += value (gameobj)
    virtual bool V61();                                 // 0x00015740: m_11e (gameobj)
    virtual int  V62();                                 // 0x00015710: m_6c (gameobj)
    // 0x2BCB0 (slot 17; p29_gm): the status line for the lobby state.
    virtual const unsigned short *V17();
    virtual int  V37() { return 3; }                    // q31x: folded into 0x17740, 0x29800
    virtual bool V38() { return true; }

    // +0x60: CModeCRun's m_state holds the lock taken in the status table here
    int   m_64;                                         // +0x64
    int   m_state;                                      // +0x68 (this mode's own state; hides the base's)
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
#define g_racerSlots IN_OBJECT(g_world, 0x3c980, CRacerSlot (*)[])  // 0x0064B380

// g_frameTime / g_worldTime: include/debug/entitymgr.h (the 0x60EA00 object).

#endif

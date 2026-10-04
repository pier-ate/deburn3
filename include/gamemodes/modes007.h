// Game-mode rule classes of src/gamemodes/gamemodes_007.cpp (config/tu_split.csv tu 39,
// 0x243D0-0x27CC0): the small overrides of the vtables 0x3A9048 / 0x3A9170 / 0x3A9B18 / 0x3A9D50.
// Names are placeholders.
#ifndef GAMEMODES_MODES007_H
#define GAMEMODES_MODES007_H

#include "gamemodes/gamemode.h"
#include "gamemodes/modec.h"

// A task object (CLink::owner) seen as data: +0x04 is its mode/state number.
struct CTaskView
{
    void *vptr;
    int   m_state;                      // +0x04
};

// 0x00197920 (progress=ECX, arg=EDX, no stack arguments). A CRaceProgress member in the game
// (not decompiled); declared as the equivalent __fastcall function.
void __fastcall Func_197920(CRaceProgress *progress, int arg);

// One of the two per-player trigger slots (0x10 bytes) of the modes at +0x20.
struct SModeSlot
{
    struct CRacer *target;              // +0x00
    float          time;                // +0x04 (-1 = unset)
    int            player;              // +0x08 local player index
    bool           armed;               // +0x0C
    bool           m_0d;                // +0x0D
    bool           active;              // +0x0E
    bool           m_0f;                // +0x0F
    void Release();                     // 0x000279C0 (this=EDX)
    bool Check();                       // 0x00027A60 (this=EDX)
    void Activate();                    // 0x00027920 (this=ESI)
    void Func_27AD0();                  // 0x00027AD0 (this=ESI; per-frame slot update; not decompiled)
};

extern int g_60EA24;                    // 0x0060EA24
extern char g_64ACE8[];                 // 0x0064ACE8 (placeholder; passed to 0x10DCA0)
extern char g_463C78[];                 // 0x00463C78 (placeholder; passed to 0x61FC0)
struct CSlotCar;
// 0x0010DCA0 (two zero ints in ESI/EDI, three stack arguments, ret 0xC; src/vehicle/crashprops.cpp).
void __stdcall Func_10DCA0(void *table, CSlotCar *car, int slot, int zeroB, int zeroA);   // zeroA=ESI, zeroB=EDI
// 0x00061FC0 (one stack argument, ret 4; src/frontend/loadscreen.cpp).
void __stdcall Func_61FC0(const void *request);
extern bool g_752D81;                   // 0x00752D81 (cleared by the 0x3A9170 mode start)
extern CVec4 g_40ADF0;                  // 0x0040ADF0 (0,1,0,0)
extern int   g_3C84B4[3];                // 0x003C84B4 (2/4/6; 0x25AB0 overwrites them with the lap source's tuning, truncated)
extern float g_3C84A8[3];               // 0x003C84A8 (100/80/70; the lap source's +0x3A8/+0x3A4/+0x3A0 are copied in by 0x24A40)
struct CCarMgr;
// 0x00111750 (g_carMgr=ESI, racer=EBX, two stack arguments: other, 0; ret 8; returns the slot car; not decompiled).
CSlotCar *__stdcall Func_111750(CRacer *racer, CCarMgr *mgr, CRacer *other, int zero);

// Shared layout of the modes that use the +0x20 slot pair (0x3A9048, 0x3A9B18, 0x3A9770, ...).
class CModeSlots : public CGameModeB
{
public:
    bool ResetSlots();                  // 0x000276C0 (this=ECX)
    bool ResetSlotsAndFlag();           // 0x00027670 (this=ECX; also sets m_05)
    void Func_27700();                  // 0x00027700 (this=ECX; updates both slots, then resets the front end after 300 s idle)
    void Func_273F0(CRacer *a, CRacer *b);  // 0x000273F0 (this=ECX, ret 8; slot 23 of 0x3A9770/0x3A9D50/0x3A9FB8; not decompiled)
    // Shared slot bodies of 0x3A9048/0x3A9770/0x3A99A8/0x3A9B18/0x3A9D50/0x3A9FB8 (formerly CModeStubsB/C).
    void ClearState();                  // 0x000247C0 slots 4 and 5: m_04, m_40, m_05 cleared (gamemodes_007)
    bool Is40Eq2();                     // 0x000155D0 slot 66 (gameobj)
    SModeSlot m_slots[2];               // +0x20
    int   m_40;                         // +0x40
    char  m_pad44;
    bool  m_45;                         // +0x45
    bool  m_46;                         // +0x46
    char  m_pad47;
    float m_48;                         // +0x48
};

class C_vt_003A9048 : public CModeSlots
{
public:
    virtual bool V01();                                                     // 0x24770
    virtual void OnQuit();                                                  // 0x24800 (slot 7)
    virtual bool V09();                                                     // 0x248F0
    virtual void ResetForRace();                                            // 0x24A40 (slot 27)
    void OnV20(CRacer *racer);                                              // 0x24960 (slot 20, ret 4)
    void OnV23(CRacer *a, CRacer *b);                                       // 0x26B90 (slot 23, jmp 0x278B0)
    void OnRaceEvent(CRacer *a, CRacer *b);                                 // 0x278B0 (ret 8)
    virtual void OnRacerResult(CRacer *racer, const CRaceResult *result);   // 0x24940 (slot 18)
    virtual int  V10();                                                     // 0x24B60
    virtual int  Slot13();                                                  // 0x247D0
    bool OnV53();                                                           // 0x24B20 (slot 53)
    void OnV21(CRacer *racer, int arg);                                     // 0x273D0 (slot 21, ret 8)
    virtual void V03();                                                     // 0x277E0 (shared with 0x3A9170/0x3A93E8/0x3A9650)
    void OnV26(CRacer *unused);                                             // 0x249D0 (slot 26, ret 4)
    bool Slot25False(int a, int b, int c, int d);                           // 0x000249C0 (slot 25, ret 0x10)
    float BoostEarnScale3();                                                // 0x00024B50 (slot 43: 3.0)
};

class C_vt_003A9170 : public CGameMode
{
public:
    virtual void V06();                                 // 0x269A0
    virtual void OnQuit();                              // 0x268D0 (slot 7)
    void OnV21(CRacer *racer, CRacer *other);           // 0x26A70 (slot 21, ret 8)
    virtual bool V09();                                 // 0x26A30
    virtual int  Slot13();                              // 0x268A0
    virtual void ResetForRace();                        // 0x26BD0 (slot 27)
    void OnV20(CRacer *racer);                          // 0x26B50 (slot 20, ret 4)
    virtual bool V33(int id);                           // 0x269D0 (slot 33, ret 4)
    virtual bool V01();                                 // 0x25FD0 (slot 1)
    void Func_26C20();                                  // 0x26C20 (this=ECX; only caller 0x675F5 with ECX = g_session+0x1B8)
    // Shared by the family 0x3A9170/0x3A93E8/0x3A9650/0x3A9C40/0x3AA130 (formerly CModeStubsB/C);
    // non-virtual until the base slots get these signatures (MERGE ITEM).
    void ClearM51M40();                                 // 0x00025FC0 slot 0
    void ClearM51M40M05();                              // 0x00026890 slot 4
    bool GetM51();                                      // 0x00026B40 slot 8
    bool Slot25True(int a, int b, int c, int d);        // 0x00026BA0 slot 25 (ret 0x10)
    bool Is40Eq4();                                     // 0x00026C10 slot 63
    bool Is40Eq3();                                     // 0x000155F0 slot 66 (gameobj)
    int  Ret10();                                       // 0x000269C0 slot 10 (also 0x3A9650)

    char  m_pad20[0x40 - 0x20];
    int   m_40;                                         // +0x40
    float m_44;                                         // +0x44
    char  m_pad48[0x50 - 0x48];
    bool  m_50;                                         // +0x50
    bool  m_51;                                         // +0x51
    bool  m_52;                                         // +0x52
};

class C_vt_003A9B18 : public CModeSlots
{
public:
    virtual bool V01();                                 // 0x243D0
    virtual bool V09();                                 // 0x271F0
    virtual int  Slot13();                              // 0x25930
    bool Func_26CC0();                                  // 0x26CC0 (this=ECX)
    int  Ret8();                                        // 0x00015660 slot 10 (gameobj)

    bool  m_4c;                                         // +0x4C
    bool  m_4d;                                         // +0x4D
};

// 0x3A9770 / 0x3A9FB8
class C_vt_003A9770 : public CModeSlots
{
public:
    virtual int Slot13();                               // 0x27170
};

// 0x3A99A8 (slots 23/25/29/33; slots 23/25/29 are shared with 0x3A9B18 by ICF). Placeholder name.
class C_vt_003A99A8 : public CModeSlots
{
public:
    virtual void ResetForRace();                        // 0x25AB0 (slot 27; shared with 0x3A9B18)
    virtual void OnRacerResult(CRacer *racer, const CRaceResult *result);   // 0x27250 (slot 18, ret 8; shared with 0x3A9B18/0x3A9770/0x3A9D50)
    virtual void V19(CCarEntity *car);                  // 0x25850 (slot 19, ret 4)
    void OnV23(CRacer *a, CRacer *b);                   // 0x25A30 (slot 23, ret 8)
    bool OnV25(int kind, CRacer *a, CRacer *b, CRacer *c);  // 0x25970 (slot 25, ret 0x10)
    void OnV29(CRacer *racer);                          // 0x25C50 (slot 29, ret 4)
    // 0x00025040 slot 1: sets 0x3A9B18's +0x4C/+0x4D flags, then tail-calls its 0x26CC0 (the two
    // classes share slots by ICF; probably one derives from the other).
    bool StartViaB18();
    bool OnV33(int id);                                 // 0x25F40 (slot 33, ret 4)
    void Func_25CC0(CRacer *racer, CRacer *other);      // 0x25CC0 (this=ECX, racer=EAX, other on the stack, ret 4; not decompiled)
    bool Func_27500(int kind, CRacer *a, CRacer *b, CRacer *c); // 0x27500 (this=ECX, ret 0x10; not decompiled)

    bool  m_4c;                                         // +0x4C
    bool  m_4d;                                         // +0x4D
};

class C_vt_003A9D50 : public CGameMode
{
public:
    virtual void ResetForRace();                        // 0x24DF0 (slot 27)
    char  m_pad20[0x4C - 0x20];
    int   m_4c;                                         // +0x4C
    virtual bool V33(int id);                           // 0x24EE0 (slot 33, ret 4)
    void OnV26(CRacer *racer);                          // 0x24E30 (slot 26, ret 4)
    void Func_24F10(CRacer *racer);                     // 0x24F10 (this=EAX, ret 4; not decompiled)
};

// A view of CGameMode's vtable whose slot 66 returns bool (gamemode.h declares V66 as void, but the
// game tests AL after the call, e.g. 0x277E0). Cast with ModeIface66().
class CModeIface66 : public CModeIface
{
public:
    virtual void Slot38();
    virtual void Slot39();
    virtual void Slot40();
    virtual void Slot41();
    virtual void Slot42();
    virtual void Slot43();
    virtual void Slot44();
    virtual void Slot45();
    virtual void Slot46();
    virtual void Slot47();
    virtual void Slot48();
    virtual void Slot49();
    virtual void Slot50b();   // CModeIface's names/signatures for 38-59 (p43_hot): override, don't append
    virtual void Slot51b();
    virtual void Slot52();
    virtual void Slot53();
    virtual void Slot54();
    virtual void Slot55();
    virtual void Slot56();
    virtual void Slot57();
    virtual void Slot58();
    virtual void Slot59(int value);
    virtual void Slot60();
    virtual void Slot61();
    virtual void Slot62();
    virtual void Slot63();
    virtual void Slot64();
    virtual void Slot65();
    virtual bool Slot66();                                      // slot 66 (+0x108)
};
inline CModeIface66 &ModeIface66(CGameMode *m) { return *reinterpret_cast<CModeIface66 *>(m); }

#endif

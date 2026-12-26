// Game-mode rule classes of src/gamemodes/gamemodes_007.cpp (config/tu_split.csv tu 39,
// 0x243D0-0x27CC0): the small overrides of the vtables 0x3A9048 / 0x3A9170 / 0x3A9B18 / 0x3A9D50.
// Names are placeholders.
#ifndef GAMEMODES_MODES007_H
#define GAMEMODES_MODES007_H

#include "core/inobject.h"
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

#define g_60EA24 IN_OBJECT(g_world, 0x24, int *)  // 0x0060EA24
#define g_64ACE8 IN_OBJECT(g_world, 0x3c2e8, char (*)[])  // 0x0064ACE8 (placeholder; passed to 0x10DCA0)
extern struct CFrontEndRequest g_frontEndRequest;  // 0x00463C78
#define g_463C78 IN_OBJECT(g_frontEndRequest, 0, char (*)[])  // 0x00463C78 (placeholder; passed to 0x61FC0)
struct CSlotCar;
// 0x0010DCA0 (two zero ints in ESI/EDI, three stack arguments, ret 0xC; src/vehicle/crashprops.cpp).
void __stdcall Func_10DCA0(void *table, CSlotCar *car, int slot, int zeroB, int zeroA);   // zeroA=ESI, zeroB=EDI
// esc685 (esc568 wrapper, a plain function): for callers that hold an aligned (CVec4 / CMatrix) frame. Called from
// such a body directly, the whole-program link re-homes Func_10DCA0's ESI and the EBX `this` of the function it
// forwards to (CSlotCar::Func_10DD20 0x10DD20) on the stack (sublinks: surfaces, score, playercarrumble,
// net/C_vt_003AC6E8, fx/C_vt_003B122C each alone with crashprops).
static __forceinline void CrashStartCall(void *table, void *car, int slot, int zeroB, int zeroA)
{
    Func_10DCA0(table, (CSlotCar *)car, slot, zeroB, zeroA);
}
// 0x00061FC0 (one stack argument, ret 4; src/frontend/loadscreen.cpp).
void __stdcall Func_61FC0(const void *request);
#define g_752D81 IN_OBJECT(g_world, 0x144381, bool *)  // 0x00752D81 (cleared by the 0x3A9170 mode start)
#include "core/vec4init.h"
extern const CVec4F kPartAxisY;  // 0x0040ADF0 (0,1,0,0)
extern int   g_3C84B4[3];                // 0x003C84B4 (2/4/6; 0x25AB0 overwrites them with the lap source's tuning, truncated)
extern float g_3C84A8[3];               // 0x003C84A8 (100/80/70; the lap source's +0x3A8/+0x3A4/+0x3A0 are copied in by 0x24A40)
struct CCarMgr;
// 0x00111750 (g_carMgr=ESI, racer=EBX, two stack arguments: other, 0; ret 8; returns the slot car; not decompiled).
CSlotCar *__stdcall Func_111750(CCarMgr *mgr, CRacer *other, CRacer *racer, int zero);

// esc680: the slot-pair base's own slot 23, 0x278B0 (esc56's dead base-class virtual). Both slot-23 overrides of the
// family call it qualified: 0x26B90 (six vtables) is a bare `jmp 0x278B0`, 0x273F0 (three vtables) calls it first.
// Its address is nowhere in the XBE (the base vtable is discarded), but being virtual it keeps thiscall (this=ECX,
// a/b on the stack, ret 8), which is what lets 0x26B90 be a tail jump; as the plain member OnRaceEvent the
// whole-program link gave it regs[eax ebx edi]. It owns the +0x20 slot pair it reads.
class CModeSlotsBase : public CGameModeB
{
public:
    virtual void V23(CRacer *a, CRacer *b); // 0x000278B0 (ret 8)
    SModeSlot m_slots[2];               // +0x20
    int   m_40;                         // +0x40
    char  m_pad44;
    bool  m_45;                         // +0x45
    bool  m_46;                         // +0x46
    char  m_pad47;
    float m_48;                         // +0x48
};

// Shared layout of the modes that use the +0x20 slot pair (0x3A9048, 0x3A9B18, 0x3A9770, ...).
class CModeSlots : public CModeSlotsBase
{
public:
    // esc56: 0x276C0 and 0x27700 are this base's own slot 9 / slot 2 overrides. Every concrete mode overrides
    // both slots again and calls these qualified (V09 0x248F0/0x271F0, V02 0x25050/0x26050/0x26D30), so the
    // base vtable is dead (neither address is in the XBE) but they stay virtual: thiscall (R1), this=ECX.
    virtual bool V09();                 // 0x000276C0 (ResetSlots)
    virtual void V02();                 // 0x00027700 (updates both slots, then resets the front end after 300 s idle)
    bool ResetSlots() { return CModeSlots::V09(); }
    void Func_27700() { CModeSlots::V02(); }
    // p562: 0x27670 is this base's own slot 1 (V01), called qualified by the V01 of 0x3A9048 (0x24770),
    // 0x3A9170-family (0x25FD0) and 0x3A9B18-family (0x26CC0); the base vtable is dead.
    virtual bool V01();                 // 0x00027670 (this=ECX; resets both slots, also sets m_05)
    bool ResetSlotsAndFlag() { return CModeSlots::V01(); }
    virtual void V23(CRacer *a, CRacer *b); // 0x000273F0 (ret 8; slot 23 of 0x3A9770/0x3A9D50/0x3A9FB8)
    // Shared slot bodies of 0x3A9048/0x3A9770/0x3A99A8/0x3A9B18/0x3A9D50/0x3A9FB8 (formerly CModeStubsB/C).
    virtual void V04();                 // 0x000247C0: m_04, m_40, m_05 cleared (also slot 5, ICF; gamemodes_007)
    virtual bool V66();                 // 0x000155D0: m_40 == 2 (gameobj)
};

class C_vt_003A9048 : public CModeSlots
{
public:
    virtual bool V01();                                                     // 0x24770
    virtual void OnQuit();                                                  // 0x24800 (slot 7)
    virtual bool V09();                                                     // 0x248F0
    virtual void ResetForRace();                                            // 0x24A40 (slot 27)
    virtual void V20(CCarEntity *car);                                      // 0x24960 (slot 20, ret 4)
    virtual void V23(CRacer *a, CRacer *b);                                 // 0x26B90 (slot 23, jmp 0x278B0 = CModeSlotsBase::V23)
    virtual void OnRacerResult(CRacer *racer, const CRaceResult *result);   // 0x24940 (slot 18)
    virtual int  V10();                                                     // 0x24B60
    virtual int  Slot13();                                                  // 0x247D0
    virtual bool V53();                                                     // 0x24B20 (slot 53)
    virtual void V21(CRacer *racer, int arg);                               // 0x273D0 (slot 21, ret 8)
    virtual void V03();                                                     // 0x277E0 (shared with 0x3A9170/0x3A93E8/0x3A9650)
    virtual void V26(CRacer *unused);                                       // 0x249D0 (slot 26, ret 4)
    virtual bool V25(int kind, CCarEntity *a, CCarEntity *b, int d);        // 0x000249C0 (false, ret 0x10)
    virtual float GetBoostEarnScale();                                      // 0x00024B50 (slot 43: 3.0)
    virtual int  V15();                                                     // 0x000156B0: 18 (also 0x3A9EA0 slot 13, ICF; gameobj)
    virtual void V00();                                                     // 0x00024750 (slot 0: slots, flags and m_40 reset)
};

class C_vt_003A9170 : public CB3GameMode
{
public:
    virtual void V06();                                 // 0x269A0
    virtual void OnQuit();                              // 0x268D0 (slot 7)
    void OnV21(CRacer *racer, CRacer *other);           // 0x26A70 (slot 21, ret 8)
    virtual bool V09();                                 // 0x26A30
    virtual int  Slot13();                              // 0x268A0
    virtual void ResetForRace();                        // 0x26BD0 (slot 27)
    virtual void V20(CCarEntity *car);                  // 0x26B50 (slot 20, ret 4)
    virtual bool V33(int id);                           // 0x269D0 (slot 33, ret 4)
    virtual bool V01();                                 // 0x25FD0 (slot 1)
    void Func_26C20();                                  // 0x26C20 (this=ECX; only caller 0x675F5 with ECX = g_session+0x1B8)
    // Shared by the family 0x3A9170/0x3A93E8/0x3A9650/0x3A9C40/0x3AA130.
    virtual void V00();                                 // 0x00025FC0: m_51, m_40 cleared
    virtual void V04();                                 // 0x00026890: m_51, m_40, m_05 cleared
    virtual bool V08();                                 // 0x00026B40: m_51
    virtual bool V25(int kind, CCarEntity *a, CCarEntity *b, int d);    // 0x00026BA0 (true, ret 0x10)
    virtual bool Slot63();                              // 0x00026C10: m_40 == 4
    virtual bool V66();                                 // 0x000155F0: m_40 == 3 (gameobj)
    virtual bool V41();                                 // 0x00015610: m_40 is 1 or 4 (gameobj)
    virtual int  V10();                                 // 0x000269C0: 10 (also 0x3A9650)
    virtual void GetQueryValue(int unused, const CModeQuery *query, int *out);   // 0x26BB0 (slot 57, ret 0xC; also 0x3A93E8/0x3A9650/0x3A9C40)

    virtual void V02();                                 // 0x00026050 (slot 2; shared with 0x3A93E8/0x3A9650/0x3A9C40)

    char  m_pad20[0x40 - 0x20];
    int   m_40;                                         // +0x40
    float m_44;                                         // +0x44
    float m_48;                                         // +0x48
    char  m_pad4c[0x50 - 0x4c];
    bool  m_50;                                         // +0x50
    bool  m_51;                                         // +0x51
    bool  m_52;                                         // +0x52
    bool  m_53;                                         // +0x53
    bool  m_54;                                         // +0x54
};

class C_vt_003A9B18 : public CModeSlots
{
public:
    virtual bool V01();                                 // 0x243D0
    virtual bool V09();                                 // 0x271F0
    virtual int  Slot13();                              // 0x25930
    bool Func_26CC0();                                  // 0x26CC0 (this=ECX)
    virtual int  V10();                                 // 0x00015660: 8 (gameobj)
    virtual void V67();                                 // 0x24400 (slot 67; calls the 0x3A99A8 slot 67, 0x25500, on the same object)
    virtual void GetQueryValue(int unused, const CModeQuery *query, int *out);   // 0x25FB0 (slot 57, ret 0xC; also 0x3A99A8 by ICF)

    bool  m_4c;                                         // +0x4C
    bool  m_4d;                                         // +0x4D
};

// 0x3A9770 / 0x3A9FB8
class C_vt_003A9770 : public CModeSlots
{
public:
    virtual int Slot13();                               // 0x27170
    virtual void V00();                                 // 0x00026CA0 (slot 0; also 0x3A99A8/0x3A9B18/0x3A9D50)
    virtual int Slot11();                               // 0x000271E0: 2 (ICF: 0x3A9D50/0x3A9FB8 slot 11, 0x3A99A8/0x3A9B18 slot 16, 0x3A9048 slot 12, 0x3AA240 slot 37)
};

// 0x3A99A8 (slots 23/25/29/33; slots 23/25/29 are shared with 0x3A9B18 by ICF). Placeholder name.
class C_vt_003A99A8 : public CModeSlots
{
public:
    virtual void ResetForRace();                        // 0x25AB0 (slot 27; shared with 0x3A9B18)
    virtual void OnRacerResult(CRacer *racer, const CRaceResult *result);   // 0x27250 (slot 18, ret 8; shared with 0x3A9B18/0x3A9770/0x3A9D50)
    virtual void V19(CCarEntity *car);                  // 0x25850 (slot 19, ret 4)
    virtual void V23(CRacer *a, CRacer *b);             // 0x25A30 (slot 23, ret 8)
    bool OnV25(int kind, CRacer *a, CRacer *b, CRacer *c);  // 0x25970 (slot 25, ret 0x10)
    virtual void V29(CRacer *racer);                    // 0x25C50 (slot 29, ret 4)
    // 0x00025040 slot 1: sets 0x3A9B18's +0x4C/+0x4D flags, then tail-calls its 0x26CC0 (the two
    // classes share slots by ICF; probably one derives from the other).
    virtual bool V01();
    virtual void V02();                                 // 0x25050 (slot 2; shared with 0x3A9B18)
    virtual bool V33(int id);                           // 0x25F40 (slot 33, ret 4)
    void Func_25CC0(CRacer *racer, CRacer *other);      // 0x25CC0 (this=ECX, racer=EAX, other on the stack, ret 4; not decompiled)
    bool Func_27500(int kind, CRacer *a, CRacer *b, CRacer *c); // 0x27500 (this=ECX, ret 0x10; not decompiled)
    // 0x25500 (slot 67): every remote (AI) racer that is not out gets released/refilled on a timer
    // against the local racer it is racing; the per-slot timers live at this+0x50.
    virtual void V67();

    bool  m_4c;                                         // +0x4C
    bool  m_4d;                                         // +0x4D
};

class C_vt_003A9D50 : public CB3GameMode
{
public:
    virtual void ResetForRace();                        // 0x24DF0 (slot 27)
    virtual void V02();                                 // 0x24BB0 (slot 2; ends in a tail call of Func_26D30)
    void Func_26D30();                                  // 0x26D30 (this=ECX; slot 2 of 0x3A9048/0x3A9770/0x3A9FB8; not decompiled)
    char  m_pad20[0x4C - 0x20];
    int   m_4c;                                         // +0x4C
    virtual bool V33(int id);                           // 0x24EE0 (slot 33, ret 4)
    virtual void V26(CRacer *racer);                    // 0x24E30 (slot 26, ret 4)
    void Func_24F10(CRacer *racer);                     // 0x24F10 (this=EAX, ret 4; not decompiled)
};

// 0x001714F0 (value=EAX, carField=ECX, driver=ESI: an AI driver, a racer-shaped object; not decompiled).
// Sets the driver's +0x18D0 to `value`. Lives in src/ai/C_vt_003B1204.cpp.
void Func_1714F0(int value, void *carField, CRacer *driver);

#endif

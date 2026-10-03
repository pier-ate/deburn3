// Game-mode rule classes of src/gamemodes/gamemodes_007.cpp (config/tu_split.csv tu 39,
// 0x243D0-0x27CC0): the small overrides of the vtables 0x3A9048 / 0x3A9170 / 0x3A9B18 / 0x3A9D50.
// Names are placeholders.
#ifndef GAMEMODES_MODES007_H
#define GAMEMODES_MODES007_H

#include "gamemodes/gamemode.h"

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
};

extern int g_60EA24;                    // 0x0060EA24

// Shared layout of the modes that use the +0x20 slot pair (0x3A9048, 0x3A9B18, 0x3A9770, ...).
class CModeSlots : public CGameModeB
{
public:
    bool ResetSlots();                  // 0x000276C0 (this=ECX)
    bool ResetSlotsAndFlag();           // 0x00027670 (this=ECX; also sets m_05)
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
    virtual bool V09();                                                     // 0x248F0
    void OnV20(CRacer *racer);                                              // 0x24960 (slot 20, ret 4)
    void OnRaceEvent(CRacer *a, CRacer *b);                                 // 0x278B0 (ret 8)
    virtual void OnRacerResult(CRacer *racer, const CRaceResult *result);   // 0x24940 (slot 18)
    virtual int  V10();                                                     // 0x24B60
    virtual int  Slot13();                                                  // 0x247D0
    bool OnV53();                                                           // 0x24B20 (slot 53)
    void OnV21(CRacer *racer, int arg);                                     // 0x273D0 (slot 21, ret 8)
};

class C_vt_003A9170 : public CGameMode
{
public:
    virtual void V06();                                 // 0x269A0
    virtual bool V09();                                 // 0x26A30
    virtual int  Slot13();                              // 0x268A0
    virtual void ResetForRace();                        // 0x26BD0 (slot 27)
    void OnV20(CRacer *racer);                          // 0x26B50 (slot 20, ret 4)
    virtual bool V33(int id);                           // 0x269D0 (slot 33, ret 4)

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

    bool  m_4c;                                         // +0x4C
    bool  m_4d;                                         // +0x4D
};

// 0x3A9770 / 0x3A9FB8
class C_vt_003A9770 : public CModeSlots
{
public:
    virtual int Slot13();                               // 0x27170
};

class C_vt_003A9D50 : public CGameMode
{
public:
    virtual void ResetForRace();                        // 0x24DF0 (slot 27)
    char  m_pad20[0x4C - 0x20];
    int   m_4c;                                         // +0x4C
    virtual bool V33(int id);                           // 0x24EE0 (slot 33, ret 4)
};

#endif

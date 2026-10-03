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

class C_vt_003A9048 : public CGameMode
{
public:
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

    char  m_pad20[0x40 - 0x20];
    int   m_40;                                         // +0x40
    char  m_pad44[0x50 - 0x44];
    bool  m_50;                                         // +0x50
    bool  m_51;                                         // +0x51
};

class C_vt_003A9B18 : public CGameModeB
{
public:
    virtual bool V01();                                 // 0x243D0
    bool Func_26CC0();                                  // 0x26CC0 (this=ECX; not decompiled)

    char  m_pad20[0x4C - 0x20];
    bool  m_4c;                                         // +0x4C
    bool  m_4d;                                         // +0x4D
};

class C_vt_003A9D50 : public CGameMode
{
public:
    virtual bool V33(int id);                           // 0x24EE0 (slot 33, ret 4)
};

#endif

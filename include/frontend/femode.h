// The front end's view of the F01 game-mode rules object (g_race.current->mode, CGameMode in
// include/gamemodes/gamemode.h), for the low slots that header doesn't declare yet. Names are
// placeholders; only the slots marked with a comment are known to be called from the front end.
// MERGE ITEM: fold these slots into CGameMode and drop this view.
#ifndef FRONTEND_FEMODE_H
#define FRONTEND_FEMODE_H

#include "game/raceobj.h"

class CFeModeView
{
public:
    virtual void V00();
    virtual void V01();
    virtual void V02();
    virtual void V03();
    virtual void V04();
    virtual void V05();
    virtual void V06();
    virtual void OnQuit();   // slot 7 (+0x1C)
    virtual void V08();
    virtual void V09();
    virtual void V10();
    virtual void V11();
    virtual void V12();
    virtual int Slot13();   // slot 13 (+0x34)
    virtual void V14();
    virtual void V15();
    virtual void V16();
    virtual void V17();
    virtual void V18();
    virtual void V19();
    virtual void V20();
    virtual void V21();
    virtual void V22();
    virtual void V23();
    virtual void V24();
    virtual void V25();
    virtual void V26();
    virtual void V27();
    virtual void V28();
    virtual void V29();
    virtual void V30();
    virtual void V31();
    virtual void V32();
    virtual void V33();
    virtual void V34();
    virtual void V35();
    virtual void V36();
    virtual void V37();
    virtual void V38();
    virtual void V39();
    virtual void V40();
    virtual void V41();
    virtual void V42();
    virtual void V43();
    virtual void V44();
    virtual void V45();
    virtual bool CanRestart();   // slot 46 (+0xB8)
};

inline CFeModeView *FeCurrentMode() { return (CFeModeView *)g_race.current->mode; }

extern bool g_fe_5A3759;                // 0x005A3759

#endif

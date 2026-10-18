// The menu-flow state C_vt_003AC150 (g_menuFlow+0x178, size 0x30) as the functions of
// src/frontend/flow/C_vt_003AC150.cpp see it: the online results step, which follows the game
// mode's replay/ghost type and shows a status mask on the screen at g_screenMgr+0xD28.
#ifndef FRONTEND_C_VT_003AC150_H
#define FRONTEND_C_VT_003AC150_H

#include "cg1/statemachine.h"
#include "frontend/menuflow.h"
#include "frontend/screenmgr.h"
#include "frontend/fescreen.h"
#include "game/raceobj.h"

// The game-mode rules object (g_game.current->mode, CB3GameMode in gamemodes/gamemode.h) with the
// slots this state uses typed. MERGE ITEM (gamemode.h owner): CB3GameMode declares V37, V38, V52,
// V54, V55 and V61 as placeholders returning void; slots 37, 38, 62 return int and 52, 61 bool.
class CFlowModeView
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual void V36();
    virtual int  ReplayType();          // slot 37 (+0x94): 3 and 4 are the online replay types
    virtual int  Slot38();              // slot 38 (+0x98)
    virtual void V39(); virtual void V40(); virtual void V41(); virtual void V42();
    virtual void V43(); virtual void V44(); virtual void V45(); virtual void V46();
    virtual void V47(); virtual void V48(); virtual void V49(); virtual void V50();
    virtual void V51();
    virtual bool Slot52();              // slot 52 (+0xD0)
    virtual void V53();
    virtual void Slot54();              // slot 54 (+0xD8)
    virtual void Slot55();              // slot 55 (+0xDC)
    virtual void V56(); virtual void V57(); virtual void V58(); virtual void V59();
    virtual void V60();
    virtual bool Slot61();              // slot 61 (+0xF4)
    virtual int  Slot62();              // slot 62 (+0xF8): compared with the lap count

    char pad004[0x73 - 4];
    bool m_flag73;                      // +0x73
};

// The class C_vt_003AC150 itself lives in menuflow.h (it is a member of CMenuFlow).

// 0x6B110: starts a step (kind 0..2: 2 enters step 1 with Enter0, the others Enter1); this in ECX,
// kind in EAX.
void FlowStartStep(int kind, C_vt_003AC150 *self);
// 0x6B200: tells the lobby to refresh ownership when the screen is online; returns a fixed mask.
unsigned __int64 FlowLobbyMask();

// 0x877D0 (screens_026): sets the status mask of a screen (screen=EAX, mask on the stack, ret 8).
// 0x89DC0 (screens_027): flag=AL, screen on the stack (ret 4). MERGE ITEMS: members of the screens.
void __stdcall ScreenSetMask(C_vt_003ABE3C *screen, unsigned __int64 mask);
// 0x89DC0 is C_vt_003ABE0C::Func_89DC0 (screenmgr.h, screens_027).
inline void ScreenRefresh(bool flag, C_vt_003ABE0C *screen) { screen->Func_89DC0(flag); }

// p49_hot (added): 0x6B130 (no arguments, leaf over the players); 0x88890 / 0x8B210 (mask=EAX, screen on the
// stack, ret 4; screens_026 / C_vt_003ABF04).
void Func_6B130();
bool __stdcall Func_88890(int mask, C_vt_003ABEA4 *screen);
bool __stdcall Func_8B210(int mask, C_vt_003ABF04 *screen);

// 0xFEEE0 (src/net/net_017.cpp)
bool NetAllPlayersFinished();

#endif

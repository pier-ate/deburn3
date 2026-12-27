// The menu-flow state CB3OnlineEndOfRaceState (g_menuFlow+0x178, size 0x30) as the functions of
// src/frontend/flow/afterrace.cpp see it: the online results step, which follows the game
// mode's replay/ghost type and shows a status mask on the screen at g_screenMgr+0xD28.
#ifndef FRONTEND_AFTERRACE_H
#define FRONTEND_AFTERRACE_H

#include "cg1/statemachine.h"
#include "frontend/menuflow.h"
#include "frontend/screenmgr.h"
#include "frontend/fescreen.h"
#include "game/raceobj.h"

// The game-mode rules object (g_game.current->mode, CB3StageLogic in gamemodes/gamemode.h) with the
// slots this state uses typed: slots 37, 38, 62 return int and 52, 61 bool.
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

// The class CB3OnlineEndOfRaceState itself lives in menuflow.h (it is a member of CB3MenuFlowFSM).

// 0x6B110: starts a step (kind 0..2: 2 enters step 1 with Enter0, the others Enter1); this in ECX,
// kind in EAX.
void FlowStartStep(int kind, CB3OnlineEndOfRaceState *self);
// 0x6B200: tells the lobby to refresh ownership when the screen is online; returns a fixed mask.
unsigned __int64 FlowLobbyMask();

// 0x877D0 (screens/posteventpage): sets the status mask of a screen (screen=EAX, mask on the stack, ret 8).
// 0x89DC0 (screens/choicescreen): flag=AL, screen on the stack (ret 4).
void __stdcall ScreenSetMask(CB3PostEventPage *screen, unsigned __int64 mask);
// 0x89DC0 is CB3ReplayPage::Prepare (screenmgr.h, screens/choicescreen).
inline void ScreenRefresh(bool flag, CB3ReplayPage *screen) { screen->Prepare(flag); }

// 0x6B130 (no arguments, goes over the players); 0x88890 / 0x8B210 (mask=EAX, screen on the
// stack, ret 4; screens/posteventpage / CB3RoadRageResultsPage).
void Func_6B130();
bool __stdcall PrepareResultsPage(int mask, CB3RaceResultsPage *screen);
bool __stdcall Func_8B210(int mask, CB3RoadRageResultsPage *screen);

// 0xFEEE0 (src/net/recentplayers.cpp)
bool NetAllPlayersFinished();

#endif

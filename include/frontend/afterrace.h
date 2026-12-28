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
void AddMissingPlayers();
bool __stdcall PrepareResultsPage(int mask, CB3RaceResultsPage *screen);
bool __stdcall PrepareRoadRageResultsPage(int mask, CB3RoadRageResultsPage *screen);

// 0xFEEE0 (src/net/recentplayers.cpp)
bool NetAllPlayersFinished();

#endif

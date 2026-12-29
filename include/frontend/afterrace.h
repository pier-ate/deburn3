// The menu-flow state CB3OnlineEndOfRaceState (g_menuFlow+0x178, size 0x30) as the functions of
// src/frontend/flow/afterrace.cpp see it: the results after an online event, whose screens
// depend on the kind of online game (0 race, 2 Road Rage, 3 to 5 crash; those use the post-event screen, g_screenMgr+0xD28).
#ifndef FRONTEND_AFTERRACE_H
#define FRONTEND_AFTERRACE_H

#include "cg1/statemachine.h"
#include "frontend/menuflow.h"
#include "frontend/screenmgr.h"
#include "frontend/fescreen.h"
#include "game/b3game.h"

// The class CB3OnlineEndOfRaceState itself lives in menuflow.h (it is a member of CB3MenuFlowFSM).

// 0x6B110: the replay was left (kind = its result, 0..2): opens the page again it was started from, the first (m_mode 2,
// OpenFirstPage) or the second (OpenSecondPage). this in ECX, kind in EAX.
void ReplayDone(int kind, CB3OnlineEndOfRaceState *self);
// 0x6B200: the button prompts of the Road Rage results, always the same: whether the player owns the game is asked, but the
// answer isn't used.
unsigned __int64 RoadRageButtons();

// 0x877D0 (screens/posteventpage): sets the button prompts of a screen (screen=EAX, mask on the stack, ret 8).
// 0x89DC0 (screens/recordsselect): flag=AL, screen on the stack (ret 4).
void __stdcall SetPageButtons(CB3PostEventPage *screen, unsigned __int64 mask);
// 0x89DC0 is CB3ReplayPage::Prepare (screenmgr.h, screens/recordsselect).
inline void ScreenRefresh(bool flag, CB3ReplayPage *screen) { screen->Prepare(flag); }

// 0x6B130 (no arguments, goes over the players); 0x88890 / 0x8B210 (mask=EAX, screen on the
// stack, ret 4; screens/posteventpage / CB3RoadRageResultsPage).
void AddMissingPlayers();
bool __stdcall PrepareResultsPage(int mask, CB3RaceResultsPage *screen);
bool __stdcall PrepareRoadRageResultsPage(int mask, CB3RoadRageResultsPage *screen);

// 0xFEEE0 (src/net/recentplayers.cpp)
bool NetAllPlayersFinished();

#endif

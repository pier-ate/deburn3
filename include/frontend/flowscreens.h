// Functions that the menu-flow states (src/frontend/flow/) use to open the menu screens of screenmgr.h.
#ifndef FRONTEND_FLOWSCREENS_H
#define FRONTEND_FLOWSCREENS_H

#include "frontend/screenmgr.h"
#include "game/eventrequest.h"      // g_eventRequest

inline CB3CarSelectPage &CarShow() { return g_screenMgr.m_carSelect; }
// 0x717B0, really a method of CB3CarSelectPage (all on the stack, ret 0x28): the class to choose from, the only car that can
// be chosen (0 = any), whether it is a crash event (then the heavyweights are offered too), whether the special cars are,
// whether back works, then the car to start at and its colour. Returns true; both callers ignore it.
bool __stdcall OpenCarShow(CB3CarSelectPage *screen, int carClass, CgsID onlyCar, bool heavyweights, bool special, bool canGoBack,
                           CgsID car, int colour);

#define g_tourPairs IN_OBJECT(g_eventRequest, 0x174, bool *)  // 0x00463C64 Crash Party: the players take part in pairs (CO-OP)

// 0x89950 (recordsselect.cpp; self=ESI, mode on the stack, ret 4; returns true): shows the screen g_screenMgr.m_recordsSelect
// with page `mode`.
bool __stdcall ShowRecordsSelect(CB3RecordsSelectPage *self, int mode);

// Opens the records screen g_screenMgr.m_myBurnoutRecords for what was chosen on the screen above: `kind` =
// CB3RecordsSelectPage::KIND_, `region` = REGION_ (screen on the stack, ret 4; kind=EAX, region=EBX).
bool __stdcall OpenDetail(CB3MyBurnoutRecordsPage *screen, int kind, int region);   // 0x00080730 (returns true)

// 0x813B0 (`list` on the stack, ret 4; returns true): shows the REWARDS menu g_screenMgr.m_myBurnoutRewards.
bool __stdcall PrepareRewardsPage(CB3MyBurnoutRewardsPage *list);
inline void OpenRewardsList() { PrepareRewardsPage(&g_screenMgr.m_myBurnoutRewards); }

#endif

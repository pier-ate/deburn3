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

#define g_tourPairs IN_OBJECT(g_eventRequest, 0x174, bool *)  // 0x00463C64

// 0x89950 (choicescreen.cpp; self=ESI, mode on the stack, ret 4; returns true): shows the screen g_screenMgr.m_recordsSelect
// with page `mode`. `self` is the CB3RecordsSelectPage; CChoiceView is only the type in the function's symbol and has no
// definition.
struct CChoiceView;
bool __stdcall ChoiceViewShow(CChoiceView *self, int mode);

// The screen at g_screenMgr+0xFF8 (CB3MyBurnoutRecordsPage). 0x80730 opens it for two choices (this on the
// stack, ret 4; a=EAX, b=EBX).
bool __stdcall OpenDetail(CB3MyBurnoutRecordsPage *screen, int a, int b);   // 0x00080730 (returns true)

// 0x813B0 (`list` on the stack, ret 4; returns true): shows the list of extras g_screenMgr.m_myBurnoutRewards. `list` is the
// CB3MyBurnoutRewardsPage; CExtrasList is only the type in the function's symbol and has no definition.
struct CExtrasList;
bool __stdcall PrepareExtrasPage(CExtrasList *list);
inline void OpenExtrasList() { PrepareExtrasPage((CExtrasList *)&g_screenMgr.m_myBurnoutRewards); }

#endif

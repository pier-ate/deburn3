// Functions of four menu screens of screenmgr.h that are not members of their classes, and the filter that the screen of
// the optimatch options edits.
#ifndef FRONTEND_SCREENVIEWS_H
#define FRONTEND_SCREENVIEWS_H

#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fescreen.h"
#include "frontend/flowscreens.h"
#include "frontend/felist.h"
#include "frontend/helpbar.h"
#include "frontend/online/lobbypage.h"

// 0x76430 (this=screen on the stack, mode on the stack, ret 8): opens the CB3EventPointsPage screen
// (g_screenMgr+0x37E0) for a mode 0..2, CB3PostEventComponent::SUMMARY_; the mode picks the title text.
bool __stdcall PrepareEventPointsPage(CB3EventPointsPage *screen, int mode);

// ---- screens/recordsselect (0x89950-0x89FE0) ----------------------------------------------------------
// 0x89950 is ShowRecordsSelect (flowscreens.h).
// 0x89C70 (this=EAX): lays the choice screen out.
void LayoutChoicePage(CB3RecordsSelectPage *self);

// 0x89DC0 is CB3ReplayPage::Prepare (screenmgr.h): this on the stack, flag=AL, ret 4, returns true.
// afterrace.h has ScreenRefresh(bool, CB3ReplayPage *) for it.

// ---- CB3MyBurnoutRewardsPage (0x813B0-0x817AF) --------------------------------------------------------------
// The REWARDS menu (g_screenMgr+0x1030); PrepareRewardsPage (flowscreens.h) opens it.
// 0x816D0 (entry=ESI): shows the picture that belongs to an entry, CB3MyBurnoutRewardsPage::ENTRY_.
void ShowRewardsPicture(int entry);


// ---- CB3OnlineOptimatchOptionsPage (0xAB320-0xAB848): the game-filter options screen (g_screenMgr+0xAEA0) ----
#include "frontend/menudesc.h"
// The record passed by the flow state (0x6F0E0): the rows' starting values.
struct SLobbyFilter
{
    int   language;                         // +0x00 one of the 11 values of the third row
    short rankLimit;                            // +0x04 first value of the second row: 1..3 how far the rank may differ
    short gameMode;                            // +0x06 value of the first row, 5 = any
};

#endif

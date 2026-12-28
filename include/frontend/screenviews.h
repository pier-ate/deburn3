// The members of the screens at 0x76430..0x765D5, 0x813B0..0x817AF, 0x89950..0x89FD3
// and 0xAB320..0xAB848: views of classes in screenmgr.h, which have no named members there, reached with a cast.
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
// (g_screenMgr+0x37E0) for a mode 0..2; the mode picks the title text.
bool __stdcall PrepareEventPointsPage(CB3EventPointsPage *screen, int mode);

// ---- screens/choicescreen (0x89950-0x89FE0) ----------------------------------------------------------
// 0x89950 is ChoiceViewShow (flowscreens.h).
// 0x89C70 (this=EAX): lays the choice screen out.
void LayoutChoicePage(CChoiceView *self);

// 0x89DC0 is CB3ReplayPage::Prepare (screenmgr.h): this on the stack, flag=AL, ret 4, returns true.
// afterrace.h has ScreenRefresh(bool, CB3ReplayPage *) for it.

// ---- CB3MyBurnoutRewardsPage (0x813B0-0x817AF) --------------------------------------------------------------
// The extras list screen (g_screenMgr+0x1030).
// 0x813B0 (this on the stack, ret 4; returns true): CExtrasList::Close in flowscreens.h, which declares
// it void.
bool __stdcall PrepareExtrasPage(CExtrasList *list);
// 0x816D0 (page=ESI): rebuilds the icon row of the extras screen for a list entry 0..4.
void ShowExtrasPicture(int page);


// ---- CB3OnlineOptimatchOptionsPage (0xAB320-0xAB848): the game-filter options screen (g_screenMgr+0xAEA0) ----
#include "frontend/menudesc.h"
// The record passed by the flow state (0x6F0E0): the rows' starting values.
struct SLobbyFilter
{
    int   language;                         // +0x00 one of the 11 values of the third row
    short rankLimit;                            // +0x04 first value of the second row: 1..3 how far the rank may differ
    short gameMode;                            // +0x06 value of the first row, 5 = any
};
struct CScreenView0B8
{
    void         *vptr;                 // +0x00
    int           m_languageRow;                 // +0x04 third row's index (0..10)
    int           m_rankLimit;                 // +0x08 second row's value (0..3)
    int           m_gameMode;                 // +0x0C first row's value (0..5)
    SMenuHeader   m_header;             // +0x10 the selected row, of 3
    COption       m_body[3];            // +0x14 the rows
    const SLobbyFilter *m_filter;       // +0x50
};

#endif

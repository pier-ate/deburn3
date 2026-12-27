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

template <class T> inline T &P23Raw(void *base, int offset) { return *(T *)((char *)base + offset); }

// 0x76430 (this=screen on the stack, mode on the stack, ret 8): opens the CB3EventPointsPage screen
// (g_screenMgr+0x37E0) for a mode 0..2; the mode picks the title text.
bool __stdcall PrepareEventPointsPage(CB3EventPointsPage *screen, int mode);

// ---- screens/choicescreen (0x89950-0x89FE0) ----------------------------------------------------------
// The screen at g_screenMgr+0x3294 (CB3RecordsSelectPage, CChoiceView in flowscreens.h) really has fields at
// +0x64 / +0x68 as well.
struct CChoiceViewFull
{
    void *vptr;                         // +0x00
    int   m_choiceA;                    // +0x04
    int   m_choiceB;                    // +0x08
    char  pad0c[0x64 - 0x0c];
    int   m_page;                         // +0x64 the mode CChoiceView::Show was called with
    int   m_openRow;                         // +0x68 cleared when the mode is 0
    char  pad6c[4];
};
// 0x89950 (this=ESI, mode on the stack, ret 4; returns true): CChoiceView::Show, which flowscreens.h
// declares void.
bool __stdcall ChoiceViewShow(CChoiceView *self, int mode);
// 0x89C70 (this=EAX): lays the choice screen out.
void LayoutChoicePage(CChoiceView *self);

// 0x89DC0 is CB3ReplayPage::Prepare (screenmgr.h): this on the stack, flag=AL, ret 4, returns true.
// afterrace.h has ScreenRefresh(bool, CB3ReplayPage *) for it.

// CB3ReplayPage (g_screenMgr+0xD1C): the fields Slot0 / FeScreenRefresh use.
struct CScreenView0C
{
    void                 *vptr;         // +0x00
    const unsigned short *m_shownText;         // +0x04 the text shown last (set to 0 by FeScreenRefresh)
    bool                  m_showText;         // +0x08 flag: show the session text line
    char                  pad09[3];
};

// The object at g_session+0x1B8: slot 17 returns a text pointer (0x89EE0).
struct ISessionText
{
    virtual void S00();
    virtual void S01();
    virtual void S02();
    virtual void S03();
    virtual void S04();
    virtual void S05();
    virtual void S06();
    virtual void S07();
    virtual void S08();
    virtual void S09();
    virtual void S10();
    virtual void S11();
    virtual void S12();
    virtual void S13();
    virtual void S14();
    virtual void S15();
    virtual void S16();
    virtual const unsigned short *Text();   // slot 17 (+0x44)
};

// ---- CB3MyBurnoutRewardsPage (0x813B0-0x817AF) --------------------------------------------------------------
// The extras list screen (g_screenMgr+0x1030).
struct CExtrasListView
{
    void       *vptr;                   // +0x00
    int         m_cursor;               // +0x04 the selected entry
    int         m_08;                   // +0x08 (-1 after Open)
    CFeListPos  m_list;                 // +0x0C
    CMenuItem   m_items[5];             // +0x10 stride 8
    char        pad38[4];
};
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
    short rankLimit;                            // +0x04 first value of the second row
    short gameMode;                            // +0x06 value of the first row
};
struct CScreenView0B8
{
    void         *vptr;                 // +0x00
    int           m_languageRow;                 // +0x04 third row's index (0..10)
    int           m_rankLimit;                 // +0x08 second row's value (0..3)
    int           m_gameMode;                 // +0x0C first row's value (0..5)
    SMenuHeader   m_header;             // +0x10 count = the selected row, columns = 3
    SMenuBody     m_body[3];            // +0x14 stride 0x14
    const SLobbyFilter *m_filter;       // +0x50
};

#endif

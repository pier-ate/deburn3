// The screen after an event: the results and statistics with a small menu (g_screenMgr.m_postEvent, CB3PostEventPage,
// 0x55A0B8, size 0x50; src/frontend/screens/posteventpage.cpp, 0x87600-0x89950). Its members are those of its base
// CPostEventView (screenmgr.h).
#ifndef FRONTEND_POSTEVENTPAGE_H
#define FRONTEND_POSTEVENTPAGE_H

#include "core/inobject.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"

inline CPostEventView *View(CB3PostEventPage *s) { return s; }

// 0x87830 (no arguments): fills in results that came after the screen was opened.
void RefreshLateResults();

// The contents of the page, which the widget CB3PostEventComponent shows (widgets/postevent.cpp; for a Grand Prix its
// PrepareSeriesStandings). The three Show functions return true; nobody looks at it.
class CB3PostEventComponent;
void __stdcall RefreshMissingResults(CB3PostEventComponent *w);            // 0xE9C50 (this on the stack, ret 4) texts that were missing
bool ShowRaceResults(CB3PostEventComponent *w);                      // 0xE6780 (this=EAX) the figures of the event
bool ShowTotalWins(CB3PostEventComponent *w);                      // 0xE6B70 (this=EAX) how many events each of two players has won
bool ShowResultStandings(CB3PostEventComponent *w);                      // 0xE59A0 (this=EAX) the standings of a match
#include "frontend/frontendrequest.h"
void FillOnlineTeamResult(CFrontEndRequest *request);        // 0x61F20 (request=EBX; src/frontend/raceresults.cpp)
void ShowWinnerCaption(int value, CB3HeadingComponent *w);   // 0xC8A60 (value=EBX, this=ESI) `value`: HEADING_ (widgetmgr.h)

// The start of a row of the lap-time board (SOnlineBoardRow, frontend/online/crashboard.h: m_used and m_time), as its comparison
// function reads it. 0x892F0 (screens/lapboard.cpp): the rows in use first, the shortest time first.
struct SSortRecord
{
    bool  m_valid;
    char  m_pad01[7];
    float m_key;
};
int __cdecl CompareSortRecords(const SSortRecord *a, const SSortRecord *b);

// 0x88170 (this on the stack, ret 4): the answer to "are you sure you want to quit?" (PROMPT_QUIT).
void __stdcall PollQuitEventPrompt(CPostEventView *view);

// 0x88230 (the view on the stack, ret 4; the argument is unused): the answer to "not all racers have finished" (PROMPT_LEAVE).
// Must stay a one-member struct by value: a plain unused parameter would be dropped.
struct SPostEventViewArg
{
    CPostEventView *view;
};
static __forceinline SPostEventViewArg PostEventViewArg(CPostEventView *view)
{
    SPostEventViewArg arg;
    arg.view = view;
    return arg;
}
void __stdcall PollLeavePagePrompt(SPostEventViewArg view);

// 0x88720: leaves the screen for the lobby (RESULT_TO_LOBBY).
void LeavePostEventPage();

#endif

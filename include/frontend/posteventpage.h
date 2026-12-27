// The screen after an event: the results and statistics with a small menu (g_screenMgr.m_s0D28, CB3PostEventPage,
// 0x55A0B8, size 0x50; src/frontend/screens/posteventpage.cpp, 0x87600-0x89950). Its members are those of its base
// CMaskScreenView (screenmgr.h).
#ifndef FRONTEND_POSTEVENTPAGE_H
#define FRONTEND_POSTEVENTPAGE_H

#include "core/inobject.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"

inline CMaskScreenView *View(CB3PostEventPage *s) { return s; }

// 0x87830 (no arguments): reset of the widgets of the screen.
void RefreshLateResults();

// Functions of other files called from here.
class CB3PostEventComponent;
void __stdcall RefreshMissingResults(CB3PostEventComponent *w);            // 0xE9C50 (this on the stack, ret 4)
bool ShowRaceResults(CB3PostEventComponent *w);                      // 0xE6780 (this=EAX)
bool ShowTotalWins(CB3PostEventComponent *w);                      // 0xE6B70 (this=EAX; returns true, result unused by the caller)
// 0xE54F0 is the member CB3PostEventComponent::PrepareSeriesStandings (this=EDI).
bool ShowResultStandings(CB3PostEventComponent *w);                      // 0xE59A0 (this=EAX)
void FillOnlineTeamResult(char *table);                           // 0x61F20 (table=EBX; src/frontend/loadscreen.cpp)
void ShowWinnerCaption(int value, CB3HeadingComponent *w);   // 0xC8A60 (value=EBX, this=ESI)

// The menu-state block at 0x463C78 (see offlinemodes.h g_raceRequest).
#include "frontend/frontendrequest.h"
#define g_raceRequest IN_OBJECT(g_frontEndRequest, 0, char (*)[])  // 0x00463C78

// 0x892F0: sort comparator of two list records (a flag byte at +0x00, a float key at +0x08).
struct SSortRecord
{
    bool  m_valid;
    char  m_pad01[7];
    float m_key;
};
int __cdecl CompareSortRecords(const SSortRecord *a, const SSortRecord *b);

// 0x88170 (this on the stack, ret 4): the prompt poll of the mask screen.
void __stdcall PollSelectPrompt(CMaskScreenView *view);

// 0x88230 (the view on the stack, ret 4; the argument is unused). Must stay a one-member struct
// by value: a plain unused parameter would be dropped.
struct SMaskViewArg
{
    CMaskScreenView *view;
};
static __forceinline SMaskViewArg MaskViewArg(CMaskScreenView *view)
{
    SMaskViewArg arg;
    arg.view = view;
    return arg;
}
void __stdcall PollConfirmPrompt(SMaskViewArg view);

// 0x88720: leaves the screen (phase 3), sound once.
void LeavePostEventPage();

#endif

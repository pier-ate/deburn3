// The screen after an event: the results and statistics with a small menu (g_screenMgr.m_s0D28, CB3PostEventPage,
// 0x55A0B8, size 0x50; src/frontend/screens/posteventpage.cpp, 0x87600-0x89950). The class in screenmgr.h has no
// members, so the fields are laid out here as CMaskScreenView, which is reached with a cast.
#ifndef FRONTEND_POSTEVENTPAGE_H
#define FRONTEND_POSTEVENTPAGE_H

#include "core/inobject.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"

// The screen's data. The 64-bit mask says which figures it shows.
struct CMaskScreenView
{
    void          *m_vptr;              // +0x00
    char           m_pad04[2];
    unsigned short m_listCount;                // +0x06 (button count? > 1 adds the second button)
    char           m_pad08[0x28 - 0x08];
    int            m_caption;                // +0x28 (copied to the arrow widget when the help hides)
    char           m_pad2c[0x30 - 0x2c];
    union {
        unsigned __int64 m_mask;        // +0x30 (the 64-bit status mask ScreenSetMask stores)
        struct { unsigned int m_maskLo, m_maskHi; };
    };
    int            m_promptKind;                // +0x38 prompt kind
    float          m_finishedTime;                // +0x3C
    char           m_pad40[4];
    int            m_countdownText;                // +0x44
    bool           m_loadingShown;                // +0x48
    bool           m_canGoBack;                // +0x49 (mask & 0x419E9003)
    bool           m_canAccept;                // +0x4A
    bool           m_lastPage;                // +0x4B
    bool           m_backKeepsMenus;                // +0x4C
    bool           m_medalPending;                // +0x4D
    char           m_pad4e[2];

    void RefreshButtons();              // 0x87860 (this=EAX)
    // 0x87900 (this=EBX, a=AL, list=ECX, id on the stack, ret 4).
    void Init(bool a, const unsigned short *list, int id);
    // 0x87600 (this=EDI, one stack argument, ret 4).
    void BuildMenu(bool flag);
    // 0x87AD0 / 0x87B40 / 0x87BA0 / 0x87C30 / 0x87CB0 (this=EAX).
    bool OpenResults(const unsigned short *list, bool a);    // list=ECX, a on the stack, ret 4
    bool OpenStats(const unsigned short *list, bool a);    // list=ECX, a on the stack, ret 4
    bool OpenTotals(bool a, const unsigned short *list);    // both on the stack, ret 8
    bool PromptConfirm();               // 0x87C30
    bool PromptSelect();                // 0x87CB0
    void PromptCountdown();             // 0x88380 (this=EAX): counts the prompt down; ends it when everyone finished
    void UpdateAutoLeave();                  // 0x887C0 (this=ESI): the countdown (115 s) ends the screen
    void UpdateInput(struct COnlinePlayerInput *player);   // 0x87F40 (this=EDI, player on the stack, ret 4)
    void UpdateResults(struct COnlinePlayerInput *player);   // 0x88490 (this=ESI, player on the stack, ret 4)
    bool PromptCountdownStart();                  // 0x87D30 (this=EAX)
};

#include <stddef.h>
typedef char CheckOff_Mask_28[offsetof(CMaskScreenView, m_caption) == 0x28 ? 1 : -1];
typedef char CheckOff_Mask_30[offsetof(CMaskScreenView, m_mask) == 0x30 ? 1 : -1];

inline CMaskScreenView *View(CB3PostEventPage *s) { return reinterpret_cast<CMaskScreenView *>(s); }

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

// CB3OnlineCrashResultsPage (g_screenMgr+0xBC80; 0x96B00-0x977D0): the results of an online crash game, up to eight
// players, highest score first. The functions that all four online result boards share are members of this class too.
// Slots 2 and 3 (AddRow, ReplaceRow) take in a player's result and sort the table again.
#ifndef FRONTEND_ONLINE_CRASHBOARD_H
#define FRONTEND_ONLINE_CRASHBOARD_H

#include "frontend/online/onlinescreens.h"

// One row of the table at 0x004686C0 (eight of them, 0x38 bytes each): a player's result, for every online mode. The
// names are those of the columns that show the values. The first 0x30 bytes are the result message PackResult
// (0x102B80) fills for the other consoles.
struct SOnlineBoardRow
{
    char  m_used;                       // +0x00 nonzero when the row holds an entry
    char  m_showTakedowns;              // +0x01 finished; road rage: the takedowns as a strip of icons instead of a status
    char  m_eliminated;                 // +0x02 retired; road rage: "eliminated", else "survived"
    char  m_showTime;                   // +0x03 the player has finished; road rage: the time instead
    int   m_finishReason;               // +0x04
    float m_time;                       // +0x08 the total time
    float m_bestLap;                    // +0x0C
    int   m_takedowns;                  // +0x10
    int   m_tieBreak;                   // +0x14 road rage: decides between equal takedowns and scores, lowest first
    int   m_crashScore;                 // +0x18
    int   m_numTotaled;                 // +0x1C the vehicles totaled
    int   m_multiplier;                 // +0x20 negative = 0.5
    int   m_bonus;                      // +0x24
    char  m_crashPickups;               // +0x28
    char  m_scoreStolen;                // +0x29
    char  m_pad2a[2];
    int   m_score;                      // +0x2C the total score
    int   m_eventScore;                 // +0x30 the event results' score, negative = "out"
    const struct CPlayerKey *m_player;  // +0x34 the entry's player (compared with &g_localPlayerKey); it starts with the name
};
typedef char CheckSize_SOnlineBoardRow[sizeof(SOnlineBoardRow) == 0x38 ? 1 : -1];
extern SOnlineBoardRow g_onlineBoard[8];    // 0x004686C0

// qsort callback (cdecl): empty rows last, then by descending score.
int __cdecl CompareOnlineRows(const void *a, const void *b);        // 0x96B60

// The board's name-cell style (0x0056D660 is the template, 0x0056D6B0 holds one copy per column, 0x40 bytes apart).
struct SBoardStyle
{
    CVec4                 colour;       // +0x00
    CVec2                 pivot;        // +0x10
    CVec2                 scale;        // +0x18
    float                 height;       // +0x20 (also the width scale)
    struct CFont         *font;         // +0x24
    const unsigned short *text;         // +0x28
    int                   style;        // +0x2C
    int                   colourStyle;         // +0x30 the fifth argument of CHudSprite::SetPromptText
};
typedef char CheckSize_SBoardStyle[sizeof(SBoardStyle) == 0x40 ? 1 : -1];

// 0x96FE0 lays one column of the board out (row in EAX, column on the stack, ret 4).
void __stdcall FillCrashBoardColumn(int row, int column);

class CB3OnlineCrashResultsPage : public CResultBoardPage
{
public:
    void Update();                       // 0x96A90 (crashboard.cpp)
    void Release();                       // 0x20CD0 (the shared empty function)
    void AddRow(const SOnlineBoardRow *newRow);         // 0x96B00
    void ReplaceRow(const SOnlineBoardRow *newRow);     // 0x96B30
    void Refresh();                     // 0x97520 (this EAX): lays the sorted table out
    // Shared by the results screens (src/frontend/screens/boardinput.cpp).
    bool Open(unsigned flags);          // 0x89FE0 (this EAX, flags on the stack, ret 4): becomes the current screen
    void SetMask(unsigned __int64 mask);    // 0x8A060 (this ESI, mask on the stack, ret 8): the button prompts, HINT_
    void UpdateInput(const struct CPad *player);   // 0x8AC70 (this EAX, player on the stack, ret 4)
    void UpdateWaitOthers(const struct CPad *player);   // 0x8B180 (this EAX, player on the stack, ret 4)
    // Shared with the sibling screens (0x8A2B0; `this` is unused, ret 4): copies the row to the first free place of g_onlineBoard.
    void StoreRow(const SOnlineBoardRow *newRow);
    void PollLeaveEarlyPrompt();            // 0x8AA40 (this EAX): "not all have finished", YES starts the 20 s countdown prompt
    void PollCountdown();               // 0x8AB50 (this EAX): "leaving in ... seconds"; CANCEL stops it
    void UpdateAutoLeave();                  // 0x8B0B0 (this ESI): leaves by itself 115 s after all have finished
    void PollQuitPrompt();                 // 0x8A940 (this EAX): "quit?" (NO shows the board again, YES leaves)
    const unsigned short *m_shownHelp; // +0x40 the help text that is up (CB3StageLogic::GetResultsPageString)
    char m_pad44[0x48 - 0x44];
    bool m_showTotal;                         // +0x48 with two players: a last row with the sum of their scores
    bool m_twoPlayers;                          // +0x49 the first two entries side by side; else only the local player's
    char m_pad4A[0x50 - 0x4A];
};
typedef char CheckSize_COnlineScreen3ABF84[sizeof(CB3OnlineCrashResultsPage) == 0x50 ? 1 : -1];
#endif

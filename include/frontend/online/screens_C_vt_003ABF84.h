// C_vt_003ABF84 (g_screenMgr+0xBC80; 0x96B00-0x977D0): a leaderboard screen that sorts its eight
// entries. Slots 2 and 3 apply a change (arg) and re-sort the table (family F07, interface I14).
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003ABF84_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003ABF84_H

#include "frontend/online/onlinescreens.h"

// One row of the table at 0x004686C0 (eight of them, 0x38 bytes each). Provisional.
struct SOnlineBoardRow
{
    char m_used;                        // +0x00 nonzero when the row holds an entry
    char m_pad01[0x2c - 0x01];
    int  m_score;                       // +0x2C
    char m_pad30[4];
    const struct CPlayerKey *m_player;  // +0x34 the entry's player (compared with &g_localPlayerKey; p444)
};
typedef char CheckSize_SOnlineBoardRow[sizeof(SOnlineBoardRow) == 0x38 ? 1 : -1];
extern SOnlineBoardRow g_onlineBoard[8];    // 0x004686C0

// qsort callback (cdecl): empty rows last, then by descending score.
int __cdecl CompareOnlineRows(const void *a, const void *b);        // 0x96B60

// The board's name-cell style (0x0056D660 is the template, 0x0056D6B0 holds one copy per column, 0x40 bytes apart).
struct SBoardStyle
{
    CVec4 colour;                       // +0x00
    float m_10, m_14, m_18, m_1c, m_20, m_24;
    const unsigned short *text;         // +0x28
    float m_2c, m_30;
    char  m_pad34[0x40 - 0x34];
};
typedef char CheckSize_SBoardStyle[sizeof(SBoardStyle) == 0x40 ? 1 : -1];

// 0x96FE0 lays one column of the board out (row in EAX, column on the stack, ret 4).
void __stdcall Func_96FE0(int row, int column);

class COnlineScreen3ABF84 : public CScreenItemI14
{
public:
    void Slot0();                       // 0x96A90 (C_vt_003AC084.cpp)
    void Slot1();                       // 0x20CD0 (the shared empty function)
    void Slot2(int arg);                // 0x96B00
    void Slot3(int arg);                // 0x96B30
    void Refresh();                     // 0x97520 (this EAX): lays the sorted table out
    // p10_fe (src/frontend/screens/C_vt_003ABF04.cpp): the family's shared base methods.
    bool Open(unsigned flags);          // 0x89FE0 (this EAX, flags on the stack, ret 4): becomes the current screen
    void SetMask(unsigned __int64 mask);    // 0x8A060 (this ESI, mask on the stack, ret 8): the widget mask
    void Func_8AC70(const struct COnlinePlayerInput *player);   // 0x8AC70 (this EAX, player on the stack, ret 4; p254_fe added, not decompiled)
    void ResetDetail(const struct COnlinePlayerInput *player);   // 0x8B180 (this EAX, player on the stack, ret 4)
    // Shared with the sibling screens (0x8A2B0, 0x8A2F0; `this` is unused, ret 4).
    void ApplyDecrease(int arg);
    void ApplyIncrease(int arg);
    void PollPromptsReady();            // 0x8AA40 (this EAX): answer 4 starts the 20 s countdown prompt
    void PollCountdown();               // 0x8AB50 (this EAX): answer 1 accepts, else counts the timer down
    void Func_8B0B0();                  // 0x8B0B0 (this ESI): the countdown (115 s) ends the screen
    void PollPrompts();                 // 0x8A940 (this EAX): the board's two prompts (answer 5 re-opens the mask, 4 leaves)
    char m_pad04[0x48 - 0x04];
    bool m_48;                          // +0x48 (p444: Refresh shows the total in the caption when set)
    bool m_49;                          // +0x49 (p444: Refresh highlights the local player's row when set)
    char m_pad4A[0x50 - 0x4A];
};
typedef char CheckSize_COnlineScreen3ABF84[sizeof(COnlineScreen3ABF84) == 0x50 ? 1 : -1];
#endif

// The online leaderboards CB3OnlineRecordsDisplayMenuPageStorage (src/frontend/online/rankings.cpp,
// 0xB0460-0xB2520): the best players on a track or with a car, those around the player, or the player's friends.
#ifndef FRONTEND_ONLINE_RANKINGS_H
#define FRONTEND_ONLINE_RANKINGS_H

#include "frontend/online/onlinescreens.h"

class CB3OnlineRecordsDisplayMenuPage : public CScreen
{
public:
    void Update();                       // 0xB0A30: dispatches on m_phase
    void Release();                       // 0x20CD0 (the shared empty function)
    // 0xB2350 (this EAX, `second` on the stack, ret 4): shows the lobby result prompt.
    void ShowResultPrompt(int second);
    // Phase handlers of Update (m_phase 0..5).
    void UpdateMenu();                  // 0xB1080 (this EDI)
    void RequestOwnRank();                  // 0xB0D20 (this EAX)
    void RequestRows();                  // 0xB0AC0 (this on the stack, ret 4)
    void FillOwnRow();                  // 0xB1A70 (this EBX)
    void UpdateWaitRanks();                  // 0xB0E50 (this EAX)
    void UpdateNormal();                  // 0xB1190 (this EAX)
    void SetupTableData();                  // 0xB08A0 (this EAX)
    void OpenMenu();                  // 0xB06F0 (this EAX)
    void BuildTable();                  // 0xB1660 (this EAX)
    void PollBack();                    // 0xB15A0 (this ESI): waits for the back prompt

    char m_name[0x10];                  // +0x004 the picked entry's name
    char m_pad14[0xedc - 0x14];
    CFeListPos m_view;                  // +0xEDC the cursor in the visible rows
    CFeListPos m_list;                  // +0xEE0 the position in the whole list (the scroll bar's)
    char m_padee4[0xee8 - 0xee4];
    CgsID m_key;                        // +0xEE8 the track or vehicle the board is about
    int  m_first;                       // +0xEF0 the first visible entry
    char m_padef4[0xef8 - 0xef4];
    int  m_start;                       // +0xEF8 the list position of entry 0
    char m_padefc[0xf00 - 0xefc];
    int  m_total;                       // +0xF00 the number of entries
    char m_board;                       // +0xF04
    char m_phase;                       // +0xF05
    unsigned short m_page;              // +0xF06 0 the top, 1 around the player, 2 the buddies
    char m_padf08[0xf30 - 0xf08];
};
typedef char CheckSize_COnlineScreen3ABF9C[sizeof(CB3OnlineRecordsDisplayMenuPage) == 0xf30 ? 1 : -1];

// 0xB1EA0 (screen and first row on the stack, ret 8): fills the rows from `first`.
bool __stdcall SetupRankingData(CB3OnlineRecordsDisplayMenuPage *screen, int first);

// 0xB23F0 (rank=EAX, dst and column on the stack, ret 8): text of one leaderboard field.
void __stdcall FormatRankField(int rank, unsigned short *dst, int column);

#endif

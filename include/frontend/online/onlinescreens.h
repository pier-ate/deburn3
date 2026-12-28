// The online / Xbox Live front-end screens (src/frontend/online/, 0x8DC60-0xB4650).
//
// Every screen lives in g_screenMgr (include/frontend/screenmgr.h), which only keeps its place, as a CScreenPlace without
// members. The classes with the members are here and in the other headers of this folder.
#ifndef FRONTEND_ONLINE_ONLINESCREENS_H
#define FRONTEND_ONLINE_ONLINESCREENS_H

#include <stddef.h>                     // wchar_t (frontend/scrollbar.h uses it without an include)
#include "frontend/fescreen.h"         // CScreen, the screen state globals, PlayFe*Sound
#include "frontend/felist.h"
#include "frontend/online/onlinefe.h"

// ---------------------------------------------------------------------------------------------
// Transitions shared by the online screens (see also frontend/fescreen.h).

// Confirm: remembers the confirming pad and fades out to the next screen (result 1).
__forceinline void OnlineScreenAccept()
{
    g_feFade.m_result = 1;
    g_feFade.m_startFlag = false;
    g_feFade.m_pad = g_game.input.acceptPad;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = 3;
    PlayFeStartSound();
}

// Back out with `result` (3: back, 0x24: to the friends list, the Y button).
__forceinline void OnlineScreenBack(int result)
{
    g_feFade.m_result = result;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = 4;
    PlayFeBackSound();
}

// ---------------------------------------------------------------------------------------------
// The screens.

// g_screenMgr+0x6E20 and +0x9500 (two instances): a menu of two kinds of online records, CRASH and TEAM CRUSH, for one crash
// event (activation 0x967D0, crashrankings.cpp).
class CB3OnlineCrashRecordsMenuPage : public CScreen
{
public:
    void Update();                       // 0x968F0
    void Release();                       // 0x20CD0 (the shared empty function)
    bool Activate(CgsID vehicle);       // 0x967D0 (this EAX, vehicle on the stack)

    CFeListPos m_list;                  // +0x04
    CMenuItem  m_items[2];              // +0x08
};
typedef char CheckSize_COnlineScreen3AC084[sizeof(CB3OnlineCrashRecordsMenuPage) == 0x18 ? 1 : -1];


// g_screenMgr+0x6DBC: the menu of the online records, with six kinds of ranking (rankingsmenu.cpp).
class CB3OnlineRankingsMenuPage : public CScreen
{
public:
    void Update();                       // 0xAF610
    void Release();                       // 0x20CD0 (the shared empty function)
    bool Activate();                    // 0xAF4D0 (this on the stack, ret 4)

    CFeListPos m_list;                  // +0x04
    CMenuItem  m_items[6];              // +0x08
};
typedef char CheckSize_COnlineScreen3ABDEC[sizeof(CB3OnlineRankingsMenuPage) == 0x38 ? 1 : -1];


// g_screenMgr+0x4BC0: XBOX LIVE, the online main menu (quick match, optimatch, lobbies, records, news, players). It first
// waits for a lobby request (m_state 0), and asks before leaving (m_state 2).
class CB3OnlineMenuPage : public CScreen
{
public:
    void Update();                       // 0xA63D0
    void Release();                       // 0x20CD0 (the shared empty function)
    bool Activate();                    // 0xA6140 (onlinemenu.cpp)
    bool PollLeavePrompt();             // 0xA65B0 (this on the stack, ret 4)

    CFeListPos m_list;                  // +0x04
    CMenuItem  m_items[6];              // +0x08
    int        m_state;                 // +0x38 0: waiting for the lobby, 1: menu, 2: leave prompt
};
typedef char CheckSize_COnlineScreen3ABDFC[sizeof(CB3OnlineMenuPage) == 0x3C ? 1 : -1];


// g_screenMgr+0x4CEC: "creating game", the wait until the server has made the player's game (creatinggame.cpp). It asks for no
// password, in spite of the names.
enum
{
    GAMECREATE_STATE_WAIT_LOBBY = 0,      // waiting until the game is made, then join it with its password
    GAMECREATE_STATE_WAIT_LOGIN = 1,      // waiting for the join, then log the buddy client in
    GAMECREATE_STATE_ERROR = 2            // error prompt is showing
};

// The screen "creating game" described above; m_state is one of GAMECREATE_STATE_*.
class CB3OnlineGameCreatePage : public CScreen
{
public:
    void Update();                       // 0x991F0
    void Release();                       // 0x20CD0 (the shared empty function)
    void ShowLobbyError(int code);      // 0x99130 (this EAX, code on the stack, ret 4)

    unsigned short *m_text;             // +0x04 "creating game" with the game's name (0x40 characters)
    char m_pad08[4];
    char m_gameName[0x20];              // +0x0C
    char m_state;                       // +0x2C
    char m_pad2d[0x34 - 0x2d];          // (up to the next screen of g_screenMgr)
};
typedef char CheckSize_COnlineScreen3ABE8C[sizeof(CB3OnlineGameCreatePage) == 0x34 ? 1 : -1];

#endif

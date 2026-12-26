// The online / Xbox Live front-end screens (src/frontend/online/, 0x8DC60-0xB4650).
//
// Every screen lives in g_screenMgr (include/frontend/screenmgr.h), which still declares them
// opaquely under their vtable placeholder names (C_vt_003AC084, ...). The classes here are the
// real layouts; their names are COnlineScreen<vtable>. MERGE ITEM (screenmgr.h owner): replace
// each opaque `class C_vt_003AXXXX` with `typedef COnlineScreen3AXXXX C_vt_003AXXXX;` after
// including this header.
#ifndef FRONTEND_ONLINE_ONLINESCREENS_H
#define FRONTEND_ONLINE_ONLINESCREENS_H

#include <stddef.h>                     // wchar_t (frontend/C_vt_003AB5D8.h uses it without an include)
#include "frontend/fescreen.h"         // CScreen, the screen state globals, PlayFe*Sound
#include "frontend/felist.h"
#include "frontend/online/onlinefe.h"

// ---------------------------------------------------------------------------------------------
// Transitions shared by the online screens (inlined everywhere; placeholders like fescreen.h's).

// Confirm: remembers the confirming pad and fades out to the next screen (result 1).
__forceinline void OnlineScreenAccept()
{
    g_feFade.m_result = 1;
    g_feFade.m_startFlag = false;
    g_feFade.m_pad = g_game.input.m_b38;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = 3;
    PlayFeStartSound();
}

// Back out with `result` (3: back, 0x24: the online "home" button).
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

// g_screenMgr+0x6E20 and +0x9500 (C_vt_003AC084, two instances): a two-entry menu headed by a
// vehicle's name (activation 0x967D0, online_001.cpp).
class COnlineScreen3AC084 : public CScreen
{
public:
    void Slot0();                       // 0x968F0
    void Slot1();                       // 0x20CD0 (the shared empty function)
    bool Activate(CgsID vehicle);       // 0x967D0 (this EAX, vehicle on the stack)

    CFeListPos m_list;                  // +0x04
    CMenuItem  m_items[2];              // +0x08
};
typedef char CheckSize_COnlineScreen3AC084[sizeof(COnlineScreen3AC084) == 0x18 ? 1 : -1];


// g_screenMgr+0x6DBC (C_vt_003ABDEC): a six-entry online menu.
class COnlineScreen3ABDEC : public CScreen
{
public:
    void Slot0();                       // 0xAF610
    void Slot1();                       // 0x20CD0 (the shared empty function)
    bool Activate();                    // 0xAF4D0 (this on the stack, ret 4)

    CFeListPos m_list;                  // +0x04
    CMenuItem  m_items[6];              // +0x08
};
typedef char CheckSize_COnlineScreen3ABDEC[sizeof(COnlineScreen3ABDEC) == 0x38 ? 1 : -1];


// g_screenMgr+0x4BC0 (C_vt_003ABDFC): a six-entry online menu that first waits for a lobby
// request (m_state 0), and asks before leaving (m_state 2).
class COnlineScreen3ABDFC : public CScreen
{
public:
    void Slot0();                       // 0xA63D0
    void Slot1();                       // 0x20CD0 (the shared empty function)
    bool Activate();                    // 0xA6140 (online_003.cpp)
    bool PollLeavePrompt();             // 0xA65B0 (this on the stack, ret 4)

    CFeListPos m_list;                  // +0x04
    CMenuItem  m_items[6];              // +0x08
    int        m_state;                 // +0x38 0: waiting for the lobby, 1: menu, 2: leave prompt
};
typedef char CheckSize_COnlineScreen3ABDFC[sizeof(COnlineScreen3ABDFC) == 0x3C ? 1 : -1];


// g_screenMgr+0x4CEC (C_vt_003ABE8C): the password screen. m_state: 0 asks the lobby client to
// connect, 1 waits for the login, 2 shows the error prompt (password.cpp).
enum
{
    PASSWORD_STATE_WAIT_LOBBY = 0,      // waiting for the lobby client, then join with the password
    PASSWORD_STATE_WAIT_LOGIN = 1,      // waiting for the join, then log the buddy client in
    PASSWORD_STATE_ERROR = 2            // error prompt is showing
};

class COnlineScreen3ABE8C : public CScreen
{
public:
    void Slot0();                       // 0x991F0
    void Slot1();                       // 0x20CD0 (the shared empty function)
    void ShowLobbyError(int code);      // 0x99130 (this EAX, code on the stack, ret 4)

    char m_pad04[0x2c - 0x04];
    char m_state;                       // +0x2C
    char m_pad2d[0x34 - 0x2d];          // (p5x: up to the next screen of g_screenMgr)
};
typedef char CheckSize_COnlineScreen3ABE8C[sizeof(COnlineScreen3ABE8C) == 0x34 ? 1 : -1];

#endif

// Declarations used by the menu-flow states CB3OnlineRankingsState / CB3OnlineMenuState / CB3OnlineOpenConnectionState:
// functions of the online screens.
#ifndef FRONTEND_ONLINEFLOWSCREENS_H
#define FRONTEND_ONLINEFLOWSCREENS_H

#include "frontend/flow.h"
#include "frontend/online/onlinescreens.h"

// g_screenMgr+0xC9C0 (CB3OnlineSelectTrackPageStorage, 0xB2520): the lobby selection screen. Only the head is known.
class COnlineScreenSelection : public CScreen
{
public:
    void Update();
    void Release();
    bool Prepare();                  // 0xB2520 (this ESI, no stack arguments; returns true)

    int    m_kind;                        // +0x04 1: the first vehicle is the host's
    CgsID  m_track;                        // +0x08 vehicle shown for the first choice
    CgsID  m_crashEvent;                        // +0x10 vehicle shown for the second choice
};

// g_screenMgr+0x6E20 (0xB4650, a sibling of CB3OnlineCrashRecordsMenuPage::Activate): same shape, this in EAX.
class CB3OnlineTrackRecordsMenuPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Open(CgsID vehicle);           // 0xB4650 (this EAX, vehicle on the stack, ret 8; returns true)
};

// 0xADFE0: opens the menu of the lobby list screen `list` (g_screenMgr+0xBDA0) on top of
// `settings` (g_screenMgr+0x6E44). All on the stack (ret 8).
// The second argument is really a UTF-8 name. Returns true.
bool __stdcall OnlineListOpenOn(void *list, const char *settings);

// 0xB0460: opens the settings screen g_screenMgr+0x6E40 (mode 5 or 6) for a vehicle. All on the
// stack (ret 0x10).
bool __stdcall PrepareRecordsDisplayPage(void *screen, int mode, CgsID vehicle);   // returns true

// 0xAB850: g_screenMgr+0xD020 (CB3OnlinePlayersMenuPageStorage) activation (this EAX, no stack arguments).
bool OnlineFriendsActivate(void *screen);       // returns true

#endif

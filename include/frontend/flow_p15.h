// Declarations used by the menu-flow states C_vt_003AC108 / C_vt_003AC164 / C_vt_003AC17C
// (batch p15_fe). Callee entry points in the online screens that have no header of their own yet.
#ifndef FRONTEND_FLOW_P15_H
#define FRONTEND_FLOW_P15_H

#include "frontend/flow.h"
#include "frontend/online/onlinescreens.h"

// g_screenMgr+0xC9C0 (C_vt_003ABE84, 0xB2520): the lobby selection screen. Only the head is known.
class COnlineScreenSelection : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Func_B2520();                  // 0xB2520 (this ESI, no stack arguments; returns true)

    int    m_04;                        // +0x04 1: the first vehicle is the host's
    CgsID  m_08;                        // +0x08 vehicle shown for the first choice
    CgsID  m_10;                        // +0x10 vehicle shown for the second choice
};

// g_screenMgr+0x6E20 (0xB4650, a sibling of COnlineScreen3AC084::Activate): same shape, this in EAX.
class COnlineScreen6E20 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    bool Open(CgsID vehicle);           // 0xB4650 (this EAX, vehicle on the stack, ret 8; returns true: mov al,1 - was void)
};

// 0xADFE0: opens the menu of the lobby list screen `list` (g_screenMgr+0xBDA0) on top of
// `settings` (g_screenMgr+0x6E44). All on the stack (ret 8).
// p424_mix: really (screen, UTF-8 name) and returns true (mov al,1).
bool __stdcall OnlineListOpenOn(void *list, const char *settings);

// 0xB0460: opens the settings screen g_screenMgr+0x6E40 (mode 5 or 6) for a vehicle. All on the
// stack (ret 0x10).
bool __stdcall OnlineSettingsOpen(void *screen, int mode, CgsID vehicle);   // returns true (mov al,1)

// 0xAB850: g_screenMgr+0xD020 (C_vt_003AC0F0) activation (this EAX, no stack arguments).
bool OnlineFriendsActivate(void *screen);       // returns true (mov al,1)

#endif

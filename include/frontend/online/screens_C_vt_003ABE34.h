// The Xbox Live sign-in / account screen C_vt_003ABE34 (g_screenMgr+0x684C; entry 0xB3020, slot 0
// 0xB31D0). Source: src/frontend/online/C_vt_003ABE34.cpp.
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003ABE34_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003ABE34_H

#include "frontend/online/onlinescreens.h"

// Maps a lobby error category to the screen's message group (0xB2FB0, kind in EAX).
int OnlineMessageGroup(unsigned kind);

class COnlineScreen3ABE34 : public CScreen
{
public:
    void Slot0();                       // 0xB31D0
    void Slot1();                       // 0x20CD0 (the shared empty function)
    void Activate();                    // 0xB3020 (this ESI; not yet decompiled)

    char m_pad04[0x390 - 0x04];
    int  m_390;                         // +0x390
};
typedef char CheckSize_COnlineScreen3ABE34[sizeof(COnlineScreen3ABE34) == 0x394 ? 1 : -1];

// The "go back" prompt shared by the screen's states (0xB4520, no arguments).
void OnlineShowBackPrompt();

#endif

// The online screen CB3OnlineSelectTrackPageStorage (g_screenMgr+0xC9C0; slot 0 at 0xB2820). Source:
// src/frontend/online/rankingchoice.cpp.
#ifndef FRONTEND_ONLINE_RANKINGCHOICE_H
#define FRONTEND_ONLINE_RANKINGCHOICE_H

#include "frontend/online/onlinescreens.h"

class CB3OnlineSelectTrackPage : public CScreen
{
public:
    void Update();                       // 0xB2820
    void Release();                       // 0x20CD0 (the shared empty function)
    void UpdateMenu();                  // 0xB2860 (this EDI)
    void UpdateScroll();                  // 0xB2B90 (this on the stack, ret 4)
    void ShowMenu(unsigned short count); // 0xB2E50 (this EDI, count on the stack, ret 4)

    char m_pad04[0x650 - 0x04];
    int  m_state;                         // +0x650 the screen's state
    char m_pad654[0x660 - 0x654];       // (up to the next screen of g_screenMgr)
};

#endif

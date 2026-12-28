// CB3OnlineSelectTrackPage (g_screenMgr+0xC9C0; slot 0 at 0xB2820): choice of the track or the crash event whose online
// records are to be shown. Source: src/frontend/online/rankingchoice.cpp.
#ifndef FRONTEND_ONLINE_RANKINGCHOICE_H
#define FRONTEND_ONLINE_RANKINGCHOICE_H

#include "frontend/onlineflowscreens.h" // COnlineScreenSelection: the members

class CB3OnlineSelectTrackPage : public COnlineScreenSelection
{
public:
    void Update();                       // 0xB2820
    void Release();                       // 0x20CD0 (the shared empty function)
    void UpdateMenu();                  // 0xB2860 (this EDI)
    void UpdateScroll();                  // 0xB2B90 (this on the stack, ret 4)
    void ShowMenu(unsigned short selected); // 0xB2E50 (this EDI, the selected row on the stack, ret 4)
};

#endif

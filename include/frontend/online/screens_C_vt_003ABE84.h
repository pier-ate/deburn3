// The online screen C_vt_003ABE84 (g_screenMgr+0xC9C0; slot 0 at 0xB2820). Source:
// src/frontend/online/C_vt_003ABE84.cpp. Layout is provisional.
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003ABE84_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003ABE84_H

#include "frontend/online/onlinescreens.h"

class COnlineScreen3ABE84 : public CScreen
{
public:
    void Slot0();                       // 0xB2820
    void Slot1();                       // 0x20CD0 (the shared empty function)
    void Func_B2860();                  // 0xB2860 (this EDI)
    void Func_B2B90();                  // 0xB2B90 (this on the stack, ret 4)
    void ShowMenu(unsigned short count); // 0xB2E50 (this EDI, count on the stack, ret 4)

    char m_pad04[0x650 - 0x04];
    int  m_650;                         // +0x650 the screen's state
    char m_pad654[0x660 - 0x654];       // (p5x: up to the next screen of g_screenMgr)
};

#endif

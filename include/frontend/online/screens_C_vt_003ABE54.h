// The on-screen keyboard screen C_vt_003ABE54 (g_screenMgr+0x6B70 area; entry at 0x98050): a name
// entry with a keyboard widget (g_widgetMgr+0xF40). Source: src/frontend/online/C_vt_003ABE54.cpp.
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003ABE54_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003ABE54_H

#include "frontend/online/onlinescreens.h"

class COnlineScreen3ABE54 : public CScreen
{
public:
    void Slot0();                       // 0x98370
    void Slot1();                       // 0x20CD0 (the shared empty function)
    bool Activate();                    // 0x98050
    void ClearResult();                 // 0x98B70 (this EAX)
    void PollConfirm();                 // 0x98B90 (this on the stack, ret 4)
    void Func_983E0();                  // 0x983E0 (this EDI)
    void Func_98680();                  // 0x98680 (this on the stack, ret 4)
    void Func_988D0();                  // 0x988D0 (this EBX)

    char m_pad04[0xe0 - 0x04];
    int  m_e0;                          // +0xE0 the confirm prompt's state (0: closed)
    char m_pade4[0xf0 - 0xe4];
};
typedef char CheckSize_COnlineScreen3ABE54[sizeof(COnlineScreen3ABE54) == 0xf0 ? 1 : -1];

#endif

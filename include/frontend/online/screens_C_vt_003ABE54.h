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

    void Func_98BC0();                  // 0x98BC0 (this EAX): rebuilds the help text and its box
    void BuildHelpText();               // 0x98D20 (this ESI): joins the key-hint strings into m_a8

    char m_pad04[0x40 - 0x04];
    unsigned short m_40;                // +0x40 the keyboard page (2: list at m_e4, 3: list at m_e8)
    char m_pad42[0x94 - 0x42];
    unsigned short m_94;                // +0x94 lowest value of the m_e8 list
    unsigned short m_96;                // +0x96 highest value of the m_e8 list
    char m_pad98[0xa8 - 0x98];
    unsigned short *m_a8;               // +0xA8 the help text buffer
    char m_padac[0xe0 - 0xac];
    int  m_e0;                          // +0xE0 the confirm prompt's state (0: closed)
    int  m_e4;                          // +0xE4 cursor of the page-2 list (0..3)
    int  m_e8;                          // +0xE8 cursor of the page-3 list (m_94..m_96)
    char m_padec[0xf0 - 0xec];
};
typedef char CheckSize_COnlineScreen3ABE54[sizeof(COnlineScreen3ABE54) == 0xf0 ? 1 : -1];

#endif

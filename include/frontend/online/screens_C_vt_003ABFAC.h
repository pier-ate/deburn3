// The online account-entry screen C_vt_003ABFAC (g_screenMgr+0x4DF0..., src/frontend/online/
// C_vt_003ABFAC.cpp, 0x90FC0-0x92160). Layout from the member offsets in 0x90FC0 / 0x919F0.
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003ABFAC_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003ABFAC_H

#include "frontend/online/onlinescreens.h"

class COnlineScreen3ABFAC : public CScreen
{
public:
    void Slot0();                       // 0x919F0
    void Slot1();                       // 0x20CD0 (the shared empty function)
    bool Activate(bool a, bool b);      // 0x90FC0 (a, b in the low bytes of the stack arguments)
    void CloseCursor();                 // 0x92140 (this EAX): leaves the entry state
    void ConfirmName();                 // 0x91F10 (this EBX): checks the typed name and registers the account

    unsigned short *m_text[5];          // +0x04 the five room names (UTF-16, from the text heap)
    struct SItem
    {
        const unsigned short *text;
        bool enabled;
        char pad[3];
    };
    SItem m_items[6];                   // +0x18 the list the roster widget shows (five rooms + the "new" entry)
    short m_pos;                        // +0x48
    short m_count;                      // +0x4A
    unsigned short *m_name;             // +0x4C the name as UTF-16 (filled from the entry widget's text)
    char  m_state;                      // +0x50 0: browse, 1: confirm, 2: wait, 3: prompt
    char  m_flag;                       // +0x51
    char  m_pad52[0x58 - 0x52];         // (p5x: up to the next screen of g_screenMgr)
};

#endif

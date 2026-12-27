// The on-screen keyboard screen CB3OnlineGameCreateOptionsPageStorage (g_screenMgr+0x6B70 area; entry at 0x98050): a name
// entry with a keyboard widget (g_widgetMgr+0xF40). Source: src/frontend/online/creategame.cpp.
#ifndef FRONTEND_ONLINE_CREATEGAME_H
#define FRONTEND_ONLINE_CREATEGAME_H

#include "frontend/online/onlinescreens.h"
#include "frontend/menudesc.h"

class CB3OnlineGameCreateOptionsPage : public CScreen
{
public:
    void Update();                       // 0x98370
    void Release();                       // 0x20CD0 (the shared empty function)
    bool Activate();                    // 0x98050
    void ClearResult();                 // 0x98B70 (this EAX)
    void PollConfirm();                 // 0x98B90 (this on the stack, ret 4)
    void UpdateMenu();                  // 0x983E0 (this EDI)
    void UpdateKeyboard();                  // 0x98680 (this on the stack, ret 4)
    void UpdateScroll();                  // 0x988D0 (this EBX)
    void OnKeyboardDone();                  // 0x989F0 (this EDI: takes the typed text of the keyboard widget)

    void RefreshHelpText();                  // 0x98BC0 (this EAX): rebuilds the help text and its box
    void BuildHelpText();               // 0x98D20 (this ESI): joins the key-hint strings into m_helpText

    const char *m_initialName;                   // +0x04 the name to edit (UTF-8; 0 = the lobby name), set by the caller
    const char *m_initialPassword;                   // +0x08 the password to edit (UTF-8; 0 = none)
    int  m_initialNumPlayers;                          // +0x0C initial value of the page-3 list (m_numPlayers)
    char m_pad10[0x20 - 0x10];
    int  m_initialInvite;                          // +0x20 initial value of the page-2 list (m_invite, low byte)
    char m_pad24[0x40 - 0x24];
    unsigned short m_row;                // +0x40 the keyboard page (2: list at m_invite, 3: list at m_numPlayers)
    unsigned short m_numRows;                // +0x42 (header columns)
    SMenuBody m_bodies[4];                  // +0x44 the four menu bodies handed to CB3VOptionsSelectComponent::OpenList
    unsigned short m_minPlayers;                // +0x94 lowest value of the m_numPlayers list
    unsigned short m_maxPlayers;                // +0x96 highest value of the m_numPlayers list
    unsigned short *m_nameText;               // +0x98 destination of the typed name (UTF-16)
    unsigned short *m_passwordText;               // +0x9c destination of the typed password (UTF-16)
    unsigned short *m_nameItemText;               // +0xA0 text of the name item
    unsigned short *m_passwordItemText;               // +0xA4 text of the password item
    unsigned short *m_helpText;               // +0xA8 the help text buffer
    char m_nameUtf8[0x20];                    // +0xAC the name as UTF-8
    char m_passwordUtf8[0xe0 - 0xcc];             // +0xCC the password as UTF-8, 0x11 bytes used
    int  m_state;                          // +0xE0 the confirm prompt's state (0: closed)
    int  m_invite;                          // +0xE4 cursor of the page-2 list (0..3)
    int  m_numPlayers;                          // +0xE8 cursor of the page-3 list (m_minPlayers..m_maxPlayers)
    char m_padec[0xf0 - 0xec];
};
typedef char CheckSize_COnlineScreen3ABE54[sizeof(CB3OnlineGameCreateOptionsPage) == 0xf0 ? 1 : -1];

#endif

// CB3OnlineDupNameMenuPage (in g_screenMgr; src/frontend/online/nameentry.cpp, 0x90FC0-0x92160): asks for another player
// name when an EA account is made or a persona chosen. The list shows five names and an entry that opens the keyboard. Only the making
// of an account opens it (flow/newaccount.cpp), and that the Xbox game never starts.
#ifndef FRONTEND_ONLINE_NAMEENTRY_H
#define FRONTEND_ONLINE_NAMEENTRY_H

#include "frontend/online/onlinescreens.h"

class CB3OnlineDupNameMenuPage : public CScreen
{
public:
    enum EState
    {
        STATE_LIST,                     // 0
        STATE_KEYBOARD,                 // 1
        STATE_WAITING,                  // 2 the lobby server has not answered yet
        STATE_FAILED                    // 3 error message
    };
    enum { NAMES = 5, ROW_NEW_NAME = NAMES, ROWS };

    void Update();                       // 0x919F0
    void Release();                       // 0x20CD0 (the shared empty function)
    bool Activate(bool newAccount, bool personaExists);      // 0x90FC0 (both in the low bytes of the stack arguments)
    void CloseKeyboard();                 // 0x92140 (this EAX): closes the keyboard, back to the list
    void ConfirmName();                 // 0x91F10 (this EBX): checks the typed name and registers the account

    unsigned short *m_text[5];          // +0x04 the five names the server offers (UTF-16, from the text heap)
    // A row of the list.
    struct SItem
    {
        const unsigned short *text;
        bool disabled;                   // the layout of a CMenuItem
        char pad[3];
    };
    SItem m_items[6];                   // +0x18 the list: the five names, then "CHOOSE A NEW NAME"
    short m_pos;                        // +0x48
    short m_count;                      // +0x4A
    unsigned short *m_name;             // +0x4C the name as UTF-16: the account form's, then the typed one
    char  m_state;                      // +0x50 EState
    char  m_newAccount;                       // +0x51 an account is being made: ConfirmName registers it
    char  m_pad52[0x58 - 0x52];         // (up to the next screen of g_screenMgr)
};

#endif

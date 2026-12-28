// The EA account terms / date-of-birth screens (src/frontend/online/eatos.cpp, 0x8DC60-0x90FC0):
// CB3CreateAccount2MenuPageStorage (slot 0 0x8F580, slot 1 0x90A80) enters the player's date of birth, CB3CreateAccount1MenuPageStorage
// (slot 0 0x8E0C0) is a second terms screen.
#ifndef FRONTEND_ONLINE_SCREENS_EATOS_H
#define FRONTEND_ONLINE_SCREENS_EATOS_H

#include "core/inobject.h"
#include "frontend/online/onlinescreens.h"
#include "cg1/lobbyclient.h"

#define g_termsBuffer IN_OBJECT(g_netSession, 0x9844, void **)  // 0x0057C1C4 a buffer from the online library's allocator (g_onlineFree)
#define g_termsRequest IN_OBJECT(g_netSession, 0x9838, ProtoHttpRefT **)  // 0x0057C1B8 the terms download

// The account being created: the two forms below fill it in. It is the part of the menu flow's
// CB3OnlineCreateAccountState (frontend/menuflow.h) from m_month on.
struct SEaAccount
{
    unsigned month;                     // +0x00 the date of birth, 1-12
    unsigned day;                       // +0x04
    int      year;                      // +0x08
    char     name[0x20];                // +0x0C
    char     password[0x20];            // +0x2C
    char     email[0x40];               // +0x4C
    char     parentEmail[0x40];         // +0x8C asked for when the player is a child
    char     country[3];                // +0xCC e.g. "us"
    char     language[3];               // +0xCF e.g. "en"
    bool     spamA;                     // +0xD2 the two "may we write to you" answers
    bool     spamB;                     // +0xD3
    bool     male;                      // +0xD4
    bool     termsAccepted;             // +0xD5
};

// An entry of the screen's input list (0x14 bytes).
struct SEaEntry
{
    const unsigned short *text;         // +0x00
    int            shortened;
    int            items;
    char           style;
    char           kind;                // +0x0D (6)
    char           disabled;
    char           m_pad0F;
    int            value;               // +0x10
    void Init(int textId, char flag, int v);    // 0x8DC60 (this EAX, three stack arguments, ret 0xC)
};

class CB3CreateAccount2MenuPage : public CScreen
{
public:
    void Update();                       // 0x8F580
    void Release();                       // 0x90A80: frees the download's buffers
    void ClampMonth();                  // 0x90B80 (this ECX)
    void ClampDay();                    // 0x90AD0 (this EAX)
    bool IsEmailValid();                // 0x90F20 (this EAX)
    void CheckEmail();                  // 0x90F00 (this EAX): shows whether the e-mail is acceptable
    void FinishEmail();                 // 0x90EB0 (this EAX)
    void OnKeyboardDone();                  // 0x90C50 (this EAX): validates the typed e-mail address

    char      m_pad04[0xb8 - 0x04];
    unsigned short m_phase;             // +0xB8
    char      m_padba[2];
    SEaAccount *m_account;              // +0xBC
    unsigned short m_minDay;            // +0xC0
    unsigned short m_maxDay;            // +0xC2 days in the shown month
    char      m_pad0c4[0xd0 - 0xc4];
    unsigned short *m_typed;            // +0xD0 copy of the typed text
    void     *m_text;                   // +0xD4 the downloaded terms text
    char      m_padd8[0xdc - 0xd8];
    char      m_state;                  // +0xDC
    char      m_dd;                     // +0xDD
    char      m_padde[0xe8 - 0xde];     // (up to the next screen of g_screenMgr)
};


class CB3CreateAccount1MenuPage : public CScreen
{
public:
    void Update();                       // 0x8E0C0
    void Release();                       // 0x20CD0 (the shared empty function)
    bool IsFormValid();                 // 0x8EF30 (this EBX)
    void CheckForm();                   // 0x8EF10 (this EAX): shows whether the form is acceptable
    void FinishForm();                  // 0x8EEC0 (this EAX)
    void OnKeyboardDone();                  // 0x8E8D0 (this EAX)

    char        m_confirm[0xc4 - 0x04]; // +0x04 the confirmation of the password
    SEaAccount *m_account;              // +0xC4
    char        m_state;                // +0xC8
};

// The two screen openers (src/frontend/online/eatos.cpp), called by the account flow state 0x6CC60.
bool __stdcall EaFormShow(CB3CreateAccount1MenuPage *screen, bool flag);     // 0x8DCA0
bool __stdcall EaDobShow(CB3CreateAccount2MenuPage *screen);                 // 0x8F080

#endif

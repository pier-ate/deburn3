// The two pages on which a new EA account is made (0x8DC60-0x90FC0). The first, CB3CreateAccount1MenuPage (accountform.cpp), asks for
// name, password and e-mail address; the second, CB3CreateAccount2MenuPage (accountdetails.cpp), for date of birth, gender, country, language and
// the consent to the terms. The Xbox game never opens either: "create new account" leaves for the Dashboard (flow/newaccount.cpp).
#ifndef FRONTEND_ONLINE_CREATEACCOUNT_H
#define FRONTEND_ONLINE_CREATEACCOUNT_H

#include "core/inobject.h"
#include "frontend/online/onlinescreens.h"
#include "cg1/lobbyclient.h"
#include "frontend/felist.h"            // CFeListPos
#include "frontend/menuoption.h"        // COption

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
    char     parentEmail[0x40];         // +0x8C meant for children; the game never asks for it
    char     country[3];                // +0xCC e.g. "us"
    char     language[3];               // +0xCF e.g. "en"
    bool     contactMe;                     // +0xD2 "contact me about EA products, news and events"
    bool     shareInfo;                     // +0xD3 "share my info with select EA partners"
    bool     male;                      // +0xD4
    bool     termsAccepted;             // +0xD5
};

class CB3CreateAccount2MenuPage : public CScreen
{
public:
    enum ERow
    {
        ROW_MONTH, ROW_DAY, ROW_YEAR, ROW_GENDER, ROW_COUNTRY, ROW_LANGUAGE, ROW_VIEW_TERMS, ROW_ACCEPT_TERMS, ROW_SUBMIT, ROWS,
        ROW_PARENT_EMAIL = 0, ROW_PARENT_SUBMIT = 1     // the form for the parent's e-mail address
    };
    enum EState
    {
        STATE_FORM,                     // 0
        STATE_KEYBOARD,                 // 1 the parent's e-mail address is typed
        STATE_SENDING,                  // 2 the lobby makes the account
        STATE_MESSAGE,                  // 3 an error message
        STATE_LOADING_TERMS,            // 4
        STATE_TERMS,                    // 5 the player reads the terms
        STATE_PARENT_FORM               // 6 nothing opens it from the first form
    };

    void Update();                       // 0x8F580
    void Release();                       // 0x90A80: frees the download's buffers
    void WrapMonth();                  // 0x90B80 (this ECX)
    void WrapDay();                    // 0x90AD0 (this EAX)
    bool IsEmailValid();                // 0x90F20 (this EAX)
    void CheckEmail();                  // 0x90F00 (this EAX): enables SUBMIT when the e-mail address is acceptable
    void FinishEmail();                 // 0x90EB0 (this EAX)
    void OnKeyboardDone();                  // 0x90C50 (this EAX): validates the typed e-mail address

    COption    m_rows[9];               // +0x04 month, day, year, gender, country, language, terms, consent, done
    CFeListPos m_list;                  // +0xB8 the chosen row and the number of rows
    SEaAccount *m_account;              // +0xBC
    unsigned short m_minDay;            // +0xC0
    unsigned short m_maxDay;            // +0xC2 days in the shown month
    unsigned short m_minYear;           // +0xC4
    unsigned short m_maxYear;           // +0xC6
    CFeListPos m_termsList;             // +0xC8 how far the terms are scrolled, and their number of lines
    char      *m_termsUtf8;             // +0xCC the downloaded terms (UTF-8)
    unsigned short *m_typed;            // +0xD0 copy of the typed text
    unsigned short *m_termsText;        // +0xD4 the downloaded terms (UTF-16)
    char      m_padd8[0xdc - 0xd8];
    char      m_state;                  // +0xDC EState
    char      m_messageState;           // +0xDD EState too; written with it, never read
    char      m_padde[0xe4 - 0xde];
    char      m_country;                // +0xE4 the chosen entries of the lists of countries and languages
    char      m_language;               // +0xE5
    char      m_termsArrived;           // +0xE6 the download of the terms is over (it may have failed)
};
typedef char CheckLayout_CB3CreateAccount2MenuPage[sizeof(CB3CreateAccount2MenuPage) == 0xE8 &&
                                                   offsetof(CB3CreateAccount2MenuPage, m_list) == 0xB8 &&
                                                   offsetof(CB3CreateAccount2MenuPage, m_termsArrived) == 0xE6 ? 1 : -1];


class CB3CreateAccount1MenuPage : public CScreen
{
public:
    enum ERow { ROW_NAME, ROW_PASSWORD, ROW_CONFIRM, ROW_EMAIL, ROW_CONTACT_ME, ROW_SHARE_INFO, ROW_CONTINUE, ROWS };
    enum EState
    {
        STATE_FORM,                     // 0
        STATE_KEYBOARD,                 // 1 a field is typed
        STATE_MESSAGE,                  // 2 an entry was refused
        STATE_SENDING                   // 3 waits for the lobby; nothing sets it: the second page sends the account
    };

    void Update();                       // 0x8E0C0
    void Release();                       // 0x20CD0 (the shared empty function)
    bool IsFormValid();                 // 0x8EF30 (this EBX)
    void CheckForm();                   // 0x8EF10 (this EAX): enables CONTINUE when the form is acceptable
    void OnKeyboardCancel();                  // 0x8EEC0 (this EAX)
    void OnKeyboardDone();                  // 0x8E8D0 (this EAX)

    char        m_confirm[0x20];        // +0x04 the confirmation of the password
    COption     m_rows[7];              // +0x24 name, password, confirmation, e-mail, "contact me", "share my info", done
    unsigned short *m_texts[4];         // +0xB0 what the first four rows show (the passwords as stars)
    CFeListPos  m_list;                 // +0xC0 the chosen row and the number of rows
    SEaAccount *m_account;              // +0xC4
    char        m_state;                // +0xC8 EState
    bool        m_nameFixed;            // +0xC9 the name can't be changed; the game always passes false
};
typedef char CheckLayout_CB3CreateAccount1MenuPage[sizeof(CB3CreateAccount1MenuPage) == 0xCC &&
                                                   offsetof(CB3CreateAccount1MenuPage, m_account) == 0xC4 ? 1 : -1];

// The two screen openers (accountform.cpp and accountdetails.cpp), called by the account flow state 0x6CC60.
bool __stdcall EaFormShow(CB3CreateAccount1MenuPage *screen, bool nameFixed); // 0x8DCA0
bool __stdcall EaDobShow(CB3CreateAccount2MenuPage *screen);                 // 0x8F080

#endif

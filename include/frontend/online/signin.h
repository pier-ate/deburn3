// CB3OnlineSignInPage (g_screenMgr+0x684C; entry 0xB3020, slot 0 0xB31D0): the Xbox Live sign-in. The player chooses an
// account and types its passcode with the pad. Source: src/frontend/online/signin.cpp.
#ifndef FRONTEND_ONLINE_SIGNIN_H
#define FRONTEND_ONLINE_SIGNIN_H

#include "cg1/xnetlink.h"                // SXlUserList
#include "frontend/online/onlinescreens.h"

// Why an account was not signed in, as EA's library counts it (XlUserMessageIndex; the order of XlUserDefaultConfig).
enum
{
    ACCOUNTERROR_SERVICE      = 0,      // no connection to Xbox Live
    ACCOUNTERROR_UPDATE       = 1,      // a title update must be installed first
    ACCOUNTERROR_BUSY         = 2,
    ACCOUNTERROR_MUST_READ    = 3,      // a message from Xbox Live must be read first
    ACCOUNTERROR_NEW_MESSAGE  = 4,      // there is a new message
    ACCOUNTERROR_NOT_CURRENT  = 5,      // the account must be recovered
    ACCOUNTERROR_PASS_CODE    = 6,      // wrong pass code
    ACCOUNTERROR_ELSEWHERE    = 7,      // another person signed in with the account
    ACCOUNTERROR_NO_ACCOUNTS  = 8       // the accounts cannot be read
};

// Maps an ACCOUNTERROR_ to the screen's EMessage (0xB2FB0, kind in EAX).
int OnlineMessageGroup(unsigned kind);

class CB3OnlineSignInPage : public CScreen
{
public:
    enum EState
    {
        STATE_CONNECTING,               // 0 the network starts
        STATE_ACCOUNTS,                 // 1 the list of accounts
        STATE_SIGNING_IN,               // 2 waits, at most 12 seconds for all tries together
        STATE_PASS_CODE,                // 3
        STATE_PROMPT,                   // 4 a message that goes back to the list; nothing sets it
        STATE_ERROR,                    // 5 an EMessage is shown
        STATE_ASK_LEAVE                 // 6 "leave for the Dashboard?"
    };
    enum EMessage                       // the entries of g_onlineMessages
    {
        MESSAGE_CANNOT_CONNECT,         // 0
        MESSAGE_UPDATE_REQUIRED,        // 1
        MESSAGE_SERVICE_BUSY,           // 2
        MESSAGE_MUST_READ,              // 3 there is a message from Xbox Live that must be read first
        MESSAGE_NEW_MESSAGE,            // 4 "Would you like to read it now?"
        MESSAGE_NOT_CURRENT,            // 5 the account must be recovered
        MESSAGE_WRONG_PASS_CODE,        // 6
        MESSAGE_TOO_MANY_PASS_CODES,    // 7
        MESSAGE_SIGNED_IN_ELSEWHERE,    // 8
        MESSAGE_LOAD_FAILED             // 9
    };
    enum EExit                          // where "yes" of STATE_ASK_LEAVE leads
    {
        EXIT_NEW_ACCOUNT,               // 0 the Dashboard's page for a new account
        EXIT_MANAGE_ACCOUNTS,           // 1 the Dashboard's Xbox Live menu
        EXIT_TITLE_UPDATE,              // 2
        EXIT_MESSAGE                    // 3 the Dashboard's page that fits the message (XlUserLaunch)
    };

    void Update();                       // 0xB31D0
    void Release();                       // 0x20CD0 (the shared empty function)
    bool Activate();                    // 0xB3020 (this ESI): returns true

    void UpdateSessionStart();                  // 0xB44D0 (this ESI): STATE_CONNECTING
    void PollExitPrompt();              // 0xB4590 (this ESI): the exit prompt's result
    void ShowAccountList();                  // 0xB3340 (this on the stack, ret 4)
    void PollUserState();               // 0xB3A80 (this EBX): maps the Live user's state/error to a message prompt
    void ShowPasscode();                  // 0xB3E70 (this on the stack, ret 4)
    void UpdateAccountList();                  // 0xB34F0 (this on the stack, ret 4)
    void PollErrorPrompt();                  // 0xB3C40 (this ESI)
    void UpdatePasscode();                  // 0xB4350 (this EDI)

    char m_accountName[0x32];           // +0x004 the account that signs in
    char m_password[0x36];              // +0x036 only emptied, when the screen opens. 0x32 long at most: +0x068 is a flag (flow/signin.cpp)
    SXlUserList m_users;                // +0x06C the accounts on this console; its list of names runs on into the next member
    const char *m_moreNames[39];        // +0x074
    int  m_state;                       // +0x110 an EState
    int  m_error;                       // +0x114 the EMessage that is shown
    char m_pad118[0x17C - 0x118];
    CMenuItem m_items[42];              // +0x17C the sign-in menu: two fixed entries, then one per user
    CFeListPos m_list;                  // +0x2CC
    unsigned short *m_texts[40];        // +0x2D0 the users' names as UTF-16
    unsigned short *m_promptText;       // +0x370 "enter pass code for <account>"
    int  m_account;                     // +0x374 the chosen user
    int  m_passcodeFailures;            // +0x378 wrong pass codes
    int  m_exitResult;                  // +0x37C the screen result to leave with when the player stays in the game
    int  m_exitAction;                  // +0x380 an EExit
    char m_passcode[8];                 // +0x384 the four inputs typed, as OnlineReadPadChar counts them
    int  m_passcodeLength;                         // +0x38C how many of them
    int  m_waitFrames;                         // +0x390 updates spent in STATE_SIGNING_IN since the screen opened
};
typedef char CheckSize_COnlineScreen3ABE34[sizeof(CB3OnlineSignInPage) == 0x394 ? 1 : -1];

// The question before leaving for the dashboard (0xB4520, no arguments).
void OnlineAskLeaveForDashboard();

// 0x63B00 (this=EAX: g_frontEndShared, result=ECX, flag=DL): starts the fade-out with `result`.
void FeStartScreenBack(CFrontEndShared *fade, int result, bool flag);

#endif

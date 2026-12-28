// CB3OnlineSignInPage (g_screenMgr+0x684C; entry 0xB3020, slot 0 0xB31D0): the Xbox Live sign-in. The player chooses an
// account and types its passcode with the pad. Source: src/frontend/online/signin.cpp.
#ifndef FRONTEND_ONLINE_SIGNIN_H
#define FRONTEND_ONLINE_SIGNIN_H

#include "cg1/xnetlink.h"                // SXlUserList
#include "frontend/online/onlinescreens.h"

// Maps a kind of sign-in error to the screen's message (0xB2FB0, kind in EAX).
int OnlineMessageGroup(unsigned kind);

class CB3OnlineSignInPage : public CScreen
{
public:
    void Update();                       // 0xB31D0
    void Release();                       // 0x20CD0 (the shared empty function)
    bool Activate();                    // 0xB3020 (this ESI): returns true

    void UpdateSessionStart();                  // 0xB44D0 (this ESI): starts the lobby connection
    void PollExitPrompt();              // 0xB4590 (this ESI): the exit prompt's result
    void ShowAccountList();                  // 0xB3340 (this on the stack, ret 4)
    void PollUserState();               // 0xB3A80 (this EBX): maps the Live user's state/error to a message prompt
    void ShowPasscode();                  // 0xB3E70 (this on the stack, ret 4)
    void UpdateAccountList();                  // 0xB34F0 (this on the stack, ret 4)
    void PollErrorPrompt();                  // 0xB3C40 (this ESI)
    void UpdatePasscode();                  // 0xB4350 (this EDI)

    char m_accountName[0x32];           // +0x004 the account that signs in
    char m_password[0x36];              // +0x036 only emptied, when the screen opens; its real size is not known
    SXlUserList m_users;                // +0x06C the accounts on this console; its list of names runs on into the next member
    const char *m_moreNames[39];        // +0x074
    int  m_state;                        // +0x110 0 to 6, listed at Update in signin.cpp
    int  m_error;                         // +0x114 the message group (OnlineMessageGroup)
    char m_pad118[0x17C - 0x118];
    CMenuItem m_items[42];              // +0x17C the sign-in menu: two fixed entries, then one per user
    CFeListPos m_list;                  // +0x2CC
    unsigned short *m_texts[40];        // +0x2D0 the users' names as UTF-16
    unsigned short *m_promptText;       // +0x370 the texts of the messages
    int  m_account;                     // +0x374 the chosen user
    int  m_passcodeFailures;                         // +0x378 retry count
    int  m_exitResult;                         // +0x37C the screen result to leave with
    int  m_exitAction;                         // +0x380 the exit action (0/1: launch the dashboard, 2: get the title update, 3: see PollExitPrompt)
    char m_passcode[8];                 // +0x384 the passcode text ("0000")
    int  m_passcodeLength;                         // +0x38C
    int  m_waitFrames;                         // +0x390
};
typedef char CheckSize_COnlineScreen3ABE34[sizeof(CB3OnlineSignInPage) == 0x394 ? 1 : -1];

// The question before leaving for the dashboard (0xB4520, no arguments).
void OnlineShowBackPrompt();

// 0x63B00 (this=EAX: g_feFade, result=ECX, flag=DL): starts the fade-out with `result`.
void FeStartScreenBack(CFeFade *fade, int result, bool flag);

#endif

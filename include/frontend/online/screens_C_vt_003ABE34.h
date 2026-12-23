// The Xbox Live sign-in / account screen C_vt_003ABE34 (g_screenMgr+0x684C; entry 0xB3020, slot 0
// 0xB31D0). Source: src/frontend/online/C_vt_003ABE34.cpp.
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003ABE34_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003ABE34_H

#include "frontend/online/onlinescreens.h"

// Maps a lobby error category to the screen's message group (0xB2FB0, kind in EAX).
int OnlineMessageGroup(unsigned kind);

class COnlineScreen3ABE34 : public CScreen
{
public:
    void Slot0();                       // 0xB31D0
    void Slot1();                       // 0x20CD0 (the shared empty function)
    bool Activate();                    // 0xB3020 (this ESI; p49_hot: now bool, `mov al,1`)

    void Func_B44D0();                  // 0xB44D0 (this ESI): starts the lobby connection
    void PollExitPrompt();              // 0xB4590 (this ESI): the exit prompt's result
    void Func_B3340();                  // 0xB3340 (this on the stack, ret 4)
    void PollUserState();               // 0xB3A80 (this EBX; p52_hot): maps the Live user's state/error to a message prompt
    void Func_B3E70();                  // 0xB3E70 (this on the stack, ret 4; not decompiled)
    void Func_B34F0();                  // 0xB34F0 (this on the stack, ret 4; not decompiled)
    void Func_B3C40();                  // 0xB3C40 (this ESI; not decompiled)
    void Func_B4350();                  // 0xB4350 (this EDI; not decompiled)

    char m_pad04[0x6C - 0x04];
    int  m_userCount;                   // +0x06C the signed-in users: an SXlUserList (cg1/xnetlink.h)
    const char *m_userNames[40];        // +0x070
    int  m_110;                         // +0x110
    int  m_114;                         // +0x114 the message group (OnlineMessageGroup)
    char m_pad118[0x17C - 0x118];
    CMenuItem m_items[42];              // +0x17C the sign-in menu: two fixed entries, then one per user
    CFeListPos m_list;                  // +0x2CC
    unsigned short *m_texts[42];        // +0x2D0 the users' names as UTF-16
    int  m_378;                         // +0x378 retry count
    int  m_37c;                         // +0x37C the screen result to leave with
    int  m_380;                         // +0x380 the exit action (0/1: launch the dashboard, 2: log off)
    char m_passcode[8];                 // +0x384 the passcode text ("0000")
    int  m_38c;                         // +0x38C
    int  m_390;                         // +0x390
};
typedef char CheckSize_COnlineScreen3ABE34[sizeof(COnlineScreen3ABE34) == 0x394 ? 1 : -1];

// The "go back" prompt shared by the screen's states (0xB4520, no arguments).
void OnlineShowBackPrompt();

// 0x63B00 (this=EAX: g_feFade, result=ECX, flag=DL): starts the fade-out with `result`.
void FeStartScreenBack(CFeFade *fade, int result, bool flag);

#endif

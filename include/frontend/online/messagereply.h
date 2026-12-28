// CB3OnlineReadMailMenuPage (g_screenMgr+0x6DF4, size 0x2C): shows a message from another player, with a menu to answer
// it, mute the sender, report the sender or leave. Source: src/frontend/online/messagereply.cpp.
#ifndef FRONTEND_ONLINE_MESSAGEREPLY_H
#define FRONTEND_ONLINE_MESSAGEREPLY_H

#include "frontend/online/onlinescreens.h"
#include "frontend/screenmgr.h"          // CMenuItem

class CB3OnlineReadMailMenuPage : public CScreen
{
public:
    void Update();                       // 0xAF960 (this ECX): runs the state handler during phase 5
    void Release();                       // 0x20CD0 (the shared empty function)
    void CancelWait();                  // 0xAFBE0 (this ECX): leaves state 1, hides the 0xF40 widget
    void PollPrompt();                  // 0xAFB60 (this on the stack, ret 4): state 5
    void PollResultPrompt();                  // 0xB0160 (this unused): state 2, accepts when the prompt answers

    void UpdateMenu();                      // 0xAFCD0 (this EAX)
    void UpdateKeyboard();                      // 0xAFF30 (this on the stack, ret 4)
    void PollLeavePrompt();                      // 0xB03B0 (this on the stack, ret 4)
    void PollMutePrompt();                      // 0xB0270 (this EBX)
    bool Activate();                    // 0xAF7B0 (this on the stack, ret 4): makes the screen current and builds its widgets
    void SendEnteredText();             // 0xAF9E0 (this EBX)

    CFeListPos m_list;                  // +0x04 the menu cursor (pos, count)
    CMenuItem  m_items[4];              // +0x08 the buttons of the menu shown by Activate
    int  m_state;                       // +0x28 0 the menu, 1 the keyboard, 2 a result message, 3 "leave?", 4 "mute?", 5 waiting
};
typedef char CheckSize_COnlineScreen3ABE14[sizeof(CB3OnlineReadMailMenuPage) == 0x2c ? 1 : -1];

// 0xB01F0: says whether the sender's messages are blocked now (`variant` = it worked); a callback stored in
// the buddy client's m_muteDone (0x57C2BC) by 0xB0270.
void MailBanBuddyCallback(bool variant, void *user);    // cb(ok, user) of the buddy client

// 0xAFC00 (cdecl callback, no direct callers): says whether a message was sent (`online`: text 0x2D, else
// 0xBB / 0xBA by `mode`) and clears the mark of the roster row `index` when it is visible.
void SentMailCallback(bool online, int index, int mode, void *user);

#endif

// CB3OnlineReadMailMenuPage (g_screenMgr+0x6DF4, size 0x2C): shows a message from another player, with a menu to answer
// it, block the sender's messages, report the sender or leave. Source: src/frontend/online/messagereply.cpp.
#ifndef FRONTEND_ONLINE_MESSAGEREPLY_H
#define FRONTEND_ONLINE_MESSAGEREPLY_H

#include "frontend/online/onlinescreens.h"
#include "frontend/screenmgr.h"          // CMenuItem

class CB3OnlineReadMailMenuPage : public CScreen
{
public:
    enum ERow { ROW_CLOSE, ROW_REPLY, ROW_BLOCK, ROW_REPORT, ROWS };    // the menu
    enum EState
    {
        STATE_MENU,                     // 0
        STATE_KEYBOARD,                 // 1 the answer is typed
        STATE_BLOCKED,                  // 2 says whether the sender's messages are blocked; then the screen leaves
        STATE_ASK_CLOSE,                // 3 "closing deletes the message"
        STATE_ASK_BLOCK,                // 4
        STATE_SENDING                   // 5 says what became of the answer
    };

    void Update();                       // 0xAF960 (this ECX): runs the state's handler while the screen is shown
    void Release();                       // 0x20CD0 (the shared empty function)
    void CloseKeyboard();                  // 0xAFBE0 (this ECX): hides the keyboard, back to the menu
    void PollPrompt();                  // 0xAFB60 (this on the stack, ret 4): STATE_SENDING
    void PollResultPrompt();                  // 0xB0160 (this unused): STATE_BLOCKED, leaves when the prompt is answered

    void UpdateMenu();                      // 0xAFCD0 (this EAX)
    void UpdateKeyboard();                      // 0xAFF30 (this on the stack, ret 4)
    void PollLeavePrompt();                      // 0xB03B0 (this on the stack, ret 4): STATE_ASK_CLOSE
    void PollBlockQuestion();                      // 0xB0270 (this EBX): STATE_ASK_BLOCK
    bool Activate();                    // 0xAF7B0 (this on the stack, ret 4): makes the screen current and builds its widgets
    void SendEnteredText();             // 0xAF9E0 (this EBX)

    CFeListPos m_list;                  // +0x04 the menu cursor (pos, count)
    CMenuItem  m_items[4];              // +0x08 the buttons of the menu shown by Activate
    int  m_state;                       // +0x28 EState
};
typedef char CheckSize_COnlineScreen3ABE14[sizeof(CB3OnlineReadMailMenuPage) == 0x2c ? 1 : -1];

// 0xB01F0: says whether the sender's messages are blocked now (`worked`); a callback stored in
// the buddy client's m_muteDone (0x57C2BC) by 0xB0270.
void MailBanBuddyCallback(bool worked, void *user);

// 0xAFC00 (cdecl callback, no direct callers): says whether a message was sent (if not, `error` is an EOnlineError)
// and clears the mark of the roster row `index` when it is visible.
void SentMailCallback(bool sent, int index, int error, void *user);

#endif

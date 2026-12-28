// The "feedback" screen CB3OnlineFeedbackPage (g_screenMgr+0x6BE0): praise for a player or a complaint about one, from a
// list of reasons (m_mode 1: about an offensive message, sent here; otherwise CLobbyClient::ReportPlayer sends it).
// Source: src/frontend/online/reportplayer.cpp.
#ifndef FRONTEND_ONLINE_REPORTPLAYER_H
#define FRONTEND_ONLINE_REPORTPLAYER_H

#include "frontend/online/onlinescreens.h"

// 0x97FF0: dst = fmt with %1 = *a and %2 = *b (a=EAX, dst, fmt and b on the stack); null texts read as "".
void OnlineFormatPair(const unsigned short *const *a, unsigned short *dst, const unsigned short *fmt,
                      const unsigned short *const *b);

class CB3OnlineFeedbackPage : public CScreen
{
public:
    void Update();                       // 0x97AF0 (this ECX)
    void Release();                       // 0x20CD0 (the shared empty function)
    bool Activate(const unsigned short *persona, int mode);  // 0x977D0 (callers: online flow states)
    void PollList();                    // 0x97B40 (this on the stack, ret 4): up/down/accept/back on the reasons
    void PollDone();                    // 0x97E30 (this on the stack, ret 4): "feedback has been sent" until accept
    void PollPrompt();                  // 0x97EE0 (this ESI): the "send report?" prompt

    CMenuItem  m_items[8];              // +0x04 (8 bytes each: text, disabled, highlight)
    CFeListPos m_list;                  // +0x44 pos, count
    const unsigned short *m_title;      // +0x48 "%1 - %2" formatted title
    const char *m_persona;              // +0x4C
    int        m_state;                 // +0x50 0: choosing, 1: the question before a complaint, 2: sent
    int        m_mode;                  // +0x54 1: only the reason "offensive message", 0: the seven others, else all
    int        m_pad58;                    // +0x58 (up to the next screen of g_screenMgr)
};
typedef char CheckSize_COnlineScreen3ABE04[sizeof(CB3OnlineFeedbackPage) == 0x5c ? 1 : -1];

#endif

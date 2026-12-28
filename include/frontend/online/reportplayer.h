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
    enum EState
    {
        STATE_LIST,                     // 0
        STATE_ASK,                      // 1 the question before a complaint
        STATE_SENT                      // 2 "feedback has been sent"
    };
    enum EReason                        // the list, from the top; the first two are praise, the others complaints
    {
        REASON_GOOD_ATTITUDE, REASON_GREAT_SESSION, REASON_BAD_NAME, REASON_CHEATING, REASON_SCREAMING,
        REASON_HARASSMENT, REASON_CURSING, REASON_OFFENSIVE_MESSAGE,
        REASONS
    };
    enum EMode
    {
        MODE_PLAYER,                    // 0 all reasons but the message
        MODE_MESSAGE,                   // 1 after a message was read: only "offensive message"
        MODE_LOBBY_PLAYER               // 2 from a lobby, where messages are typed too: all reasons
    };

    void Update();                       // 0x97AF0 (this ECX)
    void Release();                       // 0x20CD0 (the shared empty function)
    bool Activate(const unsigned short *persona, int mode);  // 0x977D0 (callers: online flow states); `persona` is really UTF-8
    void PollList();                    // 0x97B40 (this on the stack, ret 4): up/down/accept/back on the reasons
    void PollDone();                    // 0x97E30 (this on the stack, ret 4): "feedback has been sent" until accept
    void PollPrompt();                  // 0x97EE0 (this ESI): the "send report?" prompt

    CMenuItem  m_items[8];              // +0x04 the reasons
    CFeListPos m_list;                  // +0x44 pos, count
    const unsigned short *m_personaText;      // +0x48 the player's name in UTF-16, the second half of the title
    const char *m_persona;              // +0x4C the same in UTF-8, for the report
    int        m_state;                 // +0x50 EState
    int        m_mode;                  // +0x54 EMode: which reasons the list has
    int        m_pad58;                    // +0x58 (up to the next screen of g_screenMgr)
};
typedef char CheckSize_COnlineScreen3ABE04[sizeof(CB3OnlineFeedbackPage) == 0x5c ? 1 : -1];

#endif

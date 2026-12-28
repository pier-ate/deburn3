// CB3OnlineLoginToLobbyPage (0xA52F0-0xA6140): "SIGNING IN TO EA". Logs in to EA's lobby. When the server asks for it, the
// screen downloads EA's terms and lets the player accept them, or asks the two questions about mail and data sharing.
#ifndef FRONTEND_ONLINE_TERMS_H
#define FRONTEND_ONLINE_TERMS_H

#include "core/inobject.h"
#include "frontend/online/onlinescreens.h"
#include "frontend/textboxparams.h"
#include "cg1/lobbyclient.h"

#define g_termsBuffer IN_OBJECT(g_netSession, 0x9844, void **)  // 0x0057C1C4 a buffer from the online library's allocator (g_onlineFree)
#define g_termsRequest IN_OBJECT(g_netSession, 0x9838, ProtoHttpRefT **)  // 0x0057C1B8 the terms download

extern CFeTextBoxParams g_feTextBoxParams;      // 0x00571DA0 (written before each 0x1C2790 call)
extern CVec2 g_termsPanelPivot;               // 0x004A3000 (0, 0)

class CB3OnlineLoginToLobbyPage : public CScreen
{
public:
    enum EState                         // m_state
    {
        STATE_WAIT_LOBBY    = 0,        // logging in to EA's lobby
        STATE_ERROR         = 7,        // the message says why it failed
        STATE_LOGGED_IN     = 8,        // the friends' client connects; then the screen leaves
        STATE_LOADING_TERMS = 9,
        STATE_TERMS         = 10,       // the player reads the terms
        STATE_ASK_NEWS      = 11,       // "contact me about EA products"
        STATE_ASK_SHARE     = 12,       // "share my info with EA partners"
        STATE_LAST_MESSAGE  = 13        // nothing sets it
    };

    void Update();                       // 0xA5500
    void Release();                       // the vtable slot holds 0xA57A0, FreeBuffers itself
    void PollNewsQuestion();                  // 0xA5E30 (this ESI)
    void AskShareInfo();           // 0xA5E70 (this EAX)
    void AskNews();        // 0xA5D80 (this EAX): asks the first question (news from EA)
    void PollDone();                    // 0xA60C0
    void FreeBuffers();                 // 0xA57A0 (this ECX)
    void HandleLobbyStatus();           // 0xA6030 (this EAX): lobby ready -> start the download / connect the buddy client
    void PollDownload();                // 0xA5890 (this EAX): the terms text arrived or failed
    void ShowTermsText();               // 0xA59A0 (this EAX): the text box with the scroll bar
    void PollShareInfoQuestion(); // 0xA5EE0 (this on the stack): the answer to the second question
    void PollTermsText();               // 0xA5AA0 (this EAX): scrolls the terms text

    unsigned short *m_unusedText;               // +0x04 this screen's slice of the front-end text heap
    const char *m_name;                 // +0x08 persona (OnlineTermsShow)
    const char *m_password;                  // +0x0C its password
    bool  m_flag;                       // +0x10 no reader found
    char  m_state;                      // +0x11 EState
    bool  m_wantsNews;                     // +0x12
    bool  m_sharesInfo;                   // +0x13
    void *m_text;                       // +0x14 the downloaded terms text
    void *m_download;                   // +0x18 the lobby client's web buffer
    CFeListPos m_list;                  // +0x1C scroll bar list
};

typedef char CheckOff_AC0C0_state[offsetof(CB3OnlineLoginToLobbyPage, m_state) == 0x11 ? 1 : -1];

void StartTosDownload();                // 0xA5800

#endif

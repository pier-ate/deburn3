// The online terms-of-service screen CB3OnlineLoginToLobbyPageStorage (0xA52F0-0xA6140):
// downloads the EA terms text over HTTP and asks the player to accept.
#ifndef FRONTEND_ONLINE_TERMS_H
#define FRONTEND_ONLINE_TERMS_H

#include "core/inobject.h"
#include "frontend/online/onlinescreens.h"
#include "cg1/lobbyclient.h"

#define g_termsBuffer IN_OBJECT(g_netSession, 0x9844, void **)  // 0x0057C1C4 a buffer from the online library's allocator (g_onlineFree)
#define g_termsRequest IN_OBJECT(g_netSession, 0x9838, ProtoHttpRefT **)  // 0x0057C1B8 the terms download

// The text-box parameter block at 0x571DA0 (written before each 0x1C2790 call).
struct CFeTextBoxParams
{
    CVec2  offset;                      // +0x00
    float  size;                        // +0x08 32.0
    float  scale;                       // +0x0C 1.0
    CFont *font;                        // +0x10 g_graphicsManager.m_font
    short  a;                           // +0x14 -1
    short  b;                           // +0x16 -1
};
extern CFeTextBoxParams g_feTextBoxParams;      // 0x00571DA0
extern CVec2 g_termsPanelPivot;               // 0x004A3000 (0, 0)

class CB3OnlineLoginToLobbyPage : public CScreen
{
public:
    void Update();                       // 0xA5500
    void Release();                       // the vtable slot holds 0xA57A0, FreeBuffers itself
    void PollAccept();                  // 0xA5E30 (this ESI)
    void ShowDeclinePrompt();           // 0xA5E70 (this EAX)
    void ShowLoadFailedPrompt();        // 0xA5D80 (this EAX)
    void PollDone();                    // 0xA60C0
    void FreeBuffers();                 // 0xA57A0 (this ECX)
    void HandleLobbyStatus();           // 0xA6030 (this EAX): lobby ready -> start the download / connect the buddy client
    void PollDownload();                // 0xA5890 (this EAX): the terms text arrived or failed
    void ShowTermsText();               // 0xA59A0 (this EAX): the text box with the scroll bar
    void PollTermsPrompt(); // 0xA5EE0 (this on the stack): the accept / decline prompt answer
    void PollTermsText();               // 0xA5AA0 (this EAX): scrolls the terms text, state 10

    unsigned short *m_04;               // +0x04 this screen's slice of the front-end text heap
    const char *m_name;                 // +0x08 persona (OnlineTermsShow)
    const char *m_tag;                  // +0x0C
    bool  m_flag;                       // +0x10
    char  m_state;                      // +0x11
    bool  m_agreed;                     // +0x12
    bool  m_accepted;                   // +0x13
    void *m_text;                       // +0x14 the downloaded terms text
    void *m_download;                   // +0x18 the lobby client's web buffer
    CFeListPos m_list;                  // +0x1C scroll bar list
};

typedef char CheckOff_AC0C0_state[offsetof(CB3OnlineLoginToLobbyPage, m_state) == 0x11 ? 1 : -1];

void StartTosDownload();                // 0xA5800

#endif

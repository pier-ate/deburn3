// The online terms-of-service screen C_vt_003AC0C0 (config/tu_split.csv tu 260, 0xA52F0-0xA6140):
// downloads the EA terms text over HTTP and asks the player to accept. Layout from the member
// offsets in the TU's functions.
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003AC0C0_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003AC0C0_H

#include "frontend/online/onlinescreens.h"
#include "cg1/lobbyclient.h"

extern void          *g_fe_57C1C4;      // 0x0057C1C4 a buffer from the online library's allocator (g_onlineFree)
extern ProtoHttpRefT *g_fe_57C1B8;      // 0x0057C1B8 the terms download

class COnlineScreen3AC0C0 : public CScreen
{
public:
    void Slot0();                       // 0xA5500 (not decompiled yet)
    void Slot1();                       // 0x20CD0 (the shared empty function)
    void PollAccept();                  // 0xA5E30 (this ESI)
    void ShowDeclinePrompt();           // 0xA5E70 (this EAX)
    void ShowLoadFailedPrompt();        // 0xA5D80 (this EAX)
    void PollDone();                    // 0xA60C0
    void FreeBuffers();                 // 0xA57A0 (this ECX)

    char  m_pad04[0x11 - 0x04];
    char  m_state;                      // +0x11
    char  m_agreed;                     // +0x12
    char  m_pad13;
    void *m_text;                       // +0x14 the downloaded terms text
};

#endif

// CB3OnlineConnectingPage (g_screenMgr+0x6840; src/frontend/online/connecting.cpp, 0x95F10-0x967D0): "CONNECTING TO EA".
// Waits for Xbox Live, then connects to EA's lobby server.
#ifndef FRONTEND_ONLINE_CONNECTING_H
#define FRONTEND_ONLINE_CONNECTING_H

#include "core/inobject.h"
#include "frontend/online/onlinescreens.h"
#include "cg1/xnetlink.h"

class CB3OnlineConnectingPage : public CScreen
{
public:
    void Update();                       // 0x964F0
    void Release();                       // 0x20CD0 (the shared empty function)
    bool Activate();                    // 0x95F10 (this EAX)
    bool Activate2();                   // 0x96120 (this EBX)
    bool StartConnect();                // 0x962C0 (this on the stack)
    void PollAuth();                    // 0x96520 (this EBX): m_phase 0..2
    static void PollConnected();        // 0x966F0 (no this: tail-jumped from Update)

    char m_state;                       // +0x04 0: starting the net session (PollAuth), 1: connecting to the lobby server (PollConnected)
    char m_phase;                       // +0x05 the step of PollAuth
    char m_pad06[2];
    const unsigned short *m_text;       // +0x08 the help bar's text
};
typedef char CheckSize_CB3OnlineConnectingPage[sizeof(CB3OnlineConnectingPage) == 0xC ? 1 : -1];


#define g_netConnecting IN_OBJECT(g_netSession, 0x30dc9, bool *)  // 0x005A3749
class CXNetLink;
#ifndef OWN_g_xnetLink
#define g_xnetLink IN_OBJECT(g_netSession, 0x92a8, class CXNetLink *)  // 0x0057BC28 (= g_netSession+0x92A8)
#else
extern class CXNetLink g_xnetLink;  // 0x0057BC28
#endif

#endif

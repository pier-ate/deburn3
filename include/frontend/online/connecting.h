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
    enum EState
    {
        STATE_STARTING_NETWORK,         // 0
        STATE_CONNECTING                // 1 to the lobby server
    };
    enum EPhase                         // the steps of STATE_STARTING_NETWORK, made for the order 0, 2, 1, 3; Activate begins with 1
    {
        PHASE_LINK,                     // 0 waits for the Xbox Live link; nothing sets it
        PHASE_MANAGER,                  // 1 starts the net session's manager
        PHASE_SESSION,                  // 2 prepares the net session; only step 0 leads to it
        PHASE_STARTED                   // 3
    };

    void Update();                       // 0x964F0
    void Release();                       // 0x20CD0 (the shared empty function)
    bool Activate();                    // 0x95F10 (this EAX)
    bool ActivateConnecting();                   // 0x96120 (this EBX)
    bool StartConnect();                // 0x962C0 (this on the stack)
    void PollStartNetwork();                    // 0x96520 (this EBX): STATE_STARTING_NETWORK; no signing in
    static void PollConnected();        // 0x966F0 (no this: tail-jumped from Update)

    char m_state;                       // +0x04 EState
    char m_phase;                       // +0x05 EPhase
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

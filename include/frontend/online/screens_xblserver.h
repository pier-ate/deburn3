// The Xbox Live server-connect screen C_vt_003ABE44 (g_screenMgr+0x6840; src/frontend/online/xblserver.cpp,
// 0x95F10-0x967D0).
#ifndef FRONTEND_ONLINE_SCREENS_XBLSERVER_H
#define FRONTEND_ONLINE_SCREENS_XBLSERVER_H

#include "core/inobject.h"
#include "frontend/online/onlinescreens.h"
#include "cg1/xnetlink.h"

class COnlineScreen3ABE44 : public CScreen
{
public:
    void Slot0();                       // 0x964F0
    void Slot1();                       // 0x20CD0 (the shared empty function)
    bool Activate();                    // 0x95F10 (this EAX)
    bool Activate2();                   // 0x96120 (this EBX)
    bool StartConnect();                // 0x962C0 (this on the stack)
    void PollAuth();                    // 0x96520 (this EBX): m_phase 0..2
    static void PollConnected();        // 0x966F0 (no this: tail-jumped from Slot0)

    char m_state;                       // +0x04 (0: authenticating, 1: connected)
    char m_phase;                       // +0x05
    char m_pad06[0xc - 0x06];           // (p5x: up to the next screen of g_screenMgr)
};


#define g_fe_5A3749 IN_OBJECT(g_netSession, 0x30dc9, bool *)  // 0x005A3749
class CXNetLink;
#ifndef OWN_g_xnetLink
#define g_xnetLink IN_OBJECT(g_netSession, 0x92a8, class CXNetLink *)  // 0x0057BC28 (= g_netSession+0x92A8)
#else
extern class CXNetLink g_xnetLink;  // 0x0057BC28 (config/inobject_keep.txt)
#endif

#endif

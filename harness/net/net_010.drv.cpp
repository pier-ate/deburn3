// Harness driver for src/net/net_010.cpp. CNetSession::ResetMessages: this=ESI (0xFD6BC: session
// in EAX moved to ESI; 0x1B7A6A). CNetPlayer::ResetMessages is only called from it.
#include "net/netsession_min.h"

#define V(c, n) void c::Vfn##n() {}
V(CNetTransport, 00) V(CNetTransport, 01) V(CNetTransport, 02) V(CNetTransport, 03)
V(CNetTransport, 04) V(CNetTransport, 05) V(CNetTransport, 06) V(CNetTransport, 07)
V(CNetTransport, 08) V(CNetTransport, 09) V(CNetTransport, 10) V(CNetTransport, 11)
V(CNetTransport, 12)
void CNetTransport::Reset() {}
CNetTransport g_transport;

void Fd6b0(CNetSession *s, int *p)
{
    *p = 0;
    s->ResetMessages();
    *p = 1;
}

extern "C" __declspec(dllexport) void HarnessEntry(CNetSession *s, int *p)
{
    Fd6b0(s, p);
    s->m_transport = &g_transport;
    s->ResetMessages();
    s->m_hostPlayerId = 2;
}

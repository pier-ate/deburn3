// Harness driver for src/net/resetmessages.cpp. CNetSession::ResetMessages: this=ESI (0xFD6BC: session
// in EAX moved to ESI; 0x1B7A6A). CNetPlayer::ResetMessages is only called from it.
#include "net/netsession_min.h"

class CTransportStub : public CNetTransport
{
public:
    void Disconnect() {}
    void SendTo(const void *, int, DWORD, WORD) {}
    int  RecvFrom(void **, DWORD *, DWORD *) { return 0; }
    void Vfn03() {}
    void Vfn04(int) {}
    bool Vfn05() { return false; }
    void Vfn06() {}
    void Vfn07() {}
    int  GetType(int, int) { return 1; }
    int  Vfn09() { return 4; }
    int  Send(const void *, int) { return 2; }
    int  Recv(void *, int) { return 3; }
    void Vfn12(int) {}
    void Vfn13() {}
};
CTransportStub g_transport;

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

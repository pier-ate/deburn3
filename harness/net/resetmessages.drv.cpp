// Harness driver for src/net/resetmessages.cpp. CNetSession::ResetMessages: this=ESI (0xFD6BC: session
// in EAX moved to ESI; 0x1B7A6A). CNetPlayer::ResetMessages is only called from it.
#include "net/netsession_min.h"

class CTransportStub : public CNetTransport
{
public:
    void Release() {}
    void SendTo(const void *, int, DWORD, WORD) {}
    int  ReceiveFrom(void **, DWORD *, DWORD *) { return 0; }
    void SuspendSocket() {}
    void ResumeSocket(int) {}
    bool SocketIsSuspended() { return false; }
    void TCPCreate() {}
    void TCPDestroy() {}
    int  Connect(int, int) { return 1; }
    int  Disconnect() { return 4; }
    int  Send(const void *, int) { return 2; }
    int  Receive(void *, int) { return 3; }
    void ChangePort(int) {}
    void ClearSendBuffer() {}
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

// Xbox Live network link (vtable 0x3AC7CC, 14 slots), src/cg1/online/C_vt_003AC7CC.cpp
// (config/tu_split.csv tu 531, 0x1B5D90-0x1B6640). One instance lives in the net session at
// +0x92A8 (0x57BC28). It brings up EA's NetConn, reads the signed-in Xbox Live users and owns the
// game's UDP socket (sendto/recvfrom on a non-blocking socket, plus the stream send/recv slots).
//
// The empty slots (3, 4, 5, 6, 7, 9, 12, 13) are the transport interface's defaults; the game's
// copies are ICF-folded (0x20CD0, 0x249B0, 0x23C10, 0x1F30D0). The interface is CNetTransport
// below, which the net session holds at +0x7C (net/netsession_min.h).
#ifndef CG1_XNETLINK_H
#define CG1_XNETLINK_H

#include <xtl.h>
#include <winsockx.h>
#include "cg1/netconn.h"

// Results of CXNetLink::Connect().
enum EXNetLinkStatus
{
    XNETLINK_CONNECTED = 1,             // a step completed (or the link came up)
    XNETLINK_READY     = 2,             // already up
    XNETLINK_FAILED    = 3,
};

// The signed-in user list handed to UpdateUsers: a count and that many name pointers.
struct SXlUserList
{
    int         m_count;
    const char *m_names[1];
};

// Hook told about every datagram sent (debug/packet logger).
typedef void (*SendHook)(const void *buf);

// The transport interface (14 slots): the net session's +0x7C pointer. CXNetLink is the Xbox Live
// implementation.
class CNetTransport
{
public:
    virtual void Disconnect() = 0;                                      // slot 0
    virtual void SendTo(const void *buf, int len, DWORD addr, WORD port) = 0;   // slot 1
    virtual int  RecvFrom(void **buf, DWORD *addr, DWORD *port) = 0;    // slot 2
    virtual void Vfn03() = 0;
    virtual void Vfn04(int) = 0;
    virtual bool Vfn05() = 0;
    virtual void Vfn06() = 0;
    virtual void Vfn07() = 0;
    virtual int  GetType(int a, int b) = 0;                             // slot 8
    virtual int  Vfn09() = 0;
    virtual int  Send(const void *buf, int len) = 0;                    // slot 10
    virtual int  Recv(void *buf, int len) = 0;                          // slot 11
    virtual void Vfn12(int) = 0;
    virtual void Vfn13() = 0;           // slot 13: called by CNetSession::ResetMessages (net_010)
};

class CXNetLink : public CNetTransport
{
public:
    virtual void Disconnect();                                          // 0x1B6220 slot 0
    virtual void SendTo(const void *buf, int len, DWORD addr, WORD port);   // 0x1B62A0 slot 1
    virtual int  RecvFrom(void **buf, DWORD *addr, DWORD *port);        // 0x1B6310 slot 2
    virtual void Vfn03() {}
    virtual void Vfn04(int) {}
    virtual bool Vfn05() { return false; }
    virtual void Vfn06() {}
    virtual void Vfn07() {}
    virtual int  GetType(int a, int b);                                 // 0x1B6410 slot 8
    virtual int  Vfn09() { return 4; }
    virtual int  Send(const void *buf, int len);                        // 0x1B6420 slot 10
    virtual int  Recv(void *buf, int len);                              // 0x1B6440 slot 11
    virtual void Vfn12(int) {}
    virtual void Vfn13() {}

    void Reset();                       // 0x1B5E70 (this=ESI)
    int  Connect();                     // 0x1B5EE0 (this=EAX), EXNetLinkStatus
    void OpenSocket(int port);          // 0x1B6460 (this=ESI, port=EAX)
    bool UpdateUsers(SXlUserList *list);    // 0x1B64E0 (this=EDI, ret 4)
    int  Func_1B6640(const char *gamertag); // 0x1B6640 (this on the stack, ret 8; p110): selects the signed-in user by name, 0 = found, 2 = not found
    bool Func_1B6750(const char *passcode); // 0x1B6750 (this on the stack, ret 8; p102): stores the signed-in user's NETCFG record + passcode

    void       *m_recvBuf;              // +0x04
    int         m_08;                   // +0x08 -1
    int         m_recvSize;             // +0x0C -1
    int         m_10;                   // +0x10 the net clock's low 16 bits at the last poll (0x57BC38)
    int         m_14;                   // +0x14 link status, 2 once connected (1 busy, 3 failed; 0x57BC3C)
    int         m_18;                   // +0x18
    char        m_addrText[0x10];       // +0x1C "a.b.c.d"
    int         m_2c[4];                // +0x2C
    SendHook    m_sendHook;             // +0x3C
    bool        m_40;                   // +0x40
    char        m_pad41[3];
    XNKID       m_keyId;                // +0x44 registered with XNetRegisterKey
    XNKEY       m_key;                  // +0x4C
    XNADDR      m_xnAddr;               // +0x5C
    int         m_state;                // +0x80 Connect() step
    char        m_pad84[0x9c - 0x84];
    XlUserRefT *m_users;                // +0x9C
    char        m_gamertag[0x18];       // +0xA0
    int         m_numUsers;             // +0xB8
    char       *m_userRecords;          // +0xBC 0x100 bytes per user, name at +8
    char        m_padc0[4];
    bool        m_keyRegistered;        // +0xC4
    bool        m_liveC5;               // +0xC5
    bool        m_liveC6;               // +0xC6
    bool        m_liveC7;               // +0xC7
    int         m_port;                 // +0xC8
    DWORD       m_addr;                 // +0xCC host order
    SOCKET      m_socket;               // +0xD0

private:
    // The recvfrom half of RecvFrom (no game copy: expanded inline there; body in C_vt_003AC7CC.cpp).
    int  ReadDatagram(void **buf, DWORD *addr, DWORD *port);
};
typedef char CheckSize_CXNetLink[sizeof(CXNetLink) == 0xD4 ? 1 : -1];

// Free helpers of the same file.
bool CheckPacketParity(unsigned char *pkt, int len);    // 0x1B5D90 (pkt=ECX, len=ESI)
void SetTitleKey(const char *key);                      // 0x1B5DE0 (cdecl)

extern unsigned char g_titleKey[32];    // 0x0049C124
extern bool          g_titleKeySet;     // 0x004A1EBC

#endif

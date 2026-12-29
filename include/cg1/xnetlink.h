// Xbox Live network link (vtable 0x3AC7CC, 14 slots), src/cg1/online/xnetlink.cpp.
// One instance lives in the net session at +0x92A8 (0x57BC28). It brings up EA's NetConn, reads the signed-in Xbox Live users and owns the
// game's UDP socket (sendto/recvfrom on a non-blocking socket, plus the stream send/recv slots).
//
// The empty slots (3, 4, 5, 6, 7, 9, 12, 13) do something on the PS2 only, whose link has the same interface; the linker
// folded them into equal functions (0x20CD0, 0x249B0, 0x23C10, 0x1F30D0). The interface is CNetTransport
// below, which the net session holds at +0x7C (net/netsession.h).
#ifndef CG1_XNETLINK_H
#define CG1_XNETLINK_H

#include <xtl.h>
#include <winsockx.h>
#include "cg1/netconn.h"

// Results of CXNetLink::UpInterface().
enum EXNetLinkStatus
{
    XNETLINK_BUSY      = 1,             // still coming up: ask again in the next frame
    XNETLINK_READY     = 2,
    XNETLINK_FAILED    = 3,
};

// The steps of UpInterface.
enum EXNetLinkStep
{
    XNETSTEP_START       = 0,           // start the network
    XNETSTEP_ACCOUNTS    = 1,           // wait until the reading of this console's accounts begins (15 s at most)
    XNETSTEP_SIGN_IN     = 2,           // wait until they are read; with one or more, take over the first one's name
    XNETSTEP_CONNECTION  = 3,           // wait for the connection and take over our address
    XNETSTEP_OPEN_SOCKET = 4,           // open the socket of the game; look whether it was started by an invitation
    XNETSTEP_DONE        = 5
};

// What XlUserGetState answers. The library's own names for the same numbers are XLUSERSTATE_ (eaonline/xluserxbox.h).
enum EXlUserState
{
    XLUSER_STARTING    = 1,
    XLUSER_READING     = 2,             // reading the accounts
    XLUSER_CHOOSE      = 3,             // the player must choose an account
    XLUSER_PASS_CODE   = 4,             // its pass code is wanted
    XLUSER_SIGNED_IN   = 5
};
// What XlUserGetError answers for the state that is asked about; the library's own names are XLUSERSTATUS_.
enum EXlUserError
{
    XLUSERERROR_NONE        = 0,
    XLUSERERROR_FAILED      = 3,        // the state went wrong
    XLUSERERROR_OTHER_STATE = 4         // it isn't the current state any more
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
    virtual void Release() = 0;                                      // slot 0
    virtual void SendTo(const void *buf, int len, DWORD addr, WORD port) = 0;   // slot 1
    virtual int  ReceiveFrom(void **buf, DWORD *addr, DWORD *port) = 0;    // slot 2
    virtual void SuspendSocket() = 0;
    virtual void ResumeSocket(int) = 0;
    virtual bool SocketIsSuspended() = 0;
    virtual void TCPCreate() = 0;
    virtual void TCPDestroy() = 0;
    virtual int  Connect(int a, int b) = 0;                             // slot 8
    virtual int  Disconnect() = 0;
    virtual int  Send(const void *buf, int len) = 0;                    // slot 10
    virtual int  Receive(void *buf, int len) = 0;                          // slot 11
    virtual void ChangePort(int) = 0;
    virtual void ClearSendBuffer() = 0;           // slot 13: called by CNetSession::ResetMessages
};

// The console's connection to the internet. All game messages between the players go through its one UDP socket.
class CXNetLink : public CNetTransport
{
public:
    virtual void Release();                                          // 0x1B6220 slot 0
    virtual void SendTo(const void *buf, int len, DWORD addr, WORD port);   // 0x1B62A0 slot 1
    virtual int  ReceiveFrom(void **buf, DWORD *addr, DWORD *port);        // 0x1B6310 slot 2
    virtual void SuspendSocket() {}
    virtual void ResumeSocket(int) {}
    virtual bool SocketIsSuspended() { return false; }
    virtual void TCPCreate() {}
    virtual void TCPDestroy() {}
    virtual int  Connect(int a, int b);                                 // 0x1B6410 slot 8
    virtual int  Disconnect() { return 4; }
    virtual int  Send(const void *buf, int len);                        // 0x1B6420 slot 10
    virtual int  Receive(void *buf, int len);                              // 0x1B6440 slot 11
    virtual void ChangePort(int) {}
    virtual void ClearSendBuffer() {}

    void Reset();                       // 0x1B5E70 (this=ESI)
    int  UpInterface();                     // 0x1B5EE0 (this=EAX), EXNetLinkStatus
    void OpenSocket(int port);          // 0x1B6460 (this=ESI, port=EAX)
    bool UpdateUsers(SXlUserList *list);    // 0x1B64E0 (this=EDI, ret 4)
    int  SelectUser(const char *gamertag); // 0x1B6640 (this on the stack, ret 8): selects the signed-in user by name, 0 = found, 2 = not found
    bool SendPassCode(const char *passcode); // 0x1B6750 (this on the stack, ret 8): stores the signed-in user's NETCFG record + passcode

    void       *m_recvBuf;              // +0x04
    int         m_recvBufSize;                   // +0x08 -1
    int         m_recvSize;             // +0x0C -1
    int         m_pollClock;                   // +0x10 the net clock's low 16 bits at the last poll (0x57BC38)
    int         m_status;                   // +0x14 EXNetLinkStatus (0x57BC3C)
    int         m_errorKind;                   // +0x18
    char        m_addrText[0x10];       // +0x1C "a.b.c.d"
    int         m_2c[4];                // +0x2C no reader found
    SendHook    m_sendHook;             // +0x3C
    bool        m_connected;                   // +0x40 set by CNetSession once UpInterface is done
    char        m_pad41[3];
    XNKID       m_keyId;                // +0x44 registered with XNetRegisterKey
    XNKEY       m_key;                  // +0x4C
    XNADDR      m_xnAddr;               // +0x5C
    int         m_state;                // +0x80 EXNetLinkStep, the next step of UpInterface
    char        m_pad84[0x9c - 0x84];
    XlUserRefT *m_users;                // +0x9C
    char        m_gamertag[0x18];       // +0xA0
    int         m_numUsers;             // +0xB8
    char       *m_userRecords;          // +0xBC 0x100 bytes per user, name at +8
    char        m_padc0[4];
    bool        m_keyRegistered;        // +0xC4
    bool        m_startedByInvite;               // +0xC5
    bool        m_invitePending;               // +0xC6
    bool        m_liveC7;               // +0xC7 set and cleared with the two in front of it; no reader found
    int         m_port;                 // +0xC8
    DWORD       m_addr;                 // +0xCC host order
    SOCKET      m_socket;               // +0xD0
};
typedef char CheckSize_CXNetLink[sizeof(CXNetLink) == 0xD4 ? 1 : -1];

// Free helpers of the same file.
bool CheckPacketParity(unsigned char *pkt, int len);    // 0x1B5D90 (pkt=ECX, len=ESI)
void SetTitleKey(const char *key);                      // 0x1B5DE0 (cdecl)

extern unsigned char g_titleKey[32];    // 0x0049C124
extern bool          g_titleKeySet;     // 0x004A1EBC

#endif

// The Xbox Live network link (CXNetLink, vtable 0x3AC7CC, include/cg1/xnetlink.h): brings the connection up and sends
// and receives the game's packets.
#include <stdio.h>
#include <string.h>
#include "cg1/xnetlink.h"
#include "core/conv.h"

#include "eaonline/onlinemessage.h"     // XlUserDefaultConfig 0x36EEE8, the library's sign-in messages

unsigned char g_titleKey[32];       // 0x0049C124
bool          g_titleKeySet = false; // 0x004A1EBC

// First byte of a network packet: two flag bits (NETMSG_PENDING and NETMSG_STALE of net/netmsg.h) and a 6-bit XOR parity.
struct SPacketHeader
{
    unsigned char flag1  : 1;
    unsigned char flag2  : 1;
    unsigned char parity : 6;
};

// FUNCTION: 0x001b5d90 ?CheckPacketParity@@YA_NPAEH@Z
// The first byte of a packet holds an XOR of the whole packet in its upper six bits; bits 0 and 1
// are flags. Recomputes it in place and restores the byte when it doesn't match.
bool CheckPacketParity(unsigned char *pkt, int len)
{
    unsigned char saved = pkt[0];
    unsigned char sum = 0;
    unsigned char flag1 = pkt[0] & 1;
    unsigned char flag2 = pkt[0] & 2;
    pkt[0] = 0;
    for (int i = 0; i < len; i++)
        sum ^= pkt[i];
    sum &= ~1;
    sum |= flag1;
    sum &= ~2;
    sum |= flag2;
    pkt[0] = sum;
    if (pkt[0] == saved)
        return true;
    pkt[0] = saved;
    return false;
}

// FUNCTION: 0x001b5de0
// Keeps the 32-byte title key. Nothing reads `text`, a list of its bytes; probably a debug build printed it.
void SetTitleKey(const char *key)
{
    char text[160];
    text[0] = 0;
    for (int i = 0; i < 32; i++) {
        char num[12];
        sprintf(num, "%d,", key[i]);
        strcat(text, num);
    }
    memcpy(g_titleKey, key, sizeof(g_titleKey));
    g_titleKeySet = true;
}

// FUNCTION: 0x001b5e70
void CXNetLink::Reset()
{
    // ONLY-MATCHING: both stores must be volatile to stay in front of the strncpy.
    *(MATCH_VOLATILE int *)&m_status = 0;
    *(MATCH_VOLATILE int *)&m_state = 0;
    m_users = NULL;
    m_recvBuf = NULL;
    m_recvBufSize = -1;
    m_recvSize = -1;
    m_errorKind = 0;
    m_connected = false;
    m_sendHook = NULL;
    strncpy(m_addrText, "0.0.0.0", sizeof(m_addrText));
    memset(m_2c, 0, sizeof(m_2c));
    m_keyRegistered = false;
    m_socket = INVALID_SOCKET;
}

// FUNCTION: 0x001b5ee0
// One step of bringing the link up: NetConn, the Xbox Live user list, the local address, then the
// game socket.
int CXNetLink::UpInterface()
{
    int state;
    switch (m_state) {
    case XNETSTEP_START:
        m_invitePending = false;
        m_liveC7 = false;
        m_startedByInvite = false;
        NetConnStartup("");
        if (m_users == NULL)
            m_users = XlUserCreate((const char *)XlUserDefaultConfig);
        m_gamertag[0] = 0;
        m_state = XNETSTEP_ACCOUNTS;
    case XNETSTEP_ACCOUNTS:
        NetConnIdle();
        state = XlUserGetState(m_users);
        if (state == XLUSER_STARTING)
            return XlUserGetError(m_users, state) == XLUSERERROR_FAILED ? XNETLINK_FAILED : XNETLINK_BUSY;
        XlUserStatus(m_users, state);
        m_state = XNETSTEP_SIGN_IN;
    case XNETSTEP_SIGN_IN: {
        NetConnIdle();
        state = XlUserGetState(m_users);
        if (state == XLUSER_READING)
            return XlUserGetError(m_users, state) == XLUSERERROR_FAILED ? XNETLINK_FAILED : XNETLINK_BUSY;
        const char *record = XlUserStatus(m_users, state);
        if (record == NULL)
            break;
        TagFieldGetNumber(TagFieldFind(record, "NUMUSR"), 0);
        const char *users = (const char *)TagFieldGetNumber(TagFieldFind(record, "USRPTR"), 0);
        TagFieldGetString(TagFieldFind(XlUserStatus(m_users, state), "GAMERTAG"), m_gamertag,
                          sizeof(m_gamertag), "");
        strcpy(m_gamertag, users + 8);
        m_state = XNETSTEP_CONNECTION;
        XlUserStatus(m_users, XLUSER_READING);
        return XNETLINK_BUSY;
    }
    case XNETSTEP_CONNECTION:
        if (NetConnStatus(NETCONN_CONN, NULL, 0)) {
            m_state = XNETSTEP_OPEN_SOCKET;
            m_addr = NetConnStatus(NETCONN_ADDR, NULL, 0);
            // The octets are read as bytes of m_addr; the second one reads one byte past it
            // (index 4: meant 2).
            const unsigned char *b = (const unsigned char *)&m_addr;
            sprintf(m_addrText, "%d.%d.%d.%d", b[3], b[4], b[1], b[0]);
            return XNETLINK_BUSY;
        }
        return (NetConnStatus(NETCONN_CONN, NULL, 0) & 0xff000000) == ('-' << 24)
            ? XNETLINK_FAILED : XNETLINK_BUSY;
    case XNETSTEP_OPEN_SOCKET: {
        char inviteState[0x100] = "";
        OpenSocket(1000);
        m_state = XNETSTEP_DONE;
        m_status = XNETLINK_READY;
        m_addr = NetConnStatus(NETCONN_ADDR, NULL, 0);
        strcpy(m_addrText, SocketInAddrGetText(NetConnStatus(NETCONN_ADDR, NULL, 0)));
        if (XlUserGetAcceptedInvite(inviteState, sizeof(inviteState))) {
            m_invitePending = true;
            m_liveC7 = true;
            m_startedByInvite = true;
        }
        XNetGetTitleXnAddr(&m_xnAddr);
    }
    case XNETSTEP_DONE:
        return XNETLINK_READY;
    }
    return XNETLINK_FAILED;
}

// FUNCTION: 0x001b6220
void CXNetLink::Release()
{
    if (m_keyRegistered) {
        XNetUnregisterKey(&m_keyId);
        m_keyRegistered = false;
    }
    if (m_users) {
        XlUserDestroy(m_users);
        m_users = NULL;
    }
    m_state = 0;
    if (m_socket != INVALID_SOCKET) {
        if (closesocket(m_socket) < 0)
            WSAGetLastError();
        m_socket = INVALID_SOCKET;
    }
    NetConnClose();
    NetConnShutdown(0);
    m_connected = false;
}

// FUNCTION: 0x001b62a0
void CXNetLink::SendTo(const void *buf, int len, DWORD addr, WORD port)
{
    SOCKADDR_IN to;
    DWORD netAddr = htonl(addr);
    to.sin_family = AF_INET;
    to.sin_addr.s_addr = netAddr;
    to.sin_port = htons(port);
    if (sendto(m_socket, (const char *)buf, len, 0, (SOCKADDR *)&to, sizeof(to)) <= 0)
        WSAGetLastError();
    if (m_sendHook)
        m_sendHook(buf);
}

// Reads the link's waiting datagram into its receive buffer; returns its size, 0 on a socket error.
// (Expanded in ReceiveFrom; it must take the link itself, not its members.)
static inline int ReceiveDatagram(CXNetLink *link, SOCKADDR_IN *from)
{
    int fromLen = sizeof(*from);
    int n = recvfrom(link->m_socket, (char *)link->m_recvBuf, link->m_recvSize, 0, (SOCKADDR *)from, &fromLen);
    if (n < 0) {
        WSAGetLastError();
        return 0;
    }
    return n;
}

// FUNCTION: 0x001b6310 ?ReceiveFrom@CXNetLink@@UAEHPAPAXPAK1@Z
// Polls the socket; returns the datagram's size (0 when nothing arrived or on error).
int CXNetLink::ReceiveFrom(void **buf, DWORD *addr, DWORD *port)
{
    int result = 0;
    fd_set readable = { 0 };
    timeval timeout = { 0, 0 };
    FD_SET(m_socket, &readable);
    if (select(0, &readable, NULL, NULL, &timeout) == 1) {
        SOCKADDR_IN from;
        result = ReceiveDatagram(this, &from);
        if (result > 0) {
            *buf = m_recvBuf;
            *addr = htonl(from.sin_addr.s_addr);
            *port = htons(from.sin_port);
        }
    }
    return result;
}

// FUNCTION: 0x001b6410
int CXNetLink::Connect(int a, int b)
{
    return 4;
}

// FUNCTION: 0x001b6420
int CXNetLink::Send(const void *buf, int len)
{
    return send(m_socket, (const char *)buf, len, 0);
}

// FUNCTION: 0x001b6440
int CXNetLink::Receive(void *buf, int len)
{
    return recv(m_socket, (char *)buf, len, 0);
}

// FUNCTION: 0x001b6460
void CXNetLink::OpenSocket(int port)
{
    m_port = port;
    SOCKADDR_IN local;
    memset(&local, 0, sizeof(local));
    local.sin_family = AF_INET;
    local.sin_port = htons(port);
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    m_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (bind(m_socket, (SOCKADDR *)&local, sizeof(local)) < 0)
        WSAGetLastError();
    u_long nonBlocking = 1;
    ioctlsocket(m_socket, FIONBIO, &nonBlocking);
}

// FUNCTION: 0x001b64e0
// Refreshes the signed-in user list into `list`; true when it hasn't changed.
bool CXNetLink::UpdateUsers(SXlUserList *list)
{
    bool same = true;
    int state = XlUserGetState(m_users);
    if (state == XLUSER_PASS_CODE)
        XlUserSetState(m_users, XLUSER_CHOOSE);
    XlUserGetError(m_users, state);
    const char *record = XlUserStatus(m_users, XLUSER_CHOOSE);
    m_numUsers = TagFieldGetNumber(TagFieldFind(record, "NUMUSR"), 0);
    m_userRecords = (char *)TagFieldGetNumber(TagFieldFind(record, "USRPTR"), 0);
    if (list->m_count == m_numUsers) {
        for (int i = 0; i < m_numUsers; i++) {
            if (strcmp(list->m_names[i], m_userRecords + i * 0x100 + 8) != 0) {
                same = false;
                break;
            }
        }
    } else {
        same = false;
    }
    for (int i = 0; i < m_numUsers; i++)
        list->m_names[i] = m_userRecords + i * 0x100 + 8;
    list->m_count = m_numUsers;
    return same;
}

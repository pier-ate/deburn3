// Xbox Live network link (vtable 0x3AC7CC), config/tu_split.csv tu 531 (0x1B5D90-0x1B6640).
// See include/cg1/xnetlink.h.
#include <stdio.h>
#include <string.h>
#include "cg1/xnetlink.h"
#include "core/conv.h"

// The library's default user-list configuration (EA online library data, 0x36EEE8).
extern "C" const char XlUserDefaultConfig[];

unsigned char g_titleKey[32];       // 0x0049C124
bool          g_titleKeySet;        // 0x004A1EBC

// First byte of a network packet: two flag bits and a 6-bit XOR parity.
struct SPacketHeader
{
    unsigned char flag1  : 1;
    unsigned char flag2  : 1;
    unsigned char parity : 6;
};

// FUNCTION: 0x001b5d90  (NONMATCHING only the order/registers of the three header loads at entry differ; tried: volatile view 37->13, read order flag2/saved/flag1 27, bitfield header struct 53/74; esc283: saved through plain pkt (13, same), flag2/flag1 volatile order with saved plain 17, all-volatile flag2/saved/flag1 17, decl-then-assign orders 18; w54d: all 6 read orders x (declared up front / declared at the read / sum first) with the volatile view: 13 (saved, flag1, flag2 = the current), 14, 15, 17, 18, 20 - the game's registers (flag2 DL, saved AL, flag1 BL) follow the variable, its load order (flag2, saved, flag1) is never reached; suspect: load scheduling vs push ebx, maybe int-typed flag locals; best score 13)
// The first byte of a packet holds an XOR of the whole packet in its upper six bits; bits 0 and 1
// are flags. Recomputes it in place and restores the byte when it doesn't match.
bool CheckPacketParity(unsigned char *pkt, int len)
{
    MATCH_VOLATILE unsigned char *p = pkt;   // MATCH_VOLATILE: plain view scores 13 -> 37 (forms tried: see annotation)
    unsigned char saved = p[0];
    unsigned char sum = 0;
    unsigned char flag1 = p[0] & 1;
    unsigned char flag2 = p[0] & 2;
    p[0] = 0;
    for (int i = 0; i < len; i++)
        sum ^= p[i];
    sum = (sum & ~1) | flag1;
    sum = (sum & ~2) | flag2;
    p[0] = sum;
    if (sum == saved)
        return true;
    pkt[0] = saved;
    return false;
}

// FUNCTION: 0x001b5de0
// Keeps the 32-byte title key; the comma-separated dump was only ever printed in debug builds.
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

// FUNCTION: 0x001b5e70 (NONMATCHING m_14 store scheduled after the strncpy dst push in the game, before it here; tried: non-LTCG strncpy stand-in, dst local, literal local, int sizes, state-first, chained zero, zero local, loop/explicit m_2c, caller byte store, &m_addrText[0], this cast, this-copy local, inline CopyAddr helper, m_14 later/twice, hook/recv store swaps, socket first; suspect: scheduler tie, not source; esc271: strncpy first (49), second (30), after memset (46), a char* dst local with 16 (6); /G7 and /G5 do not move it either; no look-alike; esc318: char *dst local named after the other stores with m_14 last before the call (8), m_state = m_14 chain, src literal local, size_t count local (all 6); class: scheduler tie (one store vs the last push); esc576: permuter 500 s mix (6); best score 6)
void CXNetLink::Reset()
{
    m_14 = 0;
    m_state = 0;
    m_users = NULL;
    m_recvBuf = NULL;
    m_08 = -1;
    m_recvSize = -1;
    m_18 = 0;
    m_40 = false;
    m_sendHook = NULL;
    strncpy(m_addrText, "0.0.0.0", sizeof(m_addrText));
    memset(m_2c, 0, sizeof(m_2c));
    m_keyRegistered = false;
    m_socket = INVALID_SOCKET;
}

// FUNCTION: 0x001b5ee0
// One step of bringing the link up: NetConn, the Xbox Live user list, the local address, then the
// game socket.
int CXNetLink::Connect()
{
    int state;
    switch (m_state) {
    case 0:
        m_liveC6 = false;
        m_liveC7 = false;
        m_liveC5 = false;
        NetConnStartup("");
        if (m_users == NULL)
            m_users = XlUserCreate(XlUserDefaultConfig);
        m_gamertag[0] = 0;
        m_state = 1;
    case 1:
        NetConnIdle();
        state = XlUserGetState(m_users);
        if (state == 1)
            return XlUserGetError(m_users, state) == 3 ? XNETLINK_FAILED : XNETLINK_CONNECTED;
        XlUserGetRecord(m_users, state);
        m_state = 2;
    case 2: {
        NetConnIdle();
        state = XlUserGetState(m_users);
        if (state == 2)
            return XlUserGetError(m_users, state) == 3 ? XNETLINK_FAILED : XNETLINK_CONNECTED;
        const char *record = XlUserGetRecord(m_users, state);
        if (record == NULL)
            break;
        TagFieldGetNumber(TagFieldFind(record, "NUMUSR"), 0);
        const char *users = (const char *)TagFieldGetNumber(TagFieldFind(record, "USRPTR"), 0);
        TagFieldGetString(TagFieldFind(XlUserGetRecord(m_users, state), "GAMERTAG"), m_gamertag,
                          sizeof(m_gamertag), "");
        strcpy(m_gamertag, users + 8);
        m_state = 3;
        XlUserGetRecord(m_users, 2);
        return XNETLINK_CONNECTED;
    }
    case 3:
        if (NetConnStatus(NETCONN_CONN, NULL, 0)) {
            m_state = 4;
            m_addr = NetConnStatus(NETCONN_ADDR, NULL, 0);
            // The octets are read as bytes of m_addr; the second one reads one byte past it
            // (index 4: meant 2).
            const unsigned char *b = (const unsigned char *)&m_addr;
            sprintf(m_addrText, "%d.%d.%d.%d", b[3], b[4], b[1], b[0]);
            return XNETLINK_CONNECTED;
        }
        return (NetConnStatus(NETCONN_CONN, NULL, 0) & 0xff000000) == ('-' << 24)
            ? XNETLINK_FAILED : XNETLINK_CONNECTED;
    case 4: {
        char language[0x100] = "";
        OpenSocket(1000);
        m_state = 5;
        m_14 = 2;
        m_addr = NetConnStatus(NETCONN_ADDR, NULL, 0);
        strcpy(m_addrText, SocketInAddrGetText(NetConnStatus(NETCONN_ADDR, NULL, 0)));
        if (XlUserGetLanguage(language, sizeof(language))) {
            m_liveC6 = true;
            m_liveC7 = true;
            m_liveC5 = true;
        }
        XNetGetTitleXnAddr(&m_xnAddr);
    }
    case 5:
        return XNETLINK_READY;
    }
    return XNETLINK_FAILED;
}

// FUNCTION: 0x001b6220
void CXNetLink::Disconnect()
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
    NetConnDisconnect();
    NetConnShutdown(0);
    m_40 = false;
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

// FUNCTION: 0x001b6310  (NONMATCHING the game's n == 0 path returns n (mov eax,edi), ours sets result = n and leaves through the shared EBX epilogue (extra mov ebx,edi); dropping result = n lets 0 constant-propagate and loses the EBX zero register (83); tried (esc264): return n after the n > 0 block (83), function-scope n (38); best score 6 with ddc's return n inside n > 0; esc271: the game's ebx zero register exists only while `result` is a phi; `return 0` on n < 0 (6, same), n >= 0 outer block (93), select/recvfrom/compares written with `result` (83), an extra `if (n == 0) return n` (14), `result = n; return result` (85); esc322: `result = n` after the n > 0 block for both paths (26), `n = 0` on n < 0 + one `return n` (40 lines), early `!= 1` return of result (30 lines), recvfrom into result (17 lines): every form without the result phi loses the EBX zero register (push 0, test ecx,ecx); class: phi/epilogue structure; esc576: `result = n` for both n >= 0 paths with `return result` on n < 0 matches every row except the game's duplicated epilogue (26: VC 7.1 keeps one shared exit), function-scope `n = 0` phi (38), `n = 0` else arm (65), permuter 500 s mix (6); w54d: variants.py with `return 0` on n < 0 and `return n` after the n > 0 block while a never-assigned `result` is the select-fail return (A/C/E forms, 83: the zero register ebx is only kept while `result` is assigned), recvfrom into result (38), result = n before the return (83); best score 6)
// Polls the socket; returns the datagram's size (0 when nothing arrived or on error).
int CXNetLink::RecvFrom(void **buf, DWORD *addr, DWORD *port)
{
    int result = 0;
    fd_set readable = { 0 };
    timeval timeout = { 0, 0 };
    FD_SET(m_socket, &readable);
    if (select(0, &readable, NULL, NULL, &timeout) == 1) {
        SOCKADDR_IN from;
        int fromLen = sizeof(from);
        int n = recvfrom(m_socket, (char *)m_recvBuf, m_recvSize, 0, (SOCKADDR *)&from, &fromLen);
        if (n < 0) {
            WSAGetLastError();
            return result;
        }
        if (n > 0) {
            *buf = m_recvBuf;
            *addr = htonl(from.sin_addr.s_addr);
            *port = htons(from.sin_port);
            return n;
        }
        result = n;
    }
    return result;
}

// FUNCTION: 0x001b6410
int CXNetLink::GetType(int a, int b)
{
    return 4;
}

// FUNCTION: 0x001b6420
int CXNetLink::Send(const void *buf, int len)
{
    return send(m_socket, (const char *)buf, len, 0);
}

// FUNCTION: 0x001b6440
int CXNetLink::Recv(void *buf, int len)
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
    if (state == 4)
        XlUserSetState(m_users, 3);
    XlUserGetError(m_users, state);
    const char *record = XlUserGetRecord(m_users, 3);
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

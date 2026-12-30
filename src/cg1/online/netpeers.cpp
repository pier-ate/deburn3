// The online session under the game's netcode: bringing the network link up, sending and receiving packets (CXNetLink), the players and their
// message slots, the peers' addresses, sending messages again until they are acknowledged, and sorting what arrives.
#include "core/consts/barrier.h"

const float krTimeRange = 4294967300.0f;                                // 2^32; must stand in front of the maths constants

#include "core/consts/mathconsts.h"
#include <string.h>
#include <stdio.h>
#include "net/netsession.h"
#include "cg1/netpeers.h"
#include "cg1/netclock.h"
#include "core/conv.h"
#include "cg1/xnetlink.h"
#include "cg1/lobbyclient.h"
#include "net/ipoctets.h"
#include "eaonline/onlinemessage.h"     // XlUserDefaultConfig 0x36EEE8, the library's sign-in messages

extern bool g_titleKeySet;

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
// ---- end of it ----

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krTimeRangeA = 4294967300.0f;                               // 2^32: the high half of a 64-bit number as a float
const float krTimeRangeB = 4294967300.0f;
const float krTimeRangeC = 4294967300.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants543(float r) { return r * krTimeRange + r * krTimeRangeA+ r * krTimeRangeB + r * krTimeRangeC; }

typedef void (*PFN_NetMsgHandler)(int delivered, CNetMsgHeader *msg, int arg);     // `delivered` is 0 when the message was refused
void NetSendHook(const void *buf);             // 0x1B7450
unsigned int IpFromString(const char *text);   // 0xFBDD0 (src/net/ipaddress.cpp)
void IpToString(char *text, unsigned int ip);  // 0xFBE20 (src/net/ipaddress.cpp)
void ReceiveAckOrNack(CNetPlayer *player, CNetMsgHeader *msg);   // 0x1B7100


extern void (*g_netTypeHook)(int);              // 0x4A1EC0
typedef void (*PFN_NetHandler)(CNetMsgHeader *msg, int size, int arg);

struct SPlayerInit                              // a free player record; slot 0 initialises it
{
    virtual void Init(int a1, int a2, CNetTransport *transport, int id, int a3);
};

// FUNCTION: 0x001b6640
// Looks up the stored user record whose name matches `gamertag`, makes it the active gamertag and
// sends the user service its NETCFG/SERVICEID ("prod") config. Returns 0 on success, 2 if not found.
int CXNetLink::SelectUser(const char *gamertag)
{
    CONV_STACK_THIS();
    int userState = XlUserGetState(m_users);
    XlUserGetError(m_users, userState);
    for (int i = 0; i < m_numUsers; i++) {
        if (strcmp(m_userRecords + i * 0x100 + 8, gamertag) == 0) {
            char config[0x40];
            strcpy(m_gamertag, gamertag);
            config[0] = 0;
            TagFieldSetNumber(config, sizeof(config), "NETCFG", (int)(m_userRecords + i * 0x100));
            TagFieldSetString(config, sizeof(config), "SERVICEID", "prod");
            XlUserAnswer(m_users, userState, config);
            return 0;
        }
    }
    return 2;
}

// FUNCTION: 0x001b6750
bool CXNetLink::SendPassCode(const char *passcode)
{
    CONV_STACK_THIS();
    int state = XlUserGetState(m_users);
    XlUserGetError(m_users, state);
    for (int i = 0; i < m_numUsers; i++) {
        if (strcmp(m_userRecords + i * 0x100 + 8, m_gamertag) == 0) {
            char buf[0x40];
            buf[0] = 0;
            TagFieldSetNumber(buf, sizeof(buf), "NETCFG", (int)(m_userRecords + i * 0x100));
            TagFieldSetString(buf, sizeof(buf), "PASSCODE", passcode);
            XlUserAnswer(m_users, state, buf);
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x001b6840 ?Reset@SPeerSlot@@QAEXH@Z
// Empties the slot and gives it a new id. Must stay `inline` with noinline: a plain function changes its callers.
// Defined here, not in netpeers.h, so that the copy lands in this module.
inline __declspec(noinline) void SPeerSlot::Reset(int newId)
{
    id = newId;
    state = 4;
    m_2C = -1.0f;
    m_54 = -1.0f;
    int zero = 0;
    m_1C = zero;
    m_testState = zero;
    m_30 = zero;
    m_34 = zero;
    m_heard = zero;
    m_acked = zero;
    m_5A = zero;
    m_5B = zero;
    m_5C = zero;
    m_5D = zero;
    m_socketSuspended = zero;
    m_04 = -1;
    m_08 = -1;
    m_0C = -1;
    m_10 = -1;
    m_port = -1;
    m_24 = -1;
    m_28 = -1;
    m_msgs[0].Reset();
    m_msgs[1].Reset();
    m_msgs[2].Reset();
}

// FUNCTION: 0x001b6900
// Empties the manager: no link, no session, and every peer slot reset.
void CNATDataManager::Construct()
{
    m_transport = 0;
    m_session = 0;
    // The 0x480 block is written through its own pointer: that keeps the game's store order around it.
    int *header = &m_480;
    header[0] = 4;
    header[1] = -1;
    header[2] = -1;
    header[3] = -1;
    header[4] = -1;
    m_574 = 0;
    m_578 = 0;
    m_58C = 0;
    m_ignoredAddress = -1;
    m_540 = -1;
    m_554 = -1;
    m_558 = -1;
    m_ip = -1;
    m_570 = -1;
    m_lobbyAddress = -1;
    m_580 = -1.0f;
    for (int slot = 0; slot < NET_PEER_SLOTS; slot++) {
        SPeerSlot *peerSlot = &table.slots[slot];
        peerSlot->m_msgs[0].Reset();
        peerSlot->m_msgs[1].Reset();
        peerSlot->m_msgs[2].Reset();
    }
    for (int slot = 0; slot < NET_PEER_SLOTS; slot++)
        table.slots[slot].Reset(-1);
    m_584 = 0;
    m_588 = 2;
    m_AC8 = 0;
}

// FUNCTION: 0x001b6a20
bool CNATDataManager::Prepare(CXNetLink *link, CNetSession *session, int time)
{
    CONV_STACK(time);
    if (m_transport == 0) {
        m_transport = link;
        m_session = session;
        strncpy(m_addrText, link->m_addrText, 16);
        m_ip = IpFromString(m_addrText);
        table.ResetFinaliseNATDataVariables();
    }
    m_AC2 = 0;
    return PreparePortMap(m_transport, m_session);
}

// FUNCTION: 0x001b6a90
bool CNATDataManager::Release()
{
    if (m_transport)
        m_transport->TCPDestroy();
    m_transport = 0;
    m_session = 0;
    m_580 = -1.0f;
    m_58C = 0;
    for (int i = 0; i < NET_PEER_SLOTS; i++)
        table.slots[i].Reset(-1);
    m_584 = 0;
    m_588 = 2;
    return true;
}

// FUNCTION: 0x001b6b00
void NATTestConnectionMessageArrivedCallback(const CNetMsgHeader *msg, int unused, SPeerTable *table)
{
    int id = msg->senderId;
    table->Find(id)->m_heard = 1;         // a missing peer is dereferenced as is
}

// FUNCTION: 0x001b6b40
void NATTestConnectionMessageDeliveredCallback(bool delivered, const CNetMsgHeader *msg, SPeerTable *table)
{
    if (delivered) {
        int id = msg->receiverId;
        SPeerSlot *slot = table->Find(id);          // a missing peer is dereferenced as is
        slot->m_acked = 1;
    } else {
        int id = msg->receiverId;
        SPeerSlot *slot = table->Find(id);
        if (slot->m_testState == 7)
            slot->m_testState = 6;
    }
}

// FUNCTION: 0x001b6bc0
void SPeerTable::ResetFinaliseNATDataVariables()
{
    for (int i = 0; i < NET_PEER_SLOTS; i++)
        slots[i].Reset(-1);
}

void NullFunction();                            // 0x20CD0 (src/app/nullfunction.cpp)

// CNetSession::FindPlayer as expanded inline by the callers below.
static __forceinline CNetPlayer *FindPlayerInline(CNetSession *session, int id)
{
    if (id == session->m_localPlayerId)
        return 0;
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i] && session->m_players[i]->id == id)
            return session->m_players[i];
    return 0;
}

// True when message `type` is registered with the player already (inlined at every use).
static __forceinline bool HasMessageSlot(CNetPlayer *player, int type)
{
    for (int i = 0; i < player->m_numMsgSlots; i++)
        if (player->m_sendSlots[i].type == type)
            return true;
    return false;
}
void __stdcall RegisterMessageType(CNetPlayer *player, int id, CNetMsgHeader *send, CNetMsgHeader *receive,
                                int size, int handler, int ackHandler, int arg);

// FUNCTION: 0x001b6bf0
void __stdcall RegisterNATMessageTypes(SPeerTable *table, int newId)
{
    CONV_STACK(table);
    CNATDataManager *manager = (CNATDataManager *)table;
    CNetSession *session = manager->m_session;
    CNetPlayer *player = FindPlayerInline(session, newId);        // a missing player is dereferenced as is
    SPeerSlot *slot = table->Find(newId);                   // so is a missing peer slot
    if (!HasMessageSlot(player, NETMSGTYPE_NAT_5))
        RegisterMessageType(player, NETMSGTYPE_NAT_5, &slot->m_msgs[0], 0, 0x10, (int)NullFunction, 0, (int)table);
    if (!HasMessageSlot(player, NETMSGTYPE_NAT_TEST))
        RegisterMessageType(player, NETMSGTYPE_NAT_TEST, &slot->m_msgs[2], 0, 0x10, (int)NATTestConnectionMessageArrivedCallback, (int)NATTestConnectionMessageDeliveredCallback, (int)table);
}

// FUNCTION: 0x001b6cd0
bool CNATDataManager::PreparePortMap(CXNetLink *link, CNetSession *session)
{
    if (m_transport == 0) {
        m_transport = link;
        m_584 = 8;
        m_574 = 0;
        m_session = session;
        strncpy(m_addrText, link->m_addrText, 16);
        m_ip = IpFromString(m_addrText);
        table.ResetFinaliseNATDataVariables();
        m_AA4 = 0;
    }
    return true;
}

// True if the buffered reliable message `index` for player `id` was never sent, or last sent more than ten ticks ago.
// FUNCTION: 0x001b6d40 ?NetPeerStampStale@@YG_NHPAUCNetSession@@H@Z
bool __stdcall NetPeerStampStale(int index, CNetSession *session, int id)
{
    if (session->m_out[index].done)
        return false;
    if (session->m_out[index].playerId != id)
        return false;
    if (session->m_out[index].sentStamp == -1)
        return true;
    unsigned short last = *(unsigned short *)&session->m_out[index].sentStamp;
    unsigned short now = *(unsigned short *)&session->m_lastUpdateClock;
    unsigned short age;
    if (now < 0x5555 && last > 0xaaaa)      // the clock has wrapped; 0xFFFF is not used
        age = now - last - 1;
    else
        age = now - last;
    if (age > 10)
        return true;
    return false;
}

// FUNCTION: 0x001b6db0
void CNetPlayer::Reset(int owner)
{
    m_transport = 0;
    id = -1;
    m_session = (CNetSession *)owner;
    strncpy(m_addressText, "0.0.0.0", 16);
    m_address = -1;
    m_port = -1;
    int *p = (int *)&m_sendSlots[0].msg;
    for (int i = 0; i < 24; i++) {
        p[-2] = -1;
        p[-1] = -1;
        p[0] = 0;
        p[0x8e] = -1;
        p[0x8f] = -1;
        p[0x90] = 0;
        p += 6;
    }
    m_numMsgSlots = 0;
}

// The linker expands it into its only caller, CB3NetworkPlayer::Reset (0x102470); that the text "0.0.0.0" stands behind the disc
// and hard disk files' (0x3B12F0) and the PS2 version's CGtNetworkPlayer::Release say that it belongs to this class.
extern inline void CNetPlayer::Release()
{
    m_transport = 0;
    id = -1;
    strncpy(m_addressText, "0.0.0.0", 16);
    m_address = -1;
    m_port = -1;
    UnRegisterAllMessages();
}

struct SPlayerVtable                    // CNetPlayer's virtual functions (that class has a plain pointer to them)
{
    virtual void Prepare();
    virtual void Release();             // slot 1
};

// Stamps a message for sending: the flags byte is zeroed while the xor checksum of the whole message is
// formed, then flag bits 0 and 1 are put back (inlined twice in SendMessages).
static __forceinline void SealMsg(CNetMsgHeader *m, int size)
{
    // The game reads the flags byte twice; the first read must go through the header's first word.
    unsigned char sum = 0;
    const unsigned char pending = *(const int *)m & NETMSG_PENDING;
    const unsigned char stale = m->flags & NETMSG_STALE;
    m->flags = sum;
    for (int k = 0; k < size; k++)
        sum ^= ((unsigned char *)m)[k];
    m->flags = (unsigned char)((((sum & 0xfe) | pending) & 0xfd) | stale);
}

// Marks a message as handed to the transport (NETMSG_STALE); the type hook sees every message bigger than a bare header.
static __forceinline void MarkMsg(CNetMsgHeader *msg, int size)
{
    if (size > 16)
        g_netTypeHook(msg->type);
    msg->flags |= NETMSG_STALE;
}

// The transport as SendMessages calls it: slot 1 takes the port as a full dword (the declared CNetTransport::SendTo
// has a WORD port, which would be zero-extended at the call).
struct CNetTransportRaw
{
    virtual void Release();
    virtual void SendTo(const void *buf, int len, DWORD addr, DWORD port);
};

static __forceinline CNetSession *PlayerSession(CNetPlayer *p)
{
    return p->m_session;
}

// FUNCTION: 0x001b6e10
// Transmit pass of one player: sends every message that is waiting (reliable ones only go into the resend buffer), then every
// buffered one that is due, for the first time or again (NetPeerStampStale), through the player's transport.
void CNetPlayer::SendMessages()
{
    int i;                      // one counter for both loops (one stack slot in the game)
    int localId = PlayerSession(this)->m_localPlayerId;
    int receiverId = id;
    unsigned gameId = PlayerSession(this)->m_gameId;
    for (i = 0; i < m_numMsgSlots; i++) {
        CNetMsgHeader *waiting = m_sendSlots[i].msg;
        if (waiting->flags & NETMSG_PENDING) {
            if (!(waiting->flags & NETMSG_STALE)) {
                waiting->senderId = localId;
                m_sendSlots[i].msg->receiverId = receiverId;
                {
                    // ONLY-MATCHING: the byte must be read before the message pointer
                    unsigned char gameByte = (unsigned char)gameId;
                    CNetMsgHeader *sent = *(CNetMsgHeader * MATCH_VOLATILE *)&m_sendSlots[i].msg;
                    sent->dest = gameByte;
                }
                CNetMsgHeader *msg = m_sendSlots[i].msg;
                int size = m_sendSlots[i].size;
                if (msg->reliable & NETMSGREL_RELIABLE) {
                    PlayerSession(this)->AddBufferedReliableMessage(id,(const unsigned char *) msg, size);
                    m_sendSlots[i].msg->flags &= ~NETMSG_PENDING;
                    continue;
                }
                MarkMsg(msg, size);
                SealMsg(m_sendSlots[i].msg, size);
                ((CNetTransportRaw *)m_transport)->SendTo(m_sendSlots[i].msg, m_sendSlots[i].size, m_address, m_port);
            }
        }
    }
    for (i = 0; i < 32; i++) {
        CNetSession *session = PlayerSession(this);
        if (NetPeerStampStale(i, session, id)) {
            SNetOutEntry &entry = session->m_out[i];
            CNetMsgHeader *msg = entry.msg;
            int size = entry.size;
            if (!(msg->flags & NETMSG_STALE))
                MarkMsg(msg, size);
            entry.msg->flags |= NETMSG_PENDING;
            SealMsg(entry.msg, size);
            ((CNetTransportRaw *)m_transport)->SendTo(entry.msg, entry.size, m_address, m_port);
            char text[16];
            unsigned int addr = m_address;
            SIpOctets octets(addr);
            _snprintf(text, 16, "%d.%d.%d.%d", octets.a, octets.b, octets.c, octets.d);
            entry.sentStamp = m_clock;
        }
    }
}

// FUNCTION: 0x001b7040
void CNetPlayer::ReceiveMessage(CNetMsgHeader *msg, int size)
{
    for (int i = 0; i < m_numMsgSlots; i++) {
        if (msg->type == m_receiveSlots[i].type) {
            if (size > 16)
                g_netTypeHook(msg->type);
            if (msg->reliable & NETMSGREL_RELIABLE) {
                ((PFN_NetHandler)m_receiveSlots[i].handler)(msg, size, m_receiveSlots[i].arg);
                return;
            }
            bool isVoice = msg->type == NETMSGTYPE_VOICE;   // speech is taken even when it is late
            CNetMsgHeader *dst = m_receiveSlots[i].msg;
            unsigned short last = dst->stamp;
            if (last == 0xffff || (msg->stamp < 0x5555 && last > 0xaaaa) ||
                (!(last < 0x5555 && msg->stamp > 0xaaaa) && msg->stamp > last) || isVoice)
                memcpy(dst, msg, size);
            return;
        }
    }
}

// FUNCTION: 0x001b7100
void ReceiveAckOrNack(CNetPlayer *player, CNetMsgHeader *msg)
{
    for (int i = 0; i < player->m_numMsgSlots; i++) {
        if (msg->type == player->m_receiveSlots[i].type) {
            PFN_NetMsgHandler handler = (PFN_NetMsgHandler)player->m_receiveSlots[i].ackHandler;
            if (handler) {
                if (msg->reliable & NETMSGREL_ACK)
                    handler(1, msg, player->m_receiveSlots[i].arg);
                else
                    handler(0, msg, player->m_receiveSlots[i].arg);
            }
            return;
        }
    }
}

// FUNCTION: 0x001b7160
void __stdcall RegisterMessageType(CNetPlayer *player, int id, CNetMsgHeader *send, CNetMsgHeader *receive,
                                int size, int handler, int ackHandler, int arg)
{
    SNetMsgSlot *sendSlot = &player->m_sendSlots[player->m_numMsgSlots];
    sendSlot->type = id;
    sendSlot->msg = send;
    sendSlot->size = size;
    SNetMsgSlot *receiveSlot = &player->m_receiveSlots[player->m_numMsgSlots];
    receiveSlot->size = size;
    receiveSlot->type = id;
    receiveSlot->msg = receive;
    player->m_receiveSlots[player->m_numMsgSlots].handler = handler;
    player->m_receiveSlots[player->m_numMsgSlots].ackHandler = ackHandler;
    player->m_receiveSlots[player->m_numMsgSlots].arg = arg;
    send->Reset();
    if (receive)
        receive->Reset();
    player->m_numMsgSlots++;
}

// FUNCTION: 0x001b7240 ?UnRegisterMessageType@@YAXPAUCNetPlayer@@H@Z
// Removes the send and the receive slot of a message type: resets the message received into, moves the last slots into the hole.
void UnRegisterMessageType(CNetPlayer *player, int type)
{
    for (int i = 0; i < player->m_numMsgSlots; i++) {
        if (player->m_sendSlots[i].type != type)
            continue;
        if (player->m_receiveSlots[i].msg)
            player->m_receiveSlots[i].msg->Reset();
        SNetMsgSlot *slot;
        if (player->m_numMsgSlots > 1) {
            player->m_sendSlots[i] = player->m_sendSlots[player->m_numMsgSlots - 1];
            player->m_receiveSlots[i] = player->m_receiveSlots[player->m_numMsgSlots - 1];
            slot = &player->m_sendSlots[player->m_numMsgSlots - 1];
            slot->type = -1;
            slot->size = -1;
            slot->msg = 0;
            slot = &player->m_receiveSlots[player->m_numMsgSlots - 1];
            slot->type = -1;
            slot->size = -1;
            slot->msg = 0;
        } else {
            slot = &player->m_sendSlots[i];
            slot->type = -1;
            slot->size = -1;
            slot->msg = 0;
            slot = &player->m_receiveSlots[i];
            slot->type = -1;
            slot->size = -1;
            slot->msg = 0;
        }
        player->m_numMsgSlots--;
        return;
    }
}

// FUNCTION: 0x001b7380
void CNetPlayer::UnRegisterAllMessages()
{
    int i = 0;
    if (0 < m_numMsgSlots) {
        int *p = (int *)&m_sendSlots[0].msg;      // the loop walks from the first send slot's msg field; the receive slots are 0x90 ints on
        do {
            CNetMsgHeader *m = (CNetMsgHeader *)p[0x90];
            if (m)
                m->Reset();
            p[-2] = -1;
            p[-1] = -1;
            p[0] = 0;
            p[0x8e] = -1;
            p[0x8f] = -1;
            p[0x90] = 0;
            i++;
            p += 6;
        } while (i < m_numMsgSlots);
    }
    m_numMsgSlots = 0;
}

// FUNCTION: 0x001b73f0
void CNetPlayer::UpdateSendMessageLength(int type, int size)
{
    for (int i = 0; i < m_numMsgSlots; i++) {
        if (m_sendSlots[i].type == type) {
            m_sendSlots[i].size = size;
            return;
        }
    }
}

// FUNCTION: 0x001b7420
void SetPeerPort(SPeerTable *table, int id, int port)
{
    table->Find(id)->m_port = port;     // a missing peer is dereferenced as is
}

// FUNCTION: 0x001b7450
// Send hook of the link (the packet's first byte is a flag byte; the hook clears its low bit).
void NetSendHook(const void *buf)
{
    if (buf)
        *(unsigned char *)buf &= 0xFE;
}

typedef char CheckLayout_CNetSession[offsetof(CNetSession, m_sessionMsgs) == 0x3A0 && offsetof(CNetSession, m_voip) == 0x91B8 ? 1 : -1];

// FUNCTION: 0x001b7460
// Empties the session. `ids` are the player objects, `base` and `total` the memory for the messages of m_out and its size,
// `stride` the size of one. The buffer's address must be computed into a local before the other fields are stored, and the first
// three message slots cleared field by field.
void CNetSession::ConstructManager(const int *ids, int base, int total, int stride, int count)
{
    CONV_STACK(base);
    CONV_STACK(total);
    CONV_STACK(stride);
    int i = 0;
    while (i < count) {
        m_unusedPlayers[i] = (CNetPlayer *)ids[i];
        m_players[i] = 0;
        m_previousPlayers[i] = 0;
        i++;
    }
    for (; i < 8; i++) {
        m_unusedPlayers[i] = 0;
        m_players[i] = 0;
        m_previousPlayers[i] = 0;
    }
    m_outMsgSize = stride;
    m_numUnusedPlayers = m_maxPlayers = count;
    m_outMsgPool = (char *)base;
    m_numPlayers = 0;
    m_outMsgPoolSize = total;
    m_numPreviousPlayers = 0;
    m_transport = 0;
    m_ackHook = 0;
    m_nextOut = 0;
    for (int j = 0; j < 32; j++) {
        SNetOutEntry *e = &m_out[j];
        char *buffer = m_outMsgPool + j * m_outMsgSize;
        e->playerId = -1;
        e->size = 0;
        e->sentStamp = -1;
        e->msg = (CNetMsgHeader *)buffer;
        e->done = true;
    }
    m_sessionMsgs[0].flags = 0;
    m_sessionMsgs[0].senderId = -1;
    m_sessionMsgs[0].receiverId = -1;
    m_sessionMsgs[0].type = -1;
    m_sessionMsgs[0].reliable = 0;
    m_sessionMsgs[1].flags = 0;
    m_sessionMsgs[1].senderId = -1;
    m_sessionMsgs[1].receiverId = -1;
    m_sessionMsgs[1].type = -1;
    m_sessionMsgs[1].reliable = 0;
    m_sessionMsgs[2].flags = 0;
    m_sessionMsgs[2].senderId = -1;
    m_sessionMsgs[2].receiverId = -1;
    m_sessionMsgs[2].type = -1;
    m_sessionMsgs[2].reliable = 0;
    m_sessionMsgs[0].dest = 0xFF;
    m_sessionMsgs[1].dest = 0xFF;
    m_sessionMsgs[2].dest = 0xFF;
    m_sessionMsgs[0].stamp = 0xFFFF;
    m_sessionMsgs[1].stamp = 0xFFFF;
    m_sessionMsgs[2].stamp = 0xFFFF;
    m_sessionMsgs[3].Reset();
    m_sessionMsgs[4].Reset();
    m_sessionMsgs[5].Reset();
    m_sessionMsgs[6].Reset();
    m_sessionMsgs[7].Reset();
    m_sessionMsgs[8].Reset();
    m_sessionMsgs[9].Reset();
    m_sessionMsgs[10].Reset();
    m_sessionMsgs[11].Reset();
    m_sessionMsgs[12].Reset();
    m_sessionMsgs[13].Reset();
    m_sessionMsgs[14].Reset();
    m_sessionMsgs[15].Reset();
    m_sessionMsgs[16].Reset();
    m_sessionMsgs[17].Reset();
    m_sessionMsgs[18].Reset();
    m_sessionMsgs[19].Reset();
    for (int k = 0; k < 30; k++) {
        ((int *)m_seen)[k] = -1;        // all ten entries
    }
    m_nextSeen = 0;
    m_natDataManager.Construct();
    m_managerStep = LOADSTEP_BEGIN;
}

// FUNCTION: 0x001b79c0
void CNetSession::DestructManager()
{
    for (int i = 0; i < 8; i++) {
        m_players[i] = 0;
        m_unusedPlayers[i] = 0;
        m_previousPlayers[i] = 0;
    }
    m_maxPlayers = 0;
    m_numPlayers = 0;
    m_numUnusedPlayers = 0;
    m_numPreviousPlayers = 0;
    m_transport = 0;
    m_localPlayerId = -1;
    m_outMsgSize = 0;
    m_ackHook = 0;
    m_managerStep = LOADSTEP_DESTROYED;
}

// FUNCTION: 0x001b7a40 ?PrepareManager@CNetSession@@QAE_NPAVCXNetLink@@HHM@Z
// The order of the parameters must stay (the only call is at 0x9668F).
bool CNetSession::PrepareManager(CXNetLink *link, int addressHook, int ackHook, float time)
{
    CONV_STACK(ackHook);
    CONV_STACK(time);
    switch (m_managerStep) {
    case LOADSTEP_BEGIN:
    case LOADSTEP_RELEASED:
        m_transport = link;
        m_gameId = 0xff;
        *(int *)&m_ackHook = ackHook;
        *(int *)&m_addressHook = addressHook;
        ResetMessages();
        ((CXNetLink *)m_transport)->m_sendHook = NetSendHook;
        m_managerStep = NETPREP_PEER_TABLE;
        // fall through
    case NETPREP_PEER_TABLE:
        if (!m_natDataManager.Prepare(link, this, *(int *)&time))
            return false;
        m_managerStep = LOADSTEP_READY;
    }
    m_playersFinal = true;
    return true;
}

// FUNCTION: 0x001b7ab0
// Sets the id of the game (messages with another id are refused) and clears the twenty header-only messages.
// The second loop tests message 10 + i but clears the pending bit of message i: the original's own slip
// (0x1B7BD2 tests [eax-8], 0x1B7BD7 clears [eax-0xA8]). A message of the second ten that waits is only freed when it is
// marked NETMSG_STALE too.
void CNetSession::SetGameID(int id)
{
    unsigned char b = (unsigned char)id;
    m_gameId = b;
    if (b == 0xff)
        m_gameId = 0;
    m_transport->ClearSendBuffer();
    for (int i = 0; i < 10; i++) {
        CNetMsgHeader *m = &m_sessionMsgs[i];
        if (m->flags & NETMSG_PENDING)
            m_sessionMsgs[i].flags &= ~NETMSG_PENDING;
        if (m->flags & NETMSG_STALE)
            m->Reset();
        unsigned char *dest = &m->dest;
        *dest = 0;
    }
    for (int i = 0; i < 10; i++) {
        CNetMsgHeader *m = &m_sessionMsgs[10 + i];
        if (m->flags & NETMSG_PENDING)
            m_sessionMsgs[i].flags &= ~NETMSG_PENDING;
        if (m->flags & NETMSG_STALE)
            m->Reset();
        unsigned char *dest = &m->dest;
        *dest = 0;
    }
}

// FUNCTION: 0x001b7cc0
void CNetSession::ClearAllPlayers()
{
    for (int i = 0; i < m_numPlayers; i++) {
        if (m_players[i]) {
            int id = m_players[i]->id;
            for (int j = 0; j < NET_PEER_SLOTS; j++) {
                if (m_natDataManager.table.slots[j].id == id) {
                    SPeerSlot *slot = &m_natDataManager.table.slots[j];
                    unsigned char *flag = &slot->m_socketSuspended;
                    if (*flag) {
                        m_natDataManager.m_transport->ResumeSocket(1000);
                        *flag = 0;
                    }
                    slot->Reset(-1);
                    break;
                }
            }
            ((SPlayerVtable *)m_players[i])->Release();
            m_unusedPlayers[m_numUnusedPlayers] = m_players[i];
            m_numUnusedPlayers++;
            m_players[i] = 0;
        }
    }
    m_numPlayers = 0;
    m_localPlayerId = -1;
    m_hostPlayerId = -1;
}

// FUNCTION: 0x001b7d80
void CNetSession::RegisterPlayer(int id, int address, int port, int race)
{
    for (int i = 0; i < m_numPreviousPlayers; i++) {
        if (m_previousPlayers[i] && m_previousPlayers[i]->id == id) {
            m_players[m_numPlayers] = m_previousPlayers[i];
            m_previousPlayers[i] = 0;
            m_numPlayers++;
            return;
        }
    }
    m_numUnusedPlayers--;
    SPlayerInit *p = (SPlayerInit *)m_unusedPlayers[m_numUnusedPlayers];
    p->Init(address, port, m_transport, id, race);
    m_players[m_numPlayers] = (CNetPlayer *)p;
    m_numPlayers++;
    SPeerTable *t = &m_natDataManager.table;
    for (int j = 0; j < NET_PEER_SLOTS; j++) {
        if (t->slots[j].id < 0) {
            t->slots[j].Reset(id);
            break;
        }
    }
    RegisterNATMessageTypes(t, id);
}

// FUNCTION: 0x001b7e40
int CNetSession::FindFreeSlot()
{
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i] == 0)
            return i;
    return -1;
}

// FUNCTION: 0x001b7e70
CNetPlayer *CNetSession::FindPlayer(int id)
{
    if (id == m_localPlayerId)
        return 0;
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i] && m_players[i]->id == id)
            return m_players[i];
    return 0;
}

// FUNCTION: 0x001b7eb0
void CNetSession::SendMessages()
{
    CONV_STACK_THIS();
    if (m_active) {
        for (int i = 0; i < m_numPlayers; i++)
            if (m_players[i])
                m_players[i]->SendMessages();
    }
}

// ---- 0x001B7EF0 receive pump -----------------------------------------------------------------
void (*g_netTypeHook)(int) = 0;     // 0x004A1EC0 in front of the counters, as in the game
int g_netRxPackets = 0; // 0x004A1EC4 datagrams taken off the transport (debug counter)
int g_netRxAccepted = 0;  // 0x004A1EC8 datagrams from a known player address that were accepted
int g_unknown4A1ECC[3] = { 0 };                          // 0x004A1ECC nothing touches them
// 0x3000 bytes at 0x0049C148 that nothing in the game touches. The PS2 version's GtNATDataManager.cpp has three buffers for the
// replies and requests of the port mapping that are exactly as large together; its code is not in the Xbox version.
char g_portMapReply[0x2000];
char g_portMapPacket[0x800];
char g_portMapPacketBody[0x800];

// FUNCTION: 0x001b7ef0
// Drains the transport's receive queue and routes each datagram: receipts; messages of another game or from an unknown
// sender, which are refused; and messages from known players, which are accepted, checked for repeats and handed to the player.
// (A receipt goes back for reliable messages only.) A message of a known player from another address goes to the address hook,
// and one with a wrong checksum ends the loop for this frame.
void CNetSession::ReceiveMessages()
{
    CONV_STACK_THIS();
    if (!m_transport || !m_active)
        return;
    char addrText[16];
    g_netRxPackets = 0;
    g_netRxAccepted = 0;
    // Must stay a loop with a flag.
    bool queueEmpty = false;
    while (!queueEmpty) {
        CNetSession *session = this;
        void *buf;
        DWORD fromAddr, fromPort;
        int size = session->m_transport->ReceiveFrom(&buf, &fromAddr, &fromPort);
        if (size <= 0) {
            queueEmpty = true;
            continue;
        }
        if (fromAddr == session->m_natDataManager.m_ignoredAddress)
            continue;
        g_netRxPackets++;
        CNetMsgHeader *msg = (CNetMsgHeader *)buf;
        if (!CheckPacketParity((unsigned char *)msg, size))
            break;
        msg->flags &= 0xfd;             // without NETMSG_STALE
        if (!CheckForAck(msg) && !CheckForNack(msg)) {
            if (msg->dest != session->m_gameId) {
                ThrowAwayMessage(msg, fromAddr, fromPort);
            } else {
                int playerId = msg->senderId;
                CNetPlayer *player = FindPlayer(playerId);
                if (player) {
                    DWORD knownAddr = player->m_address;
                    if (knownAddr != fromAddr) {
                        IpToString(addrText, fromAddr);
                        IpToString(addrText, knownAddr);
                        if (session->m_addressHook)
                            session->m_addressHook(player, fromAddr, knownAddr);
                    } else {
                        g_netRxAccepted++;
                        AcceptMessage(msg, fromAddr, fromPort);
                        if (!MessageIsDuplicate(msg))
                            player->ReceiveMessage(msg, size);
                        SetPeerPort(&m_natDataManager.table, playerId, fromPort);
                    }
                } else {
                    IpToString(addrText, fromAddr);
                    ThrowAwayMessage(msg, fromAddr, fromPort);
                }
            }
        } else {
            CNetPlayer *ackedPlayer = FindPlayer(msg->receiverId);
            if (ackedPlayer)
                ReceiveAckOrNack(ackedPlayer, msg);
        }
    }
}

static inline bool NetMsgEqual(const unsigned char *a, const unsigned char *b, int n)
{
    for (int k = 0; k < n; k++)
        if (a[k] != b[k])
            return false;
    return true;
}

// FUNCTION: 0x001b80c0
void CNetSession::AddBufferedReliableMessage(int playerId, const unsigned char *data, int size)
{
    SNetOutEntry *e = 0;
    // First free entry, starting at the rotating cursor.
    for (int tries = 0; tries < 32; tries++) {
        if (m_out[m_nextOut].done && !(m_out[m_nextOut].msg->flags & NETMSG_PENDING)) {
            e = &m_out[m_nextOut];
            break;
        }
        m_nextOut++;
        if (m_nextOut >= 32)
            m_nextOut = 0;
    }
    if (!e)
        return;
    // Drop it if an identical message is already pending.
    for (int j = 0; j < 32; j++) {
        SNetOutEntry *o = &m_out[j];
        if (!o->done && o->playerId == playerId) {
            const unsigned char *buffered = (const unsigned char *)o->msg;
            if (buffered[3] == data[3] && NetMsgEqual(data, buffered, size))      // [3]: CNetMsgHeader::type
                return;
        }
    }
    memcpy(e->msg, data, size);
    e->playerId = playerId;
    e->size = size;
    e->sentStamp = -1;
    e->done = false;
}

// FUNCTION: 0x001b81b0
void CNetSession::ClearBufferedMessages()
{
    m_nextOut = 0;
    for (int i = 0; i < 32; ++i)
        m_out[i].Reset((CNetMsgHeader *)(m_outMsgPool + i * m_outMsgSize));
}

// FUNCTION: 0x001b8270
// Sends the receipt for a reliable message: its header alone, with the same type, stamp and player ids, by which the sender finds
// the message in its resend buffer (CheckForAck). It uses the first of m_sessionMsgs[0..9] that is not pending; without one no
// receipt goes out, and the sender tries again.
void CNetSession::AcceptMessage(CNetMsgHeader *msg, DWORD addr, DWORD port)
{
    if (!(msg->reliable & NETMSGREL_RELIABLE))
        return;

    // A free one of the ten headers for receipts.
    CNetMsgHeader *receipt = 0;
    for (int i = 0; i < 10; i++) {
        if (!(m_sessionMsgs[i].flags & NETMSG_PENDING)) {
            receipt = &m_sessionMsgs[i];
            break;
        }
    }
    if (!receipt)
        return;

    // The header of the message goes back, marked as a receipt.
    int type = msg->type;
    int receiverId = msg->receiverId;
    int senderId = msg->senderId;
    receipt->stamp = msg->stamp;
    receipt->type = type;
    receipt->flags = NETMSG_PENDING | NETMSG_STALE;
    receipt->senderId = senderId;
    receipt->receiverId = receiverId;
    receipt->reliable = NETMSGREL_ACK;
    receipt->dest = 0;

    // The checksum over the header, taken with flags of 0, goes into the other six bits of the flags.
    // ONLY-MATCHING: the pointer copied twice; otherwise the compiler drops the first store of the flags as useless.
    unsigned char sum = 0;
    CNetMsgHeader *sealed = receipt;
    CNetMsgHeader *header = sealed;
    header->flags = 0;
    int byteIndex = 0;
    do {
        sum ^= ((unsigned char *)receipt)[byteIndex];
        byteIndex++;
    } while (byteIndex < 16);
    receipt->flags = sum | NETMSG_PENDING | NETMSG_STALE;
    m_transport->SendTo(receipt, 16, addr, (WORD)port);
}

// FUNCTION: 0x001b8300
// The same for a message that is refused, with a receipt that says so (CheckForNack), from m_sessionMsgs[10..19].
void CNetSession::ThrowAwayMessage(CNetMsgHeader *msg, DWORD addr, DWORD port)
{
    if (!(msg->reliable & NETMSGREL_RELIABLE))
        return;

    CNetMsgHeader *receipt = 0;
    for (int i = 0; i < 10; i++) {
        if (!(m_sessionMsgs[10 + i].flags & NETMSG_PENDING)) {
            receipt = &m_sessionMsgs[10 + i];
            break;
        }
    }
    if (!receipt)
        return;

    int type = msg->type;
    int receiverId = msg->receiverId;
    int senderId = msg->senderId;
    receipt->stamp = msg->stamp;
    receipt->type = type;
    receipt->flags = NETMSG_PENDING | NETMSG_STALE;
    receipt->senderId = senderId;
    receipt->receiverId = receiverId;
    receipt->reliable = NETMSGREL_NACK;
    receipt->dest = 0;

    // ONLY-MATCHING: as in AcceptMessage
    unsigned char sum = 0;
    CNetMsgHeader *sealed = receipt;
    CNetMsgHeader *header = sealed;
    header->flags = 0;
    int byteIndex = 0;
    do {
        sum ^= ((unsigned char *)receipt)[byteIndex];
        byteIndex++;
    } while (byteIndex < 16);
    receipt->flags = sum | NETMSG_PENDING | NETMSG_STALE;
    m_transport->SendTo(receipt, 16, addr, (WORD)port);
}

// True when `e` (entry i, from the same sender) shows that msg was already received or is older than the last one
// of its type; otherwise an entry of the same type is remembered in `slot` for reuse.
static __forceinline bool CheckSeen(const SNetSeen *e, const CNetMsgHeader *msg, int i, int &slot)
{
    unsigned short stamp = msg->stamp;
    if (e->stamp == stamp && e->type == msg->type)
        return true;
    if (e->type == msg->type) {
        unsigned short last = (unsigned short)e->stamp;
        if (last < 0x5555 && stamp > 0xaaaa)
            return true;
        if (!(stamp < 0x5555 && last > 0xaaaa) && last > stamp)
            return true;
    }
    if (e->type == msg->type)
        slot = i;
    return false;
}

// FUNCTION: 0x001b8390
// True when the (reliable) message was received before; otherwise remembers it. The entry pointer must start after the
// counter.
bool CNetSession::MessageIsDuplicate(CNetMsgHeader *msg)
{
    int found = -1;
    int i;
    if (!(msg->reliable & NETMSGREL_RELIABLE)) {
        return false;
    }
    SNetSeen *e;
    for (i = 0, e = m_seen; i < 10; i++, e++) {
        if (e->senderId == msg->senderId) {
            if (CheckSeen(e, msg, i, found))
                return true;
        }
    }
    if (found != -1) {
        m_seen[found].senderId = msg->senderId;
        m_seen[found].stamp = msg->stamp;
        m_seen[found].type = msg->type;
        return false;
    }
    m_seen[m_nextSeen].senderId = msg->senderId;
    m_seen[m_nextSeen].stamp = msg->stamp;
    m_seen[m_nextSeen].type = msg->type;
    if (++m_nextSeen >= 10) {
        m_nextSeen = 0;
    }
    return false;
}


// FUNCTION: 0x001b84e0
// True when the message is a receipt. The message it is for, found by its stamp, type and player ids, is then done and is not
// sent again.
bool CNetSession::CheckForAck(CNetMsgHeader *msg)
{
    CONV_STACK_THIS();
    if (msg->reliable & NETMSGREL_ACK) {
        for (int i = 0; i < 32; i++) {
            SNetOutEntry *e = &m_out[i];
            if (m_out[i].done)
                continue;
            // The receipt takes over the NETMSG_STALE of the message compared with; nothing below reads it.
            unsigned char stale = m_out[i].msg->flags & NETMSG_STALE;
            if (stale && !(msg->flags & NETMSG_STALE))
                msg->flags |= NETMSG_STALE;
            else if (stale != NETMSG_STALE && (msg->flags & NETMSG_STALE))
                msg->flags &= 0xfd;
            if (m_out[i].msg->stamp == msg->stamp && m_out[i].msg->type == msg->type &&
                m_out[i].msg->senderId == msg->senderId && m_out[i].msg->receiverId == msg->receiverId) {
                if (m_ackHook)
                    m_ackHook(msg->senderId, e->msg->type, e->msg->stamp);
                m_out[i].done = true;
                break;
            }
        }
        if (msg->flags & NETMSG_STALE)
            msg->flags &= 0xfd;
        return true;
    }
    if (msg->flags & NETMSG_STALE)
        msg->flags &= 0xfd;
    return false;
}

// FUNCTION: 0x001b85a0
// The same for the receipt of a refused message: that one is given up, without a call of the hook.
bool CNetSession::CheckForNack(CNetMsgHeader *msg)
{
    CONV_STACK_THIS();
    if (msg->reliable & NETMSGREL_NACK) {
        for (int i = 0; i < 32; i++) {
            if (m_out[i].done)
                continue;
            unsigned char stale = m_out[i].msg->flags & NETMSG_STALE;
            if (stale && !(msg->flags & NETMSG_STALE))
                msg->flags |= NETMSG_STALE;
            else if (stale != NETMSG_STALE && (msg->flags & NETMSG_STALE))
                msg->flags &= 0xfd;
            if (m_out[i].msg->stamp == msg->stamp && m_out[i].msg->type == msg->type &&
                m_out[i].msg->senderId == msg->senderId && m_out[i].msg->receiverId == msg->receiverId) {
                m_out[i].done = true;
                break;
            }
        }
        if (msg->flags & NETMSG_STALE)
            msg->flags &= 0xfd;
        return true;
    }
    if (msg->flags & NETMSG_STALE)
        msg->flags &= 0xfd;
    return false;
}

// FUNCTION: 0x001b8650
int CNetSession::FindPlayerSlot(int id)
{
    if (id == m_localPlayerId) {
        for (int i = 0; i < m_numPlayers; i++)
            if (m_players[i] == 0)
                return i;
        return -1;
    }
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i] && m_players[i]->id == id)
            return i;
    return -1;
}

// FUNCTION: 0x001b86a0
void CNetSession::FinalisePlayerList()
{
    for (int i = 0; i < m_numPreviousPlayers; i++) {
        CNetPlayer *c = m_previousPlayers[i];
        if (c) {
            int id = c->id;
            for (int j = 0; j < NET_PEER_SLOTS; j++) {
                if (m_natDataManager.table.slots[j].id == id) {
                    SPeerSlot *slot = &m_natDataManager.table.slots[j];
                    unsigned char *flag = &slot->m_socketSuspended;
                    if (*flag) {
                        m_natDataManager.m_transport->ResumeSocket(1000);
                        *flag = 0;
                    }
                    slot->Reset(-1);
                    break;
                }
            }
            ((SPlayerVtable *)m_previousPlayers[i])->Release();
            m_unusedPlayers[m_numUnusedPlayers] = m_previousPlayers[i];
            m_numUnusedPlayers++;
        }
    }
    m_numPreviousPlayers = 0;
    m_playersFinal = true;
}

// FUNCTION: 0x001b8750
void CNetSession::ClearSeenMessages()
{
    for (int i = 0; i < 30; i++)
        ((int *)m_seen)[i] = -1;        // all ten entries
    m_nextSeen = 0;
}

// FUNCTION: 0x001b8820
void CNetClockSync::Start()
{
    CNetSession *session = m_session;
    CNetPlayer *player = FindPlayerInline(session, session->m_hostPlayerId);   // a missing player is dereferenced as is
    if (!HasMessageSlot(player, NETMSGTYPE_CLOCK))
        RegisterMessageType(player, NETMSGTYPE_CLOCK, &m_request.m_hdr, &m_reply.m_hdr, 0x20, 0, 0, 0);
    m_lastStamp = 0xFFFF;
    m_roundTripIndex = 0;
    m_replies = 0;
    m_numRoundTrips = 0;
    m_offsetIndex = 0;
    m_numOffsets = 0;
    for (int i = 0; i < 4; i++)
        m_roundTrip[i] = 0.0f;
    for (int i = 0; i < 4; i++)
        m_offset[i] = 3.4028235e38f;
}

// FUNCTION: 0x001b88f0
void SNetMsgPair::Unregister()
{
    CNetSession *s = m_session;
    if (s->m_hostPlayerId == s->m_localPlayerId)
        return;
    for (int i = 0; i < s->m_numPlayers; i++) {
        if (s->m_players[i] && s->m_players[i]->id == s->m_hostPlayerId) {
            CNetPlayer *p = s->m_players[i];
            if (!p)
                return;
            for (int j = 0; j < p->m_numMsgSlots; j++) {
                if (p->m_sendSlots[j].type == NETMSGTYPE_CLOCK) {
                    UnRegisterMessageType(p, NETMSGTYPE_CLOCK);
                    return;
                }
            }
            return;
        }
    }
}
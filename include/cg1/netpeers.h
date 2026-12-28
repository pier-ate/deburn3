// Per-peer connection slots of the online session's transport layer (src/cg1/online/netpeers.cpp).
// A table holds eight slots of 0x90 bytes; the slot carries the peer's
// player id at +0x14 and is found by that id.
#ifndef CG1_NETPEERS_H
#define CG1_NETPEERS_H

#include "net/netmsg.h"                 // CNetMsgHeader

enum { NET_PEER_SLOTS = 8 };

// The connection to one other console. Little of it is used: what Reset alone writes has no name.
struct SPeerSlot
{
    int            state;               // +0x00 (4 = idle after Reset)
    int            m_04, m_08, m_0C, m_10;
    int            id;                  // +0x14 the peer's player id, -1 = free
    int            m_port;              // +0x18 the last message came from this port (SetPeerPort), -1 = none
    int            m_1C;
    int            m_testState;                // +0x20 state of the connection test: from 7 back to 6 when the peer refuses our message
    int            m_24, m_28;
    float          m_2C;
    int            m_30;
    unsigned char  m_34;
    char           pad35[0x54 - 0x35];
    float          m_54;
    unsigned char  m_heard;             // +0x58 the peer's test message (type 4) has come
    unsigned char  m_acked;             // +0x59 the peer confirmed ours
    unsigned char  m_5A, m_5B, m_5C, m_5D;
    unsigned char  m_socketSuspended;                // +0x5E the link's socket is suspended for this peer: resumed when the slot is given up
    char           pad5F;
    CNetMsgHeader  m_msgs[3];           // +0x60 the messages registered for the peer: NETMSGTYPE_NAT_5, (not used), NETMSGTYPE_NAT_TEST. Nothing found posts them

    void Reset(int id);                 // 0x1B6840 (this=EAX, id=ECX)
};
typedef char CheckSize_SPeerSlot[sizeof(SPeerSlot) == 0x90 ? 1 : -1];

// The connections to all other consoles.
struct SPeerTable
{
    SPeerSlot slots[NET_PEER_SLOTS];

    void ResetFinaliseNATDataVariables();                    // 0x1B6BC0 (this=EAX): Reset(-1) on every slot
    SPeerSlot *Find(int id)
    {
        for (int i = 0; i < NET_PEER_SLOTS; i++)
            if (slots[i].id == id)
                return &slots[i];
        return 0;
    }
};

class CXNetLink;                        // cg1/xnetlink.h
struct CNetSession;                     // net/netsession_min.h

// Gets the consoles behind address translating routers (NAT) to reach each other: the peer table at +0, the game's
// link and the state of the work. Sits at +0x4E0 of the session (this = ECX/ESI). The members without a name are written,
// never read.
struct CNATDataManager
{
    SPeerTable   table;                 // +0x000
    int          m_480;                 // +0x480 4, as SPeerSlot::state
    int          m_pad484[4];              // +0x484 -1
    char         pad494[0x524 - 0x494];
    CXNetLink   *m_transport;               // +0x524 the session's link; 0 = not prepared
    CNetSession *m_session;                 // +0x528
    char         pad52c[0x53C - 0x52C];
    int          m_ignoredAddress;      // +0x53C datagrams from it are thrown away (ReceiveMessages), -1 = none
    int          m_540;                 // +0x540
    char         pad544[0x554 - 0x544];
    int          m_554, m_558;          // +0x554
    char         m_addrText[16];        // +0x55C
    unsigned     m_ip;                  // +0x56C the same as a number, -1 = none
    int          m_570;                 // +0x570
    int          m_574;                 // +0x574
    int          m_578;                 // +0x578
    int          m_lobbyAddress;                 // +0x57C the lobby server's address as a number (net/netsession.cpp)
    float       m_580;                 // +0x580 (-1 after Release)
    int          m_584;                 // +0x584
    int          m_588;                 // +0x588
    int          m_58C;                 // +0x58C
    char         pad590[0xAA4 - 0x590];
    int          m_AA4;                 // +0xAA4
    char         padAA8[0xAC2 - 0xAA8];
    char         m_AC2;                 // +0xAC2
    char         padAC3[0xAC8 - 0xAC3];
    int          m_AC8;                 // +0xAC8

    // `time` has the bits of a float, the time now; it is not read.
    bool Prepare(CXNetLink *link, CNetSession *session, int time);    // 0x1B6A20 (this=ECX, link=EAX, ret 8)
    void Construct();                        // 0x1B6900 (this=ESI)
    bool Release();                       // 0x1B6A90 (this=ESI)
    bool PreparePortMap(CXNetLink *link, CNetSession *session);       // 0x1B6CD0 (this=ESI, link=EAX, ret 4)
};
typedef char CheckSize_CNATDataManager[sizeof(CNATDataManager) == 0xACC ? 1 : -1];

// 0x1B6B40 (cdecl; reached through a pointer): our test message (type 4) reached the peer that msg->receiverId names, or was refused.
void NATTestConnectionMessageDeliveredCallback(bool delivered, const CNetMsgHeader *msg, SPeerTable *table);
// 0x1B6BF0 (id=EAX, table on the stack, ret 4): registers message types 5 and 4 for the player. `table` is the start of a CNATDataManager.
void __stdcall RegisterNATMessageTypes(SPeerTable *table, int id);
void SetPeerPort(SPeerTable *table, int id, int port);                    // 0x1B7420 (table=EDX, port=ESI, id=EDI)
void NATTestConnectionMessageArrivedCallback(const CNetMsgHeader *msg, int unused, SPeerTable *table);         // 0x1B6B00 (cdecl; reached through a pointer)

#endif

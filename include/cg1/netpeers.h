// Per-peer connection slots of the online session's transport layer (src/cg1/online/netpeers.cpp).
// A table holds eight slots of 0x90 bytes; the slot carries the peer's
// address id at +0x14 and is found by that id.
#ifndef CG1_NETPEERS_H
#define CG1_NETPEERS_H

#include "net/netmsg.h"                 // CNetMsgHeader

enum { NET_PEER_SLOTS = 8 };

// The connection to one other console. Little of it is used: what Reset alone writes has no name.
struct SPeerSlot
{
    int            state;               // +0x00 (4 = idle after Reset)
    int            m_04, m_08, m_0C, m_10;
    int            id;                  // +0x14 peer id, -1 = free
    int            m_port;              // +0x18 the last message came from this port (SetPeerValue), -1 = none
    int            m_1C;
    int            m_20;                // +0x20 7 becomes 6 when the peer refuses our message
    int            m_24, m_28;
    float          m_2C;
    int            m_30;
    unsigned char  m_34;
    char           pad35[0x54 - 0x35];
    float          m_54;
    unsigned char  m_heard;             // +0x58 the peer's message of type 4 has come (OnPeerMsg)
    unsigned char  m_acked;             // +0x59 the peer confirmed ours (PeerMsgSetFlag)
    unsigned char  m_5A, m_5B, m_5C, m_5D;
    unsigned char  m_tellOwner;                // +0x5E the owner is told when the slot is given up (its slot 4)
    char           pad5F;
    CNetMsgHeader  m_msgs[3];           // +0x60 what is sent to the peer: type 5, (not used), type 4

    void Reset(int id);                 // 0x1B6840 (this=EAX, id=ECX)
};
typedef char CheckSize_SPeerSlot[sizeof(SPeerSlot) == 0x90 ? 1 : -1];

// The connections to all other consoles.
struct SPeerTable
{
    SPeerSlot slots[NET_PEER_SLOTS];

    void ResetAll();                    // 0x1B6BC0 (this=EAX): Reset(-1) on every slot
    SPeerSlot *Find(int id)
    {
        for (int i = 0; i < NET_PEER_SLOTS; i++)
            if (slots[i].id == id)
                return &slots[i];
        return 0;
    }
};

// The peer owner (object with a vtable; slot 7 is called when a link is torn down). Its name text
// sits at +0x1C.
struct SPeerOwner
{
    virtual void Disconnect();
    virtual void SendTo();
    virtual void RecvFrom();
    virtual void Slot3();
    virtual void Slot4();
    virtual void Slot5();
    virtual void Slot6();
    virtual void Detach();              // slot 7
    char pad04[0x1C - 0x04];
    char address[16];                   // +0x1C "a.b.c.d"
};

// Transport link: the peer table at +0 followed by the owner and its state. Sits at +0x4E0 of the
// session (this = ECX/ESI).
struct SPeerLink
{
    SPeerTable   table;                 // +0x000
    int          m_480;                 // +0x480 4, as SPeerSlot::state
    int          m_pad484[4];              // +0x484 -1
    char         pad494[0x524 - 0x494];
    SPeerOwner  *m_owner;               // +0x524
    int          m_arg;                 // +0x528 the CNetSession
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
    int          m_57C;                 // +0x57C
    float        m_580;                 // +0x580 (-1 after Close)
    int          m_584;                 // +0x584
    int          m_588;                 // +0x588
    int          m_58C;                 // +0x58C
    char         pad590[0xAA4 - 0x590];
    int          m_AA4;                 // +0xAA4
    char         padAA8[0xAC2 - 0xAA8];
    char         m_AC2;                 // +0xAC2
    char         padAC3[0xAC8 - 0xAC3];
    int          m_AC8;                 // +0xAC8

    bool Attach(SPeerOwner *owner, int arg, int unused);    // 0x1B6A20 (this=ECX, owner=EAX, ret 8)
    void Init();                        // 0x1B6900 (this=ESI): the constructor-style reset of the whole link
    bool Close();                       // 0x1B6A90 (this=ESI)
    bool Open(SPeerOwner *owner, int arg);                  // 0x1B6CD0 (this=ESI, owner=EAX, ret 4)
};
typedef char CheckSize_SPeerLink[sizeof(SPeerLink) == 0xACC ? 1 : -1];

// 0x1B6B40 (cdecl; reached through a pointer): msg->ack names the slot; set = mark it, else 7 -> 6.
void PeerMsgSetFlag(bool set, const CNetMsgHeader *msg, SPeerTable *table);
void __stdcall NetPeerAssign(SPeerTable *table, int id);                  // 0x1B6BF0 (id=EAX, table on the stack, ret 4)
void SetPeerValue(SPeerTable *table, int id, int value);                    // 0x1B7420 (table=EDX, value=ESI, id=EDI)
void OnPeerMsg(const CNetMsgHeader *msg, int unused, SPeerTable *table);         // 0x1B6B00 (cdecl; reached through a pointer)

#endif

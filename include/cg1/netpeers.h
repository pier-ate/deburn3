// Per-peer connection slots of the online session's transport layer (src/cg1/online/online_001.cpp,
// 0x1B6640-0x1B8960). A table holds eight slots of 0x90 bytes; the slot carries the peer's
// address id at +0x14 and is found by that id. Field names are placeholders.
#ifndef CG1_NETPEERS_H
#define CG1_NETPEERS_H

enum { NET_PEER_SLOTS = 8 };

struct SPeerSlot                        // 0x90 bytes
{
    int            state;               // +0x00 (4 = idle after Reset)
    int            m_04, m_08, m_0C, m_10;
    int            id;                  // +0x14 peer id, -1 = free
    int            m_18;                // +0x18 (set by SetPeerValue)
    char           pad1c[0x58 - 0x1c];
    unsigned char  m_58;                // +0x58 (set by OnPeerMsg)
    char           pad59[0x90 - 0x59];

    void Reset(int id);                 // 0x1B6840 (this=EAX, id=ECX; not decompiled)
};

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

struct SPeerMsg
{
    int m_00;
    int id;                             // +0x04
};


// The peer owner (object with a vtable; slot 7 is called when a link is torn down). Its name text
// sits at +0x1C.
struct SPeerOwner
{
    virtual void Slot0();
    virtual void Slot1();
    virtual void Slot2();
    virtual void Slot3();
    virtual void Slot4();
    virtual void Slot5();
    virtual void Slot6();
    virtual void Detach();              // slot 7
    char pad04[0x1C - 0x04];
    char address[16];                   // +0x1C "a.b.c.d"
};

// Transport link: the peer table at +0 followed by the owner and its state. Sits at +0x4E0 of the
// session (this = ECX/ESI). Field names are placeholders.
struct SPeerLink
{
    SPeerTable   table;                 // +0x000
    char         pad480[0x524 - 0x480];
    SPeerOwner  *m_owner;               // +0x524
    int          m_arg;                 // +0x528
    char         pad52c[0x55C - 0x52C];
    char         m_addrText[16];        // +0x55C
    unsigned     m_ip;                  // +0x56C
    char         pad570[4];
    int          m_574;                 // +0x574
    char         pad578[0x580 - 0x578];
    float        m_580;                 // +0x580 (-1 after Close)
    int          m_584;                 // +0x584
    int          m_588;                 // +0x588
    int          m_58C;                 // +0x58C
    char         pad590[0xAA4 - 0x590];
    int          m_AA4;                 // +0xAA4
    char         padAA8[0xAC2 - 0xAA8];
    char         m_AC2;                 // +0xAC2

    bool Attach(SPeerOwner *owner, int arg, int unused);    // 0x1B6A20 (this=ECX, owner=EAX, ret 8)
    void Init();                        // 0x1B6900 (p110; this=ESI): the constructor-style reset of the whole link
    bool Close();                       // 0x1B6A90 (this=ESI)
    bool Open(SPeerOwner *owner, int arg);                  // 0x1B6CD0 (this=ESI, owner=EAX, ret 4)
};

// 0x1B6B40 (cdecl; reached through a pointer): msg->id names the slot; set = mark it, else 7 -> 6.
struct SPeerMsgAck { int m_00, m_04; int id; };
void PeerMsgSetFlag(bool set, const SPeerMsgAck *msg, SPeerTable *table);
void __stdcall NetPeerAssign(SPeerTable *table, int id);                    // 0x1B6BF0 (id=EAX, table on the stack, ret 4; not decompiled)
void SetPeerValue(SPeerTable *table, int id, int value);                    // 0x1B7420 (table=EDX, value=ESI, id=EDI)
void OnPeerMsg(const SPeerMsg *msg, int unused, SPeerTable *table);         // 0x1B6B00 (cdecl; reached through a pointer)

#endif

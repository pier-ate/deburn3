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

void SetPeerValue(SPeerTable *table, int id, int value);                    // 0x1B7420 (table=EDX, value=ESI, id=EDI)
void OnPeerMsg(const SPeerMsg *msg, int unused, SPeerTable *table);         // 0x1B6B00 (cdecl; reached through a pointer)

#endif

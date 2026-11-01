// Network clock synchronisation and the per-player message pair table, src/cg1/online/
// online_002.cpp (config/tu_split.csv tu 533, 0x1B8960-0x1B8DE0).
#ifndef CG1_NETCLOCK_H
#define CG1_NETCLOCK_H

#include "net/netsession_min.h"

// A timed message: the 16-byte header plus two times (0x20 bytes).
struct SNetTimeMsg
{
    CNetMsgHeader m_hdr;
    float         m_time;           // +0x10 sender's clock when sent
    float         m_remoteTime;     // +0x14 the other side's clock (replies)
    char          m_pad18[8];

    void Reset()
    {
        m_hdr.Reset();
        m_time = 0.0f;
        m_remoteTime = 0.0f;
    }
};

// One player's request/reply pair (0x50 bytes), registered with the player as message slot 1.
struct SNetMsgPair
{
    SNetTimeMsg m_out;              // +0x00
    SNetTimeMsg m_in;               // +0x20
    CNetSession *m_session;         // +0x40
    char        m_pad44[0x0C];

    void Func_1B88F0();                 // 0x1B88F0 (this=EAX; online_001, p83): drops the host-id player's slot-1 message

    void Init(CNetSession *session)
    {
        m_session = session;
        m_out.Reset();
        m_in.Reset();
    }
};

class CNetMsgPairTable                  // net session +0x30D90
{
public:
    void Init(SNetMsgPair *pairs, CNetSession *session, int count);    // 0x1B8AB0 (this=ESI, pairs=ECX, session=EDI; ret 4)
    void RegisterAll();                                                 // 0x1B8CE0 (this=EBX)
    void UnregisterAll();                                               // 0x1B8D70 (this on the stack, ret 4)
    // 0x1B8DE0 (this=EDI, enable=BL, remoteTime=XMM0, stamp on the stack; ret 4; r3_cg1: added, placeholder name)
    void Reply(bool enable, float remoteTime, int stamp);  // stamp is stored to the 16-bit header field (esc289: int)

    SNetMsgPair *m_pairs;
    CNetSession *m_session;
};

// Ping-based clock sync (session +0x2D10 area; caller 0x2A20D): request at +0, reply at +0x20.
class CNetClockSync
{
public:
    void Update(float *clock, unsigned short now);      // 0x1B8960 (this=EAX, clock=EDI, now on the stack; ret 4)
    void Func_1B8820();                                 // 0x1B8820 (this=EDI; p99_cg1): restart the sync, registers the request/reply pair as slot 1 of the host's player

    SNetTimeMsg   m_request;            // +0x00
    SNetTimeMsg   m_reply;              // +0x20
    char          m_pad40[0x10];
    float         m_roundTrip[4];       // +0x50
    float         m_offset[4];          // +0x60
    int           m_replies;            // +0x70
    unsigned char m_numRoundTrips;      // +0x74
    unsigned char m_numOffsets;         // +0x75
    unsigned short m_lastStamp;         // +0x76 0xFFFF before the first request
    unsigned char m_roundTripIndex;     // +0x78
    unsigned char m_offsetIndex;        // +0x79
};

// online_001: CNetPlayer's message-slot table (MERGE ITEM: members of net's CNetPlayer; declared
// here as __stdcall free functions because net/netsession_min.h isn't this agent's to edit).
void __stdcall NetPlayerAddSlot(CNetPlayer *player, int id, CNetMsgHeader *in, CNetMsgHeader *out,
                                int size, int a, int b, int c);    // 0x1B7160 (player=EAX, in=ECX, out=EDX; ret 0x14)
void NetPlayerRemoveSlot(CNetPlayer *player, int id);              // 0x1B7240 (player=EAX, id=ECX)
// 0x1B6D40 (index=EAX, session=EDX, id on the stack, ret 4; online_001, p83)
bool __stdcall NetPeerStampStale(int index, CNetSession *session, int id);

#endif

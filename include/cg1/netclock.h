// Network clock synchronisation and the per-player message pair table, src/cg1/online/
// netclock.cpp.
#ifndef CG1_NETCLOCK_H
#define CG1_NETCLOCK_H

#include "net/netsession_min.h"

// A timed message: the 16-byte header plus two times (0x20 bytes).
struct SNetTimeMsg
{
    CNetMsgHeader m_hdr;
    float         m_time;           // +0x10 the asking console's clock when it asked; the reply gives it back
    float         m_remoteTime;     // +0x14 the answering console's clock (replies)
    char          m_pad18[8];

    void Reset()
    {
        m_hdr.Reset();
        m_time = 0.0f;
        m_remoteTime = 0.0f;
    }
};

// One player's request/reply pair (0x50 bytes), registered with the player as message type 1.
struct SNetMsgPair
{
    SNetTimeMsg m_out;              // +0x00
    SNetTimeMsg m_in;               // +0x20
    CNetSession *m_session;         // +0x40
    char        m_pad44[0x0C];

    void Unregister();                 // 0x1B88F0 (this=EAX): drops the host's clock message (type 1), unless we are the host

    void Init(CNetSession *session)
    {
        m_session = session;
        m_out.Reset();
        m_in.Reset();
    }
};

class CNetMsgPairTable                  // the pairs of all players, net session +0x30D90
{
public:
    void Init(SNetMsgPair *pairs, CNetSession *session, int count);    // 0x1B8AB0 (this=ESI, pairs=ECX, session=EDI; ret 4)
    void RegisterAll();                                                 // 0x1B8CE0 (this=EBX)
    void UnregisterAll();                                               // 0x1B8D70 (this on the stack, ret 4)
    // 0x1B8DE0 (this=EDI, enable=BL, remoteTime=XMM0, stamp on the stack; ret 4)
    void Reply(bool enable, float remoteTime, int stamp);  // stamp goes into the 16-bit header field, but must stay an int here

    SNetMsgPair *m_pairs;
    CNetSession *m_session;
};

// Ping-based clock sync (session +0x30D10; caller 0x2A20D): request at +0, reply at +0x20.
class CNetClockSync
{
public:
    void Update(float *clock, unsigned short now);      // 0x1B8960 (this=EAX, clock=EDI, now on the stack; ret 4)
    void Start();                                 // 0x1B8820 (this=EDI): restart the sync, registers the request/reply pair with the host's player as NETMSGTYPE_CLOCK

    SNetTimeMsg   m_request;            // +0x00
    SNetTimeMsg   m_reply;              // +0x20
    CNetSession  *m_session;            // +0x40
    char          m_pad44[0x0C];
    float         m_roundTrip[4];       // +0x50
    float         m_offset[4];          // +0x60
    int           m_replies;            // +0x70
    unsigned char m_numRoundTrips;      // +0x74
    unsigned char m_numOffsets;         // +0x75
    unsigned short m_lastStamp;         // +0x76 0xFFFF before the first request
    unsigned char m_roundTripIndex;     // +0x78
    unsigned char m_offsetIndex;        // +0x79
};

// The message slots of a CNetPlayer (net/netsession_min.h); in the game probably members of that class.
void __stdcall RegisterMessageType(CNetPlayer *player, int id, CNetMsgHeader *send, CNetMsgHeader *receive,
                                int size, int handler, int ackHandler, int arg);    // 0x1B7160 (player=EAX, send=ECX, receive=EDX; ret 0x14)
void UnRegisterMessageType(CNetPlayer *player, int type);            // 0x1B7240 (player=EAX, type=ECX)
// 0x1B6D40 (index=EAX, session=EDX, id on the stack, ret 4)
bool __stdcall NetPeerStampStale(int index, CNetSession *session, int id);

#endif

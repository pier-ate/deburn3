// Minimal view of the online session object (g_netSession, 0x00572980), for the small session
// helper files. The full class belongs to src/net/netsession.cpp; field names here are
// provisional and only cover what the helpers touch.
#ifndef NET_NETSESSION_MIN_H
#define NET_NETSESSION_MIN_H

#include "net/netmsg.h"
#include "cg1/lobbyclient.h"

enum
{
    NET_MAX_PLAYERS = 8,
};

// The EA lobby client embedded in the session at +0x937C is include/cg1/lobbyclient.h.

// Transport object referenced from the session at +0x7C. Only slot 13 is known.
class CNetTransport
{
public:
    virtual void Vfn00(); virtual void Vfn01(); virtual void Vfn02(); virtual void Vfn03();
    virtual void Vfn04(); virtual void Vfn05(); virtual void Vfn06(); virtual void Vfn07();
    virtual void Vfn08(); virtual void Vfn09(); virtual void Vfn10(); virtual void Vfn11();
    virtual void Vfn12();
    virtual void Reset();               // slot 13 (+0x34)
};

// Entry of a player's message tables (0x18 bytes; cg1/peerjoin.h's SJoinMsgSlot is the same).
struct SNetMsgSlot
{
    int            state;       // +0x00 (2: in use)
    int            m_04;
    CNetMsgHeader *msg;         // +0x08
    int            pad[3];
};

enum
{
    NET_PLAYER_MSG_SLOTS = 24,
};

// Network player record (0x4DB0 bytes; eight live in the session at +0x9A60). Provisional: the
// out-table at +0x26C is only known to hold up to m_numMsgSlots entries.
struct CNetPlayer
{
    void        *vtable;                        // +0x00 0x003AC6E8
    int          pad4;
    int          id;                            // +0x08
    char         pad0c[0x2c - 0x0c];
    SNetMsgSlot  m_inSlots[NET_PLAYER_MSG_SLOTS];   // +0x02C (was +0x34, 8 bytes off: wave2-cg1-a)
    SNetMsgSlot  m_outSlots[23];                // +0x26C
    char         pad494[0x4ac - 0x494];
    int          m_numMsgSlots;                 // +0x4AC
    char         pad4b0[0x6f0 - 0x4b0];
    struct CNetRaceState *m_race;               // +0x6F0
    char         pad6f4[0x4d8c - 0x6f4];
    bool         m_dropped;                     // +0x4D8C

    void ResetMessages();
};

enum
{
    NET_SESSION_MSGS = 20,
};

struct CNetSession
{
    int            pad0;
    bool           m_active;                    // +0x04
    char           pad5[3];
    CNetPlayer    *m_players[NET_MAX_PLAYERS];  // +0x08
    int            m_numPlayers;                // +0x28
    char           pad2c[0x78 - 0x2c];
    int            m_localPlayerId;             // +0x78
    CNetTransport *m_transport;                 // +0x7C
    int            m_hostPlayerId;              // +0x80
    char           pad84[0x3a0 - 0x84];
    CNetMsgHeader  m_sessionMsgs[NET_SESSION_MSGS];   // +0x3A0, header-only messages
    char           pad4e0[0x937c - 0x4e0];
    CLobbyClient m_lobby;                       // +0x937C (0x57BCFC)
    char         pad984c[0x30da0 - 0x937c - sizeof(CLobbyClient)];
    int          m_rankOrder[NET_MAX_PLAYERS];  // +0x30DA0 player ids, sorted; -1 = empty
    char         pad30dc0[0x30dd9 - 0x30dc0];
    bool         m_isHost;                      // +0x30DD9

    void ResetMessages();
    void SortPlayerIds();
};

extern CNetSession  g_netSession;               // 0x00572980

#endif

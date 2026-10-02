// Minimal view of the online session object (g_netSession, 0x00572980), for the small session
// helper files. The full class belongs to src/net/netsession.cpp; field names here are
// provisional and only cover what the helpers touch.
#ifndef NET_NETSESSION_MIN_H
#define NET_NETSESSION_MIN_H

#include "net/netmsg.h"

enum
{
    NET_MAX_PLAYERS = 8,
};

// EA lobby client embedded in the session at +0x937C (vtable 0x003AC6F8, 53 slots). Only the
// slots used by decompiled code are named; the rest keep their slot number.
class CLobbyClient
{
public:
    virtual void Vfn00(); virtual void Vfn01(); virtual void Vfn02(); virtual void Vfn03();
    virtual void Vfn04(); virtual void Vfn05(); virtual void Vfn06(); virtual void Vfn07();
    virtual void Vfn08(); virtual void Vfn09(); virtual void Vfn10(); virtual void Vfn11();
    virtual void Vfn12(); virtual void Vfn13(); virtual void Vfn14(); virtual void Vfn15();
    virtual void Vfn16(); virtual void Vfn17(); virtual void Vfn18(); virtual void Vfn19();
    virtual void Vfn20(); virtual void Vfn21(); virtual void Vfn22(); virtual void Vfn23();
    virtual void Vfn24(); virtual void Vfn25(); virtual void Vfn26(); virtual void Vfn27();
    virtual void Vfn28(); virtual void Vfn29();
    virtual int  GetHostPlayerId();     // slot 30 (+0x78), 0x001BBB70

    // 0x001BB6B0 (thiscall, ret 0x18): calls `cb` for each matching player (placeholder name and
    // argument meanings; the callback reads its sixth argument's bit 1).
    typedef bool (*PlayerCallback)(void *ctx, int a, int b, int c, int d, unsigned flags);
    void QueryPlayers(int a, int id, int b, int max, PlayerCallback cb, void *ctx);
};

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

// Entry of a player's message tables (0x18 bytes).
struct SNetMsgSlot
{
    CNetMsgHeader *msg;         // +0x00
    int            pad[5];
};

enum
{
    NET_PLAYER_MSG_SLOTS = 24,
};

// Network player record (0x4DB0 bytes; eight live in the session at +0x9A60). Provisional: the
// out-table at +0x274 is only known to hold up to m_numMsgSlots entries.
struct CNetPlayer
{
    void        *vtable;                        // +0x00 0x003AC6E8
    int          pad4;
    int          id;                            // +0x08
    char         pad0c[0x34 - 0x0c];
    SNetMsgSlot  m_inSlots[NET_PLAYER_MSG_SLOTS];   // +0x034
    SNetMsgSlot  m_outSlots[23];                // +0x274
    char         pad49c[0x4ac - 0x49c];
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
    CLobbyClient m_lobby;                       // +0x937C
    char         pad9380[0x30da0 - 0x9380];
    int          m_rankOrder[NET_MAX_PLAYERS];  // +0x30DA0 player ids, sorted; -1 = empty
    char         pad30dc0[0x30dd9 - 0x30dc0];
    bool         m_isHost;                      // +0x30DD9

    void ResetMessages();
    void SortPlayerIds();
};

extern CNetSession  g_netSession;               // 0x00572980

#endif

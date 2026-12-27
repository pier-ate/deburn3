// The handshake of joining an online game: a small state machine driven by lobby packets
// through the callback 0x1BEA60 (registered by the net session code at 0x100CD0), with a
// five-entry event queue for the front end.
//
// The session and player views below are minimal: the full classes are CNetSession/CNetPlayer
// (include/net/netsession_min.h); these only name what the join code touches, at the offsets it
// uses (the message slot's state word sits 8 bytes before its message pointer).
#ifndef CG1_PEERJOIN_H
#define CG1_PEERJOIN_H

enum { PEERJOIN_MAX_PLAYERS = 8, PEERJOIN_MAX_EVENTS = 5 };

// A message slot of a player.
struct SJoinMsgSlot
{
    int            m_state;             // +0x00 (2: in use)
    int            size;
    unsigned char *m_msg;               // +0x08 bit 0 of the first byte: send pending
    int            m_pad[3];
};

struct SJoinPlayerView
{
    char         m_pad00[8];
    int          m_id;                  // +0x08
    char         m_pad0c[0x2c - 0x0c];
    SJoinMsgSlot m_inSlots[24];         // +0x02C
    SJoinMsgSlot m_outSlots[23];        // +0x26C
    char         m_pad494[0x4ac - 0x494];
    int          m_numMsgSlots;         // +0x4AC
};

struct SJoinSessionView
{
    char             m_pad00[8];
    SJoinPlayerView *m_players[PEERJOIN_MAX_PLAYERS];  // +0x08
    int              m_numPlayers;      // +0x28
    char             m_pad2c[0x78 - 0x2c];
    int              m_localPlayerId;   // +0x78
};

// A lobby packet as the callback receives it.
struct SJoinPacket
{
    unsigned char  m_flags;             // +0x00 bit 0: unhandled
    char           m_pad01[3];
    int            m_from;              // +0x04
    char           m_pad08[4];
    unsigned short m_value;             // +0x0C
    char           m_pad0e[2];
    int            m_type;              // +0x10 EJoinPacket
    unsigned short m_port;              // +0x14
};

enum EJoinPacket
{
    JOINPKT_REQUEST = 1,
    JOINPKT_ACCEPT  = 2,
    JOINPKT_ACK     = 3,
    JOINPKT_REFUSE  = 4,
    JOINPKT_LEAVE   = 5,
    JOINPKT_RESTART = 6,
};

enum EJoinState
{
    JOINSTATE_IDLE,
    JOINSTATE_HOSTING,
    JOINSTATE_STARTING,
    JOINSTATE_JOINING,
    JOINSTATE_RESTARTING,
};

// The state machine.
class CPeerJoin
{
public:
    void OnPacket(int from, unsigned short port, unsigned short value, int type);  // 0x1BED00
    void OnIdle(int type, int from, unsigned short port);                          // 0x1BEA90
    void OnHosting(int type, int from, unsigned short port);                       // 0x1BEAE0
    void OnJoining(int type, int from, unsigned short port);                       // 0x1BEC20
    void OnRestarting(int type, int from, unsigned short port);                    // 0x1BEC90
    void Restart(int host, unsigned short port);                                   // 0x1BED80 (this=ESI)
    void QueueEvent(int type, int arg);                                            // 0x1BEDF0 (this=EBX)

    char              m_pad0000[8];
    int               m_state;          // +0x0008 EJoinState
    char              m_pad000c[0x81c - 0xc];
    int               m_81c;            // +0x081C
    int               m_820;            // +0x0820
    int               m_port;           // +0x0824 0xFFFF: none
    bool              m_started;        // +0x0828
    bool              m_829;            // +0x0829
    char              m_pad082a[0x811c - 0x82a];
    int               m_811c;           // +0x811C
    int               m_8120;           // +0x8120
    char              m_pad8124[4];
    int               m_8128[15];       // +0x8128
    int               m_8164;           // +0x8164
    char              m_pad8168[2];
    bool              m_816a;           // +0x816A
    char              m_pad816b[0x8178 - 0x816b];
    float             m_restartValue;   // +0x8178
    float             m_817c;           // +0x817C
    char              m_pad8180[4];
    float             m_stateTime;      // +0x8184
    int               m_host;           // +0x8188 -1: none
    int               m_acked[PEERJOIN_MAX_PLAYERS];  // +0x818C
    int               m_numAcked;       // +0x81AC
    char              m_pad81b0[0x81d4 - 0x81b0];
    int               m_target;         // +0x81D4
    SJoinSessionView *m_session;        // +0x81D8
    int               m_events[PEERJOIN_MAX_EVENTS];     // +0x81DC 0: empty
    int               m_eventArgs[PEERJOIN_MAX_EVENTS];  // +0x81F0
    bool              m_clearPending;   // +0x8204
};

// Lobby packet callback (0x1BEA60), address registered by 0x100CD0.
void JoinPacketCallback(SJoinPacket *packet, int unused, CPeerJoin *join);
// Clears the send-pending flag of every player's first live in/out message (0x1BE9B0).
void __stdcall ClearPendingSends(CPeerJoin *join);

// The buddy client at 0x57C1CC, seen from this file (cg1/buddyclient.h has the full class), over EA's BuddyApi.
struct BuddyApiRefT;
struct BuddyT;
extern "C" {
BuddyT     *BuddyApiFind(BuddyApiRefT *ref, const char *name);   // 0x211580
const char *BuddyGetPresence(BuddyT *buddy);                     // 0x211380
int         BuddyRosterIsJoinable(BuddyT *buddy);                      // 0x2113D0
}

enum { BUDDY_ERR_NOT_FOUND = 5 };

class CBuddyList
{
public:
    int GetPresence(const char *name, const char **presence);   // 0x1BE940 (this=ECX, name=EAX)
    int IsJoinable(const char *name, bool *joinable);           // 0x1BE970

    char          m_pad000[0x118];
    BuddyApiRefT *m_buddyApi;           // +0x118
};

#endif

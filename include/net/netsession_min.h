// The online session (g_netSession, 0x00572980; src/net/netsession.cpp): the players in an online game, the messages between
// them, the connection to the lobby and the shared clock.
#ifndef NET_NETSESSION_MIN_H
#define NET_NETSESSION_MIN_H

#include "net/netmsg.h"
#include "cg1/lobbyclient.h"
#include "cg1/xnetlink.h"           // CNetTransport

enum
{
    NET_MAX_PLAYERS = 8,
};

// The EA lobby client embedded in the session at +0x937C is include/cg1/lobbyclient.h.

// The transport at the session's +0x7C is cg1/xnetlink.h's CNetTransport (CXNetLink).

// Entry of a player's message tables (0x18 bytes; cg1/peerjoin.h's SJoinMsgSlot is the same).
struct SNetMsgSlot
{
    int            state;       // +0x00 (2: in use)
    int            size;
    CNetMsgHeader *msg;         // +0x08
    int            pad[3];
};

enum
{
    NET_PLAYER_MSG_SLOTS = 24,
};

// A peer id list: a peer, its clock time and up to eight ids (0x28 bytes). Sits in message payloads
// at +0x10 and in CNetPlayer at +0xBE0 (HandleStartCountdown, 0xFDE90).
struct SPeerList
{
    int   id;                   // +0x00
    float time;                 // +0x04
    int   ids[8];               // +0x08, -1 = free
};

struct SCarPoseMsg;             // src/net/networkplayer.cpp: a car's pose as it is sent
struct SRingEntry;              // the same file: a received message that waits for its time

// A player in the online game (0x4DB0 bytes; eight live in the session at +0x9A60): the address, the messages to and from this
// player and their state.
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
    char         pad4b0[0x4f0 - 0x4b0];
    int          m_lookupState;                         // +0x4F0
    unsigned char m_gotHello;                   // +0x4F4 (set by the hello handler 0xFDB40)
    char         m_snapHeaderAcked;             // +0x4F5 the player confirmed our snapshot header
    unsigned short m_newestStamp;                       // +0x4F6 newest stamp seen (0xFFFF = none)
    unsigned char m_snapHeaderReceived;         // +0x4F8 the player's snapshot header has come
    char         pad4f9[3];
    int          m_snapshotOffset;                         // +0x4FC
    char         pad500[0x580 - 0x500];
    int          m_blockA[8];                   // +0x580 (received by the two-block message)
    int          m_blockB[8];                   // +0x5A0
    char         pad5c0[0x5d4 - 0x5c0];
    unsigned char m_inGame;                        // +0x5D4
    char         pad5d5[0x6ea - 0x5d5];
    short        m_sendInterval;                // +0x6EA ticks between two car messages
    char         pad6ec[0x6f0 - 0x6ec];
    struct CNetRaceState *m_race;               // +0x6F0
    char         pad6f4[0xb78 - 0x6f4];
    CNetMsgHeader m_resultMsg;                  // +0xB78 (type 0xC) 0x48 bytes
    char         m_resultMsgData[0x38];
    CNetMsgHeader m_helloMsg;                   // +0xBC0 (type 0xA)
    union
    {
        CNetMsgHeader m_startMsg;               // +0xBD0 (type 0xB) start of the countdown: the players and the time
        struct
        {
            unsigned char m_bd0;                // +0xBD0 flags: 1 = peer list valid, 2 = stale
            char     padbd1;
            unsigned char m_bd2, m_bd3;         // +0xBD2 (0xFDE90: set to 1 and 0xB)
            char     padbd4[0xbdc - 0xbd4];
            unsigned short m_startMsgClock;     // +0xBDC network clock when the list arrived
            char     padbde[0xbe0 - 0xbde];
        };
    };
    SPeerList    m_peers;                       // +0xBE0
    char         padc08[0xcd0 - 0xc08];
    CNetMsgHeader m_tickMsg;                    // +0xCD0 (type 0xF); payload int at +0xCE0
    int          m_tickValue;                   // +0xCE0
    CNetMsgHeader m_voteMsg;                    // +0xCE4 payload: a player id at +0xCF4
    int          m_voteId;                      // +0xCF4
    CNetMsgHeader m_orderMsg;                   // +0xCF8 (type 0x10) payload: the id list below at +0xD08
    int          m_orderFirst;                  // +0xD08
    int          m_orderIds[8];                 // +0xD0C
    CNetMsgHeader m_gridMsg;                    // +0xD2C; payload: 9 ints at +0xD3C
    int          m_gridFirst;                   // +0xD3C
    int          m_grid[8];                     // +0xD40
    char         padd60[0x1640 - 0xd60];
    CNetMsgHeader m_modeMsg;                    // +0x1640 (type 0x14) a value for the game mode
    int          m_modeMsgValue;                // +0x1650
    char         pad1654[0x4d7c - 0x1654];
    float        m_lastReceiveTime;             // +0x4D7C when the player was last heard
    char         pad4d80[0x4d8c - 0x4d80];
    bool         m_dropped;                     // +0x4D8C
    unsigned char m_eventFlagsA[6];             // +0x4D8D per racer slot: what that racer did to one of ours,
    unsigned char m_eventFlagsB[6];             // +0x4D93 and what one of ours did to that racer (score/scorenet.h)

    char *Name4B8() { return (char *)this + 0x4b8; }    // +0x4B8: the player's record key for the lobby
    void ResetEventFlags();                         // 0x1027C0 (this=ECX): clears the two 6-byte input tables at +0x4D8D/+0x4D93
    void ReceiveMessage(CNetMsgHeader *msg, int size);   // 0x1B7040 (this=EBX, msg=EAX, size on the stack, ret 4): routes an incoming message to its out slot
    void UnRegisterAllMessages();                         // 0x1B7380 (this=EDI)
    void ClearPendingMessages();                         // 0x1002F0 (this=ESI)
    void ResetMessages();
    bool PostTick();                            // 0x0FC300 (this=EAX): queue the clock tick message
    bool TakeGrid(int *first, int *grid);       // 0x0FC360 (this=EAX, grid=ECX, first=ESI)
    void SendMessages();                         // 0x1B6E10 (this=ESI)
    void UpdateSendMessageLength(int state, int value);     // 0x1B73F0 (this=ESI, state=EDI, value on the stack, ret 4): sets m_inSlots[i].m_04 of the slot in `state`
    void Reset(int owner);                      // 0x1B6DB0 (this=ESI, owner=EAX): clears the record, strncpy "0.0.0.0" into +0x14
    void ResetForGame();                         // 0x100440 (this=ESI): clears the record
    void Construct(int owner, int value);      // 0x0FFF00 (this=ECX, owner=EAX forwarded to Reset, value on the stack, ret 4): constructs a record in place
    bool IsOurTurnToSend(unsigned *out);            // 0x101FA0 (this=ESI, out on the stack, ret 4): next send stamp
    void SendCarPose();                         // 0x1020A0 (this on the stack, ret 4; C_vt_003AC6E8)
    void ApplyRaceCarData(const SCarPoseMsg *msg);  // 0x101120 (this=ESI, msg=EDI)
    void UpdateReceive();                         // 0x101C90 (this=EAX)
    void ApplyBufferedUpdate(SRingEntry *e);    // 0x101790 (e=EAX, this=ECX)
    void UpdatePing();                         // 0x100950 (this=ESI)
    void RegisterMessages();                    // 0x100CD0 (this=EAX): installs the message slots (join, peer list, hello, blocks, stamps...)
    void CheckForNewMessages(unsigned short id);                        // 0x100BB0 (id=EAX, this=ECX)
    void ApplyRaceCarDataForPrediction(struct CNetMsgHeader *m, unsigned short id);   // 0x1012B0 (this=ESI, m=EDI, id on the stack, ret 4)
    bool SendSnapshotStep(const struct CSnapshotBuffer *snap, const void *data);   // 0x1024C0 (snap=EAX, this=ESI, data on the stack, ret 4)
};

// A player's place in the lobby (0x50 bytes; eight at session+0x30800, count at +0x30A80).
struct SNetSlot
{
    int            id;              // +0x00 player id, -1 = free
    unsigned char  m_04;            // +0x04
    char           pad05[0x14 - 0x05];
    unsigned char  m_14, m_15, m_16, m_17;      // +0x14
    int            finishReason;            // +0x18
    float          time;            // +0x1C
    float          bestLapTime;            // +0x20
    int            takedowns;            // +0x24
    char           pad28[0x2C - 0x28];
    int            crashDamage;            // +0x2C
    int            m_30;            // +0x30
    int            crashMultiplier;            // +0x34
    int            cashBonus;            // +0x38
    unsigned char  crashPickups, scoreStolen;      // +0x3C
    char           pad3E[2];
    int            crashTotal;            // +0x40
    int            scoreChange;            // +0x44
    int            m_48;            // +0x48
    unsigned char  hasResult, resultShown;      // +0x4C
    char           pad4E[2];
};

enum
{
    NET_SESSION_MSGS = 20,
};

// The session; there is one.
struct CNetSession
{
    int            m_state0;                    // +0x00 (0x17 = in a game)
    bool           m_active;                    // +0x04
    char           pad5[3];
    CNetPlayer    *m_players[NET_MAX_PLAYERS];  // +0x08
    int            m_numPlayers;                // +0x28
    char           pad2c[0x78 - 0x2c];
    int            m_localPlayerId;             // +0x78
    CNetTransport *m_transport;                 // +0x7C
    int            m_hostPlayerId;              // +0x80
    char           pad84[0x88 - 0x84];
    int            m_clockStart;                // +0x88 (low 16 bits of g_netClock when the game starts)
    char           pad8c[0x3a0 - 0x8c];
    CNetMsgHeader  m_sessionMsgs[NET_SESSION_MSGS];   // +0x3A0, header-only messages
    char           pad4e0[0x92a8 - 0x4e0];
    CXNetLink    m_link;                        // +0x92A8 the Xbox Live link (g_xnetLink)
    CLobbyClient m_lobby;                       // +0x937C (0x57BCFC)
    char         pad984c[0x9a50 - 0x937c - sizeof(CLobbyClient)];
    int          m_lobbyAddressParsed;                        // +0x9A50 (1 = address parsed)
    char         pad9a54[4];
    unsigned short m_9A58;                      // +0x9A58
    char         pad9a5a[0x30800 - 0x9a5a];
    SNetSlot     m_slots[NET_MAX_PLAYERS];      // +0x30800 (reset by 0x0FE520)
    int          m_numSlots;                    // +0x30A80
    int          m_phase;                       // +0x30A84 (0x17 = in a game)
    char         pad30a88[0x30d70 - 0x30a88];
    float        m_clockSamples[4];                    // +0x30D70 clock offset samples
    int          m_30D80;                       // +0x30D80
    char         pad30d84;
    unsigned char m_numClockSamples;                      // +0x30D85 number of samples in m_clockSamples
    char         pad30d86[0x30d98 - 0x30d86];
    float        m_sessionClock;                       // +0x30D98 (0xFDE90: compared with the peer list's time)
    char         pad30d9c[0x30da0 - 0x30d9c];
    int          m_rankOrder[NET_MAX_PLAYERS];  // +0x30DA0 player ids, sorted; -1 = empty
    char         pad30dc0[4];
    unsigned short m_keepAliveSentStamp;                     // +0x30DC4 stamp of the last tick message
    unsigned short m_hostHeardStamp;                     // +0x30DC6
    bool         m_restartHostTimeout;                       // +0x30DC8
    char         pad30dc9[0x30dd0 - 0x30dc9];
    unsigned     m_frameClockOffset;                       // +0x30DD0
    int          m_numFramesDropped;                       // +0x30DD4
    bool         m_countFramesDropped;                       // +0x30DD8
    bool         m_isHost;                      // +0x30DD9
    bool         m_onlineMenus;                       // +0x30DDA
    char         pad30ddb;
    int          m_numHello;                    // +0x30DDC players that sent their hello
    char         pad30de0[4];
    float        m_startTime;                       // +0x30DE4 time of the last accepted peer list (0xFDE90)
    int          m_startOwner;                       // +0x30DE8 id of that list's peer
    bool         m_startReceived;                       // +0x30DEC a peer list was accepted
    // The object has at least 0x30E28 bytes.
    char         pad30ded[0x30e02 - 0x30ded];
    bool         m_30E02;                       // +0x30E02 cleared at the start and end of a session
    bool         m_30E03;                       // +0x30E03 the same
    char         pad30e04[4];
    int          m_30E08;                       // +0x30E08
    int          m_30E0C;                       // +0x30E0C
    char         pad30e10[8];
    int          m_30E18;                       // +0x30E18 starts at 0x3C
    void        *m_probe;                       // +0x30E1C the block of the look-up that is running (Crt_2147A0), 0 = none
    int          m_probePlayerId;               // +0x30E20 the player it asks about, -1 = none
    float        m_probeTime;                   // +0x30E24 its time, for the limit of 15 seconds

    void ResetMessages();
    void SortPlayerIds();
    bool IsHostAvailable(bool b);                    // 0x0FCC90 (this=ECX, b=DL)
    void SendHostKeepAlive();                          // 0x0FCBF0 (this=EAX)
    void ResetNumFramesDropped();                          // 0x0FD400 (this=EDX)
    bool IsClockStable();                       // 0x0FE6F0 (this=EAX)
    SNetSlot *FindSlot(int id);                 // 0x0FE590 (this=ESI, id=EDI)
    void ResetSlots();                          // 0x0FE520 (this=EDI)
    void ParseLobbyAddress();                   // 0x0FD760 (this on the stack, ret 4)
    bool IsGameOwner();                         // 0x0FD660 (this=ESI)
    bool IsLastRanked();                        // 0x0FCD00 (this=ESI)
    void Destruct();                          // 0x0FCB30 (this on the stack, ret 4)
    void PostUpdate();                          // 0x0FC990 (this=ESI)
    void Construct();                          // 0x0FC420 (this=EAX; called by CB3Game::Init)
    void Update();                          // 0x0FC710 (this=ESI; called by CB3Game::UpdateCurrent)
    void ClearPendingMessages(bool full);                 // 0x0FE4D0 (this=EAX, bool on the stack, ret 4): drops every player
    void StartSendBurst();                          // 0x0FE5C0 (this=ECX): marks every player's byte +0x4D79 = 3
    void AddBufferedReliableMessage(int key, const unsigned char *data, int size);   // 0x1B80C0 (this=EAX, ret 0xC): queues a reliable message (data, size) under key in the first free outgoing entry unless an identical one is pending
    void ClearBufferedMessages();                         // 0x1B81B0 (this=ECX): resets the 32 outgoing message entries
    void AcceptMessage(CNetMsgHeader *msg, DWORD addr, DWORD port);   // 0x1B8270 (this=EBX, msg=ECX, ret 8): echoes a reliable message (type 2) into the first free session slot of 0..9 and sends it
    void ThrowAwayMessage(CNetMsgHeader *msg, DWORD addr, DWORD port);   // 0x1B8300 (this=EBX, msg=ECX, ret 8): same with type 4 and slots 10..19
    bool CheckForNack(CNetMsgHeader *msg);       // 0x1B85A0 (msg=EAX, this on the stack, ret 4)
    void FinalisePlayerList();                         // 0x1B86A0 (this=ESI): releases the pending peer connections
    void RegisterPlayer(int id, int a1, int a2, int a3);   // 0x1B7D80 (this=EAX, id=EBX, 3 stack args, ret 0xC): takes a pending/free player for `id`
    bool MessageIsDuplicate(CNetMsgHeader *msg);       // 0x1B8390 (this=EAX, msg=EDX): true if a reliable message was already received (duplicate filter)
    bool CheckForAck(CNetMsgHeader *msg);       // 0x1B84E0 (msg=ESI, this on the stack, ret 4): acknowledges a sent message
    void ClearSeenMessages();                         // 0x1B8750 (this=EAX)
    void SendMessages();                         // 0x1B7EB0 (this on the stack, ret 4)
    void ReceiveMessages();                         // 0x1B7EF0 (this on the stack, ret 4): drains the transport's receive queue (caller 0xFC8B1)
    // Called by the online front-end screens.
    void ClearAllPlayers();                         // 0x1B7CC0 (this=ESI): walks m_players
    void Release();                          // 0x0FC9F0 (this=EDI): frees +0x91B8/+0x30E1C, walks m_players
    void ResetNATStatusData();                          // 0x0FDAC0 (this=EDI): clears the players' flags, resets the 8 message slots
    void ConstructManager(const int *ids, int base, int total, int stride, int count);   // 0x1B7460 (this=EDI, count=EAX, ids=ECX, 3 stack args, ret 0xC): resets the session for `count` players and the 32 entries, then 0x4E0 link Init
    void DestructManager();                         // 0x1B79C0 (this=EAX): clears the player tables, state 0x19
    int  FindFreeSlot();                        // 0x1B7E40 (this=ECX): first empty m_players slot, -1 if none
    bool IsOnlineFlag5() const { return pad5[0] != 0; }   // byte +0x05
    void SetGameID(int id);                   // 0x1B7AB0 (this=ECX, id on the stack, ret 4)
    void UpdateHostKeepAlive(bool b);                    // 0x0FCE80 (this and flag on the stack, ret 8)
    void SetNewHost(int id);                    // 0x0FCD60 (this=ESI, id=EAX)
    int  GetHostId();                           // 0x029B20 (this=EAX): the host's player id
    bool PrepareSyncTime();                          // 0x0FCB90 (this=EAX; returns true): per-state session upkeep before leaving the race
    void ResetNetworkTime();                          // 0x0FE410 (this=EAX): clears the clock/lobby state
    int  FindPlayerSlot(int id);                // 0x1B8650 (this=ECX, id=EDI): slot of a player id (the local id finds a free slot), -1 if none
    bool Prepare(int a);                     // 0x0FC5D0 (this=EAX, a on the stack, ret 4)
    // 0x1B7A40 (this=EAX, ecx=a, link in EDI, two stack arguments, ret 8): starts the
    // session on the Xbox Live link (session+0x92A8, 0x57BC28).
    bool PrepareManager(class CXNetLink *link, int a, int b, float time);
    int  ErrorTextId(int code);                 // 0x0FE7D0 (code=EAX, this on the stack, ret 4): text id for a lobby error
    void RebuildPlayerList();                          // 0x0FD6B0 (this=EAX)
    CNetSession();                              // 0x0FC3D0 (this=EBX): constructs the link's, the lobby's and the players' (vtables of the link, lobby and 8 player records)
    CNetPlayer *FindPlayer(int id);             // 0x1B7E70 (this=EDI, id=EBX): the player with `id` (null for the local id)
    void SendExplodedTraffic(unsigned char b);          // 0x10C5B0 (this=EDI, b=DL): sets +0x4DA0 = 5 and +0x4D9C = b on every player
};

// 0x0045B9C0 g_pal50Hz is declared in input/options.h.
// Session events go to the front-end menu flow's current state: the game reads g_menuFlow.m_current
// (0x00567174) and g_menuFlow.m_context (0x00567178) and calls the state's OnMessage(kind, context, code,
// value).
#include "frontend/menuflow.h"

extern CNetSession  g_netSession;               // 0x00572980

#endif

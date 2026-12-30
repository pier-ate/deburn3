// The online session (g_netSession, 0x00572980; src/net/netsession.cpp): the players in an online game, the messages between
// them, the connection to the lobby and the shared clock.
#ifndef NET_NETSESSION_H
#define NET_NETSESSION_H

#include <stddef.h>
#include "net/netmsg.h"
#include "core/loadsteps.h"
#include "cg1/lobbyclient.h"
#include "cg1/xnetlink.h"           // CNetTransport
#include "cg1/netpeers.h"           // CNATDataManager

enum
{
    NET_MAX_PLAYERS = 8,
};

// The EA lobby client embedded in the session at +0x937C is include/cg1/lobbyclient.h.

// The transport at the session's +0x7C is cg1/xnetlink.h's CNetTransport (CXNetLink).

// Entry of a player's message tables (0x18 bytes).
struct SNetMsgSlot
{
    int            type;       // +0x00 the message type, -1 = free
    int            size;
    CNetMsgHeader *msg;         // +0x08
    // Of the messages that arrive only (m_receiveSlots); functions and argument as RegisterMessageType got them.
    int            handler;     // +0x0C called with a reliable message
    int            ackHandler;  // +0x10 called when the other console took or refused ours
    int            arg;         // +0x14 the last argument of both
};

// A reliable message that is sent again until the other console confirms it (0x14 bytes).
struct SNetOutEntry
{
    int            playerId;    // +0x00 who gets it, -1 = none
    int            size;        // +0x04
    int            sentStamp;   // +0x08 the network clock when it was sent last, -1 = not yet
    CNetMsgHeader *msg;         // +0x0C buffer slot of this entry
    bool           done;        // +0x10 nothing to send again
    char           pad11[3];

    void Reset(CNetMsgHeader *m)
    {
        playerId = -1;
        size = 0;
        sentStamp = -1;
        msg = m;
        done = true;
    }
};

// A reliable message that has come: keeps a second copy from being handled (12 bytes).
struct SNetSeen
{
    int senderId;
    int stamp;
    int type;
};

enum
{
    NET_PLAYER_MSG_SLOTS = 24,
};

// What the message that starts an event carries (type 0xB, 0x28 bytes): who started it, the time of the session's clock at
// which it begins, and up to eight players who have been told. Also in CNetPlayer at +0xBE0 (HandleStartCountdown, 0xFDE90).
struct SStartCountdown
{
    int   id;                   // +0x00
    float time;                 // +0x04
    int   ids[8];               // +0x08, -1 = free
};

// A message that carries one time (0x14 bytes).
struct SNetTimeStampMsg : CNetMsgHeader
{
    float time;                 // +0x10
};

// What the lobby knows about a player (0x38 bytes). The local player's is in the session, the others' in their CNetPlayer.
struct SLobbyPlayerInfo
{
    char name[16];              // +0x00
    char address[16];           // +0x10
    int  vehicleIdLow;          // +0x20 the vehicle (a CgsID)
    int  vehicleIdHigh;
    int  carColour;             // +0x28 the top byte of the lobby's flags for the player: the colour of his car
    int  id;                    // +0x2C player id, -1 = none
    unsigned char voiceState;        // +0x30 the player's voice state, as sent for the lobby screen (CNetMsgVoiceState)
    bool inLobby;                 // +0x31 bit 0 of the flags: the player is on the lobby screen
    bool onRedTeam;                 // +0x32 bit 1 of the flags: the player is on the red team (CPlayerKey::m_onRedTeam)
    char pad33[5];
};

struct SCarPoseMsg;             // src/net/networkplayer.cpp: a car's pose as it is sent
struct SReceivedCarMessage;              // the same file: a received message that waits for its time

enum ENatState                      // how far this console has come with reaching the console of another player
{
    NATSTATE_NEW        = 0,
    NATSTATE_LOOKING_UP = 1,        // asking for its address
    NATSTATE_FOUND      = 2,        // the address is known, the first message (NETMSGTYPE_CONNECT) is on its way
    NATSTATE_CONNECTED  = 3,        // its receipt has come
    NATSTATE_FAILED     = 4,
    NATSTATE_NO_PLAYER  = 5         // an unused entry of the tables that the consoles send each other
};
enum ESnapSendState                 // sending the replay of the winner to one player, one step per call (SendSnapshotStep)
{
    SNAPSEND_HEADER      = 0,
    SNAPSEND_WAIT_HEADER = 1,       // until the player has confirmed it
    SNAPSEND_BLOCK       = 2,
    SNAPSEND_WAIT_BLOCK  = 3,
    SNAPSEND_DONE        = 4
};
enum ENetPrepareStep                // CNetSession::m_prepareStep and m_managerStep between LOADSTEP_BEGIN and LOADSTEP_READY (core/loadsteps.h)
{
    NETPREP_WAIT_LINK  = 2,         // m_prepareStep: until the connection to the internet is up
    NETPREP_NO_LINK    = 3,         // m_prepareStep: it failed, or is not wanted
    NETPREP_RESET      = 4,         // m_prepareStep
    NETPREP_PEER_TABLE = 2          // m_managerStep
};

// A player in the online game (0x4DB0 bytes; eight of them lie in the session at +0x9A60): the address, the messages to and from
// this player and their state. The player at this console has none: his place in CNetSession::m_players is a null pointer, and what
// the lobby knows of him is CNetSession::m_localPlayer.
struct CNetPlayer
{
    void        *vtable;                        // +0x00 0x003AC6E8
    CNetTransport *m_transport;                 // +0x04 the session's
    int          id;                          // +0x08
    struct CNetSession *m_session;              // +0x0C the session this player belongs to
    int          m_clock;                       // +0x10 the network clock at the last update
    char         m_addressText[16];             // +0x14 "a.b.c.d"
    int          m_address;                     // +0x24 the same as a number, -1 = none
    int          m_port;                        // +0x28
    SNetMsgSlot  m_sendSlots[NET_PLAYER_MSG_SLOTS];   // +0x02C
    SNetMsgSlot  m_receiveSlots[23];                // +0x26C
    char         pad494[0x4ac - 0x494];
    int          m_numMsgSlots;                 // +0x4AC
    bool         m_live;                        // +0x4B0 the other console answered; its delay is measured from now on
    char         pad4b1[7];
    SLobbyPlayerInfo m_lobbyInfo;                  // +0x4B8 what the lobby says about the player
    int          m_natState;                    // +0x4F0 ENatState
    unsigned char m_gotHello;                   // +0x4F4 (set by the hello handler 0xFDB40)
    char         m_snapHeaderAcked;             // +0x4F5 the player confirmed our snapshot header
    unsigned short m_snapAckedStamp;               // +0x4F6 stamp of the last snapshot block the player confirmed, 0xFFFF = none
    unsigned char m_snapHeaderReceived;         // +0x4F8 the player's snapshot header has come
    char         pad4f9[3];
    int          m_snapshotOffset;              // +0x4FC where the last block of the player's snapshot went, -1 = none has come
    int          m_peerIds[8];                  // +0x500 how this console reaches the players: ids (-1 = none)
    int          m_peerStates[8];               // +0x520 and states (ENatState)
    int          m_sentPeerIds[8];              // +0x540 the two tables as last sent
    int          m_sentPeerStates[8];           // +0x560
    int          m_receivedPeerIds[8];          // +0x580 the player's own two tables, by message type 9
    int          m_receivedPeerStates[8];                   // +0x5A0
    CNetMsgHeader m_connectMsg;                 // +0x5C0 (type 6)
    float        m_connectTime;                 // +0x5D0 when it was posted; it stands behind the message, which is sent without it
    unsigned char m_inGame;                     // +0x5D4 the online event runs: cars are sent and received (set and cleared in onlinestage.cpp)
    char         m_loading;                     // +0x5D5 set while the world is loaded: nothing is sent or applied
    char         pad5d6[2];
    float        m_ping;                        // +0x5D8 round trip in milliseconds
    int          m_appliedStamp;                // +0x5DC stamp of the last car message applied, -1 = none
    int          m_meanDelay;                   // +0x5E0 mean of m_delays, in ticks
    int          m_delayIndex;                  // +0x5E4 next entry of m_delays
    int          m_delays[64];                  // +0x5E8 how late the last car messages were
    unsigned short m_trafficSentStamp;          // +0x6E8 clock when crashed traffic was last sent, 0xFFFF = never
    short        m_sendInterval;                // +0x6EA ticks between two car messages
    int          m_lastSendStamp;               // +0x6EC of the last car message sent, -1 = none
    struct CNetRaceState *m_race;               // +0x6F0
    struct CCarEntity *m_car;                   // +0x6F4 the player's car, 0 = none
    CNetMsgHeader m_carMsg;                     // +0x6F8 (type 8) our car, 0x240 bytes
    char         m_carMsgData[0x230];
    CNetMsgHeader m_carMsgIn;                   // +0x938 (type 8) the player's car as received, 0x240 bytes
    char         m_carMsgInData[0x230];
    CNetMsgHeader m_resultMsg;                  // +0xB78 (type 0xC) 0x48 bytes
    char         m_resultMsgData[0x38];
    CNetMsgHeader m_helloMsg;                   // +0xBC0 (type 0xA) our greeting to the host: ready for the event
    CNetMsgHeader m_startMsg;                   // +0xBD0 (type 0xB) when the event begins
    SStartCountdown    m_startData;                 // +0xBE0 its payload (not m_peerIds, the consoles that can be reached)
    SNetTimeStampMsg m_pingMsg;                 // +0xC08 (type 0xD) our time
    SNetTimeStampMsg m_pingMsgIn;               // +0xC1C the player's time
    SNetTimeStampMsg m_pongMsg;                 // +0xC30 (type 0xE) the player's time sent back
    SNetTimeStampMsg m_pongMsgIn;               // +0xC44 our time come back
    CNetMsgHeader m_voiceStateMsg;                      // +0xC58 (type 0x11)
    char         m_voiceStateMsgData[4];
    CNetMsgHeader m_voiceStateMsgIn;                    // +0xC6C
    char         m_voiceStateMsgInData[4];
    CNetMsgHeader m_peersMsg;                   // +0xC80 (type 9) m_peerIds and m_peerStates
    char         m_peersMsgData[0x40];
    CNetMsgHeader m_keepAliveMsg;               // +0xCD0 (type 0xF) the host is still there
    int          m_keepAliveHostId;             // +0xCE0 its payload: the host's player id
    CNetMsgHeader m_keepAliveMsgIn;             // +0xCE4 the same as received
    int          m_keepAliveInHostId;           // +0xCF4
    CNetMsgHeader m_newHostMsg;                 // +0xCF8 (type 0x10) names a new host
    int          m_newHostId;                   // +0xD08 its payload: the new host's player id
    int          m_newHostToldIds[8];           // +0xD0C and the players that have been told, -1 = free
    CNetMsgHeader m_newHostMsgIn;               // +0xD2C the same as received
    int          m_newHostInId;                 // +0xD3C
    int          m_newHostInToldIds[8];         // +0xD40
    CNetMsgHeader m_snapHeaderMsg;              // +0xD60 (type 0x12) the snapshot's header, 0x70 bytes
    char         m_snapHeaderMsgData[0x60];
    CNetMsgHeader m_snapHeaderMsgIn;            // +0xDD0
    char         m_snapHeaderMsgInData[0x60];
    CNetMsgHeader m_snapChunkMsg;               // +0xE40 (type 0x13) 1000 bytes of the snapshot, 0x400 bytes
    char         m_snapChunkMsgData[0x3f0];
    CNetMsgHeader m_snapChunkMsgIn;             // +0x1240
    char         m_snapChunkMsgInData[0x3f0];
    CNetMsgHeader m_modeMsg;                    // +0x1640 (type 0x14) a value for the game mode
    int          m_modeMsgValue;                // +0x1650
    int          m_headset;                     // +0x1654 the CNetworkHeadset the talk control messages are for (session +0xFAC)
    char         pad1658[8];
    CNetMsgHeader m_voiceMsg;                // +0x1660 (type 2) 0x70 bytes
    char         m_voiceMsgData[0x60];
    CNetMsgHeader m_voiceMsgIn;              // +0x16D0
    char         m_voiceMsgInData[0x60];
    CNetMsgHeader m_talkControlMsg;                    // +0x1740 (type 3) 0x20 bytes
    char         m_talkControlMsgData[0x10];
    int          m_snapSendState;               // +0x1760 ESnapSendState
    int          m_snapSendChunk;               // +0x1764 chunk that is being sent
    unsigned short m_snapSendClock;             // +0x1768 clock when it was sent
    char         pad176a[2];
    char         m_carMsgQueue[16][0x240];      // +0x176C car messages that wait for their time (SReceivedCarMessage)
    int          m_numQueued;                   // +0x3B6C
    char         m_trafficPoses[24][0xc0];      // +0x3B70 the crashed traffic cars the player moves (STrafficPose)
    int          m_numTrafficPoses;             // +0x4D70
    int          m_poseStepsLeft;               // +0x4D74 ticks in which the cars go over to their new poses
    unsigned char m_posesReceived;              // +0x4D78 the last car message had traffic cars
    char         m_sendBurst;                   // +0x4D79 car messages to send at once, whoever's turn it is
    char         pad4d7a[2];
    float        m_lastReceiveTime;             // +0x4D7C when the player was last heard
    int          m_savedDriveStage;             // +0x4D80 the racer's driveStage before the connection was lost
    unsigned short m_lastReceiveStamp;          // +0x4D84 the network clock then, 0xFFFF = never
    char         pad4d86[2];
    int          m_lostTicks;                   // +0x4D88 ticks since the connection was lost, 0..60
    bool         m_dropped;                     // +0x4D8C nothing heard of him: set at the start of a game, then after 180 ticks (UpdateReceive)
    unsigned char m_eventFlagsA[6];             // +0x4D8D per racer slot: what that racer did to one of ours,
    unsigned char m_eventFlagsB[6];             // +0x4D93 and what one of ours did to that racer (score/scorenet.h)
    unsigned char m_eventUsedCrashBreaker;               // +0x4D99 not a shunt: our player set off his crashbreaker (0x1176F0)
    bool         m_eventCrashbreakerPickup;           // +0x4D9A our car took the pickup that blows up the others (HBREAK)
    bool         m_eventScoreStealer;           // +0x4D9B our car took a score stealer
    unsigned char m_explodedTraffic;            // +0x4D9C the traffic car our car blew up, 0xFF = none
    unsigned char m_explodedTrafficIn;          // +0x4D9D the traffic car the player blew up, 0xFF = none
    char         pad4d9e[2];
    int          m_eventSendsLeft;              // +0x4DA0 messages that still carry the events above
    int          m_eventCooldown;               // +0x4DA4 messages to go until a received event counts again
    char         pad4da8[8];

    char *LobbyName() { return m_lobbyInfo.name; }      // the player's record key for the lobby
    void ResetEventFlags();                         // 0x1027C0 (this=ECX): clears m_eventFlagsA, m_eventFlagsB and the events that go with them
    void ReceiveMessage(CNetMsgHeader *msg, int size);   // 0x1B7040 (this=EBX, msg=EAX, size on the stack, ret 4): hands an incoming message to its receive slot
    void UnRegisterAllMessages();                         // 0x1B7380 (this=EDI)
    void ClearPendingMessages();                         // 0x1002F0 (this=ESI)
    void ResetMessages();
    bool PostHostKeepAlive();                            // 0x0FC300 (this=EAX): queues the host's keep-alive message
    bool TakeNewHost(int *hostId, int *toldIds);   // 0x0FC360 (this=EAX, toldIds=ECX, hostId=ESI)
    void SendMessages();                         // 0x1B6E10 (this=ESI)
    void UpdateSendMessageLength(int type, int size);     // 0x1B73F0 (this=ESI, type=EDI, size on the stack, ret 4): the size of the messages of that type
    void Reset(int owner);                      // 0x1B6DB0 (this=ESI, owner=EAX: the session): clears the record, strncpy "0.0.0.0" into +0x14
    void Release();                             // expanded into CB3NetworkPlayer::Reset 0x102470: forgets the connection and the messages
    void ResetForGame();                         // 0x100440 (this=ESI): clears the record
    void Construct(int owner, int value);      // 0x0FFF00 (this=ECX, owner=EAX: the session, for Reset; value on the stack, ret 4): constructs a record in place
    bool IsOurTurnToSend(unsigned *out);            // 0x101FA0 (this=ESI, out on the stack, ret 4): next send stamp
    void SendCarPose();                         // 0x1020A0 (this on the stack, ret 4; net/networkplayer.cpp)
    void ApplyRaceCarData(const SCarPoseMsg *msg);  // 0x101120 (this=ESI, msg=EDI)
    void UpdateReceive();                         // 0x101C90 (this=EAX)
    void ApplyBufferedUpdate(SReceivedCarMessage *e);    // 0x101790 (e=EAX, this=ECX)
    void UpdatePing();                         // 0x100950 (this=ESI)
    void RegisterMessages();                    // 0x100CD0 (this=EAX): installs the message slots (join, peer list, hello, blocks, stamps...)
    void CheckForNewMessages(unsigned short now);                        // 0x100BB0 (now=EAX: the network clock, this=ECX)
    void ApplyRaceCarDataForPrediction(struct CNetMsgHeader *m, unsigned short now);   // 0x1012B0 (this=ESI, m=EDI, now on the stack, ret 4)
    bool SendSnapshotStep(const struct CSnapshotBuffer *snap, const void *data);   // 0x1024C0 (snap=EAX, this=ESI, data on the stack, ret 4)
};

// The result of a player at another console (0x50 bytes; eight at session+0x30800, count at +0x30A80). A record is taken when his
// result message comes (HandlePlayerResult, 0xFDBA0), or for the results page if none came (AddMissingPlayers, 0x6B130). It has
// nothing to do with a place in the lobby or in CNetSession::m_players.
struct SNetPlayerResult
{
    int            id;              // +0x00 player id, -1 = free
    char           name[16];        // +0x04
    // +0x14 to +0x43: the player's score as it was sent (SResultMsg, src/net/networkplayer.cpp); m_tag is always 1
    unsigned char  m_tag, isPursuer, retired, playerFinished;     // +0x14
    int            finishReason;            // +0x18
    float          time;            // +0x1C
    float          bestLapTime;            // +0x20
    int            takedowns;            // +0x24
    char           pad28[0x2C - 0x28];
    int            crashDamage;            // +0x2C
    int            carsCrashed;            // +0x30
    int            crashMultiplier;            // +0x34
    int            cashBonus;            // +0x38
    unsigned char  crashPickups, scoreStolen;      // +0x3C
    char           pad3E[2];
    int            crashTotal;            // +0x40 of this event, -1 = no result has come
    int            totalScore;            // +0x44 over all rounds
    int            m_48;            // +0x48 no reader found
    unsigned char  hasResult, resultShown;      // +0x4C
    char           pad4E[2];
};

enum
{
    NET_SESSION_MSGS = 20,
};

typedef char CheckOff_CNetPlayer_ping[offsetof(CNetPlayer, m_ping) == 0x5D8 ? 1 : -1];
typedef char CheckOff_CNetPlayer_carMsg[offsetof(CNetPlayer, m_carMsg) == 0x6F8 ? 1 : -1];
typedef char CheckOff_CNetPlayer_keepAliveMsg[offsetof(CNetPlayer, m_keepAliveMsg) == 0xCD0 ? 1 : -1];
typedef char CheckOff_CNetPlayer_headset[offsetof(CNetPlayer, m_headset) == 0x1654 ? 1 : -1];
typedef char CheckOff_CNetPlayer_numPoses[offsetof(CNetPlayer, m_numTrafficPoses) == 0x4D70 ? 1 : -1];
typedef char CheckOff_CNetPlayer_dropped[offsetof(CNetPlayer, m_dropped) == 0x4D8C ? 1 : -1];
typedef char CheckSize_CNetPlayer[sizeof(CNetPlayer) == 0x4DB0 ? 1 : -1];

// The session; there is one.
struct CNetSession
{
    int            m_managerStep;                    // +0x00 step of PrepareManager: LOADSTEP_, NETPREP_PEER_TABLE
    bool           m_active;                    // +0x04 messages are sent and received
    bool           m_playersFinal;              // +0x05 the player list is complete (FinalisePlayerList)
    char           pad6[2];
    CNetPlayer    *m_players[NET_MAX_PLAYERS];  // +0x08 in the lobby's order; 0 = the player at this console
    int            m_numPlayers;                // +0x28 with the one at this console
    CNetPlayer    *m_unusedPlayers[NET_MAX_PLAYERS];    // +0x2C the player objects that nobody uses
    int            m_numUnusedPlayers;          // +0x4C
    CNetPlayer    *m_previousPlayers[NET_MAX_PLAYERS];  // +0x50 the players before the list was made anew
    int            m_numPreviousPlayers;        // +0x70
    int            m_maxPlayers;                // +0x74 number of player objects
    int            m_localPlayerId;            // +0x78
    CNetTransport *m_transport;                 // +0x7C
    int            m_hostPlayerId;              // +0x80 the host during an event; in the menus it is asked from the lobby (GetHostId)
    int            m_outMsgSize;                // +0x84 size of one message buffer of m_out
    int            m_lastUpdateClock;                // +0x88 the network clock (its low 16 bits) at the last update
    unsigned char  m_gameId;                    // +0x8C stamped on every message; others are thrown away (SetGameID)
    char           pad8d[3];
    // +0x90 called when a player's message came from another address: OnPlayerAddressChanged 0x102B50
    void         (*m_addressHook)(CNetPlayer *player, DWORD address, DWORD oldAddress);
    void         (*m_ackHook)(int senderId, int type, int stamp);    // +0x94 for each receipt of a reliable message; the game sets none
    char          *m_outMsgPool;                // +0x98 the message buffers of m_out
    int            m_outMsgPoolSize;            // +0x9C
    SNetOutEntry   m_out[32];                   // +0xA0 reliable messages on their way
    int            m_nextOut;                   // +0x320 where the search for a free one starts
    SNetSeen       m_seen[10];                  // +0x324 the last reliable messages that came
    int            m_nextSeen;                  // +0x39C next one to be overwritten
    CNetMsgHeader  m_sessionMsgs[NET_SESSION_MSGS];   // +0x3A0 the receipts we send: ten for accepted, ten for refused messages
    CNATDataManager      m_natDataManager;                  // +0x4E0
    char           m_comms[0x91b8 - 0xfac];     // +0xFAC the start of a CNetComms (g_netComms, net/netvoice.h)
    struct VoipRefT *m_voip;                    // +0x91B8 CNetComms::m_voip
    char           pad91bc[0x92a8 - 0x91bc];
    CXNetLink   m_link;                        // +0x92A8 the Xbox Live link (g_xnetLink)
    CLobbyClient m_lobby;                       // +0x937C (0x57BCFC)
    char         m_buddies[0x9a18 - 0x937c - sizeof(CLobbyClient)];   // +0x984C a CBuddyClient, CRecentPlayers at +0x9970
    SLobbyPlayerInfo m_localPlayer;                // +0x9A18 what the lobby says about the local player
    int          m_lobbyAddressParsed;          // +0x9A50 1 = the players' addresses may be looked up (ParseLobbyAddress)
    bool         m_9A54;                        // +0x9A54 written, never read
    bool         m_liveWarningShown;            // +0x9A55 the main menu has shown its message about XBOX LIVE (shown once)
    bool         m_becameOwner;                 // +0x9A56 the local player owns the game that was entered
    char         pad9a57;
    unsigned short m_9A58;                      // +0x9A58 written, never read
    char         pad9a5a[6];
    CNetPlayer   m_playerPool[NET_MAX_PLAYERS]; // +0x9A60
    CNetPlayer  *m_allPlayers[NET_MAX_PLAYERS];    // +0x307E0 pointers to all eight, in use or not (m_unusedPlayers has the free ones)
    SNetPlayerResult     m_results[NET_MAX_PLAYERS];      // +0x30800 the results of the players at the other consoles
    int          m_numResults;                    // +0x30A80 how many have come
    int          m_prepareStep;                       // +0x30A84 step of Prepare: LOADSTEP_, NETPREP_; messages go only with LOADSTEP_READY
    char         pad30a88[0x30d10 - 0x30a88];
    // +0x30D10 to +0x30D8F: a CNetClockSync (cg1/netclock.h), with which a client follows the host's clock; it begins like a
    // SNetMsgPair and is also used as one.
    char         m_clockPair[0x60];             // +0x30D10
    float        m_clockSamples[4];             // +0x30D70 CNetClockSync::m_offset: by how much our clock was wrong the last times
    int          m_numClockReplies;             // +0x30D80 CNetClockSync::m_replies
    char         pad30d84;
    unsigned char m_numClockSamples;                      // +0x30D85 number of samples in m_clockSamples
    char         pad30d86[0x30d90 - 0x30d86];
    char         m_clockPairTable[8];           // +0x30D90 a CNetMsgPairTable: the host's pairs, one per player, with which it answers them
    // +0x30D98 the session's clock in seconds, the same on every console once the clients have followed the host's
    // (CNetClockSync::Update); an event starts when it passes m_startTime (0xFDE90)
    float        m_sessionClock;
    int          m_numListed;                   // +0x30D9C players the lobby has named since the list was begun
    int          m_rankOrder[NET_MAX_PLAYERS];  // +0x30DA0 all player ids, the host first, the same on every console: who is host after whom
    int          m_launchHostId;                 // +0x30DC0 the host when the event was launched, -1 = none (g_launchHostId; UpdateLaunchGame 0xA1560)
    unsigned short m_keepAliveSentStamp;                     // +0x30DC4 clock when the last keep-alive message was sent
    unsigned short m_hostHeardStamp;            // +0x30DC6 clock when the host was last heard; for a while it lies in the future (UpdateHostKeepAlive)
    bool         m_restartHostTimeout;          // +0x30DC8 give the host ten seconds from now
    bool         m_connecting;                  // +0x30DC9 the link is being brought up (g_netConnecting)
    bool         m_30DCA;                       // +0x30DCA written, never read
    bool         m_quitting;                    // +0x30DCB set together with g_game.quit; written, never read
    bool         m_30DCC;                       // +0x30DCC written, never read
    char         pad30dcd[3];
    unsigned     m_frameClockOffset;            // +0x30DD0 network clock less the picture's clock when the counting began
    int          m_numFramesDropped;            // +0x30DD4 no reader found
    bool         m_countFramesDropped;          // +0x30DD8
    bool         m_onlineStage;                      // +0x30DD9 an online event runs, on every console (g_onlineStage; set and cleared in onlinestage.cpp)
    bool         m_onlineMenus;                 // +0x30DDA in the online menus (g_onlineMenus, net/sessionhost.h)
    char         pad30ddb;
    int          m_numHello;                    // +0x30DDC players that sent their hello; when all have, the host sets the start
    int          m_clockBase;                   // +0x30DE0 the network clock when the event began, -1 = not yet (g_netClockBase)
    float        m_startTime;                       // +0x30DE4 when the event begins, by the last accepted start message (0xFDE90)
    int          m_startOwner;                       // +0x30DE8 the player who started it
    bool         m_startReceived;                       // +0x30DEC a start message was accepted
    // The object has at least 0x30E28 bytes.
    char         pad30ded[0x30e02 - 0x30ded];
    bool         m_30E02;                       // +0x30E02 cleared at the start and end of a session, never read
    bool         m_30E03;                       // +0x30E03 the same
    char         pad30e04[4];
    int          m_30E08;                       // +0x30E08 written, never read
    int          m_30E0C;                       // +0x30E0C written, never read
    char         pad30e10[8];
    int          m_30E18;                       // +0x30E18 starts at 0x3C, never read
    void        *m_lookup;                       // +0x30E1C the block of the look-up that is running (SocketLookupNew), 0 = none
    int          m_lookupPlayerId;               // +0x30E20 the player it asks about, -1 = none
    float        m_lookupTime;                   // +0x30E24 when the last answer came; 15 s later the players found but not connected have failed

    void ResetMessages();
    void SortPlayerIds();
    bool IsHostAvailable(bool b);                    // 0x0FCC90 (this=ECX, b=DL)
    void SendHostKeepAlive();                          // 0x0FCBF0 (this=EAX)
    void StartCountingDroppedFrames();                          // 0x0FD400 (this=EDX): begins to count, from 0
    bool IsClockStable();                       // 0x0FE6F0 (this=EAX)
    SNetPlayerResult *FindResult(int id);                 // 0x0FE590 (this=ESI, id=EDI)
    void ResetResults();                          // 0x0FE520 (this=EDI)
    void ParseLobbyAddress();                   // 0x0FD760 (this on the stack, ret 4)
    bool IsGameOwner();                         // 0x0FD660 (this=ESI)
    bool IsLastRanked();                        // 0x0FCD00 (this=ESI)
    void Destruct();                          // 0x0FCB30 (this on the stack, ret 4)
    void PostUpdate();                          // 0x0FC990 (this=ESI)
    void Construct();                          // 0x0FC420 (this=EAX; called by CB3Game::Init)
    void Update();                          // 0x0FC710 (this=ESI; called by CB3Game::UpdateCurrent)
    void ClearPendingMessages(bool full);                 // 0x0FE4D0 (this=EAX, bool on the stack, ret 4): forgets the messages of every player that are under way
    void StartSendBurst();                          // 0x0FE5C0 (this=ECX): the next three car messages go out at once (m_sendBurst)
    void AddBufferedReliableMessage(int playerId, const unsigned char *data, int size);   // 0x1B80C0 (this=EAX, ret 0xC): puts a reliable message for the player into the next free entry of m_out, unless an identical one waits there
    void ClearBufferedMessages();                         // 0x1B81B0 (this=ECX): resets the 32 outgoing message entries
    void AcceptMessage(CNetMsgHeader *msg, DWORD addr, DWORD port);   // 0x1B8270 (this=EBX, msg=ECX, ret 8): sends the receipt of a reliable message (NETMSGREL_ACK) from the first free one of m_sessionMsgs[0..9]
    void ThrowAwayMessage(CNetMsgHeader *msg, DWORD addr, DWORD port);   // 0x1B8300 (this=EBX, msg=ECX, ret 8): the same for a refused message (NETMSGREL_NACK), from [10..19]
    bool CheckForNack(CNetMsgHeader *msg);       // 0x1B85A0 (msg=EAX, this on the stack, ret 4)
    void FinalisePlayerList();                         // 0x1B86A0 (this=ESI): releases the players of the old list who are not in the new one
    void RegisterPlayer(int id, int address, int port, int race);  // 0x1B7D80 (this=EAX, id=EBX, 3 stack args, ret 0xC): takes the player's object of the old list, or an unused one; address: the text's pointer
    bool MessageIsDuplicate(CNetMsgHeader *msg);       // 0x1B8390 (this=EAX, msg=EDX): true if a reliable message was already received (duplicate filter)
    bool CheckForAck(CNetMsgHeader *msg);       // 0x1B84E0 (msg=ESI, this on the stack, ret 4): true for a receipt; the message it is for is done
    void ClearSeenMessages();                         // 0x1B8750 (this=EAX): forgets which reliable messages have come (m_seen)
    void SendMessages();                         // 0x1B7EB0 (this on the stack, ret 4)
    void ReceiveMessages();                         // 0x1B7EF0 (this on the stack, ret 4): drains the transport's receive queue (caller 0xFC8B1)
    // Called by the online front-end screens.
    void ClearAllPlayers();                         // 0x1B7CC0 (this=ESI): releases every player
    void Release();                          // 0x0FC9F0 (this=EDI): ends the session: voice chat, look-up, players, lobby and link
    void ResetNATStatusData();                          // 0x0FDAC0 (this=EDI): forgets how the players are reached; the search for addresses begins anew
    void ConstructManager(const int *ids, int base, int total, int stride, int count);   // 0x1B7460 (this=EDI, count=EAX, ids=ECX, 3 stack args, ret 0xC): resets the session for `count` players and the 32 entries, then 0x4E0 link Init
    void DestructManager();                         // 0x1B79C0 (this=EAX): clears the player tables; LOADSTEP_DESTROYED
    int  FindFreeSlot();                        // 0x1B7E40 (this=ECX): first empty m_players slot, -1 if none
    bool ArePlayersFinal() const { return m_playersFinal != 0; }   // the player list is complete
    void SetGameID(int id);                   // 0x1B7AB0 (this=ECX, id on the stack, ret 4)
    void UpdateHostKeepAlive(bool b);                    // 0x0FCE80 (this and flag on the stack, ret 8)
    void SetNewHost(int id);                    // 0x0FCD60 (this=ESI, id=EAX)
    int  GetHostId();                           // 0x029B20 (this=EAX): the host's player id
    bool PrepareSyncTime();                          // 0x0FCB90 (this=EAX; returns true): starts to match the consoles' clocks for an event
    void ResetForNewEvent();                          // 0x0FE410 (this=EAX): ready for a new game: clears the clock, the start of an event, every player's record and the results
    int  FindPlayerSlot(int id);                // 0x1B8650 (this=ECX, id=EDI): slot of a player id (the local id finds a free slot), -1 if none
    bool Prepare(int a);                     // 0x0FC5D0 (this=EAX, a on the stack, ret 4)
    // 0x1B7A40 (this=EAX, addressHook=ECX, link=EDI, two stack arguments, ret 8): starts the
    // session on the Xbox Live link (session+0x92A8, 0x57BC28).
    bool PrepareManager(class CXNetLink *link, int addressHook, int ackHook, float time);
    int  ErrorTextId(int code);                 // 0x0FE7D0 (code=EAX, this on the stack, ret 4): text id for a lobby error
    void RebuildPlayerList();                          // 0x0FD6B0 (this=EAX)
    CNetSession();                              // 0x0FC3D0 (this=EBX): constructs the link's, the lobby's and the players' (vtables of the link, lobby and 8 player records)
    CNetPlayer *FindPlayer(int id);             // 0x1B7E70 (this=EDI, id=EBX): the player with `id` (null for the local id)
    void SendExplodedTraffic(unsigned char b);          // 0x10C5B0 (this=EDI, b=DL): the next five car messages to every player name b, the traffic car we blew up
};

// 0x0045B9C0 g_pal50Hz is declared in input/options.h.
// Session events go to the front-end menu flow's current state: the game reads g_menuFlow.m_current
// (0x00567174) and g_menuFlow.m_context (0x00567178) and calls the state's OnMessage(kind, context, code,
// value).
#include "frontend/menuflow.h"

extern CNetSession  g_netSession;               // 0x00572980
typedef char CheckOff_CNetSession_link[offsetof(CNetSession, m_link) == 0x92A8 ? 1 : -1];
typedef char CheckOff_CNetSession_localPlayer[offsetof(CNetSession, m_localPlayer) == 0x9A18 ? 1 : -1];
typedef char CheckOff_CNetSession_pool[offsetof(CNetSession, m_playerPool) == 0x9A60 ? 1 : -1];
typedef char CheckOff_CNetSession_slots[offsetof(CNetSession, m_results) == 0x30800 ? 1 : -1];
typedef char CheckOff_CNetSession_lobbyHost[offsetof(CNetSession, m_launchHostId) == 0x30DC0 ? 1 : -1];
typedef char CheckOff_CNetSession_frameClock[offsetof(CNetSession, m_frameClockOffset) == 0x30DD0 ? 1 : -1];
typedef char CheckOff_CNetSession_lookupTime[offsetof(CNetSession, m_lookupTime) == 0x30E24 ? 1 : -1];

#endif

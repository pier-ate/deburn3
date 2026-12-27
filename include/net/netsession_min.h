// Minimal view of the online session object (g_netSession, 0x00572980), for the small session
// helper files. The full class belongs to src/net/netsession.cpp; field names here are
// provisional and only cover what the helpers touch.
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
    int            m_04;
    CNetMsgHeader *msg;         // +0x08
    int            pad[3];
};

enum
{
    NET_PLAYER_MSG_SLOTS = 24,
};

// A peer id list: a peer, its clock time and up to eight ids (0x28 bytes). Sits in message payloads
// at +0x10 and in CNetPlayer at +0xBE0 (HandlePeerList, 0xFDE90).
struct SPeerList
{
    int   id;                   // +0x00
    float time;                 // +0x04
    int   ids[8];               // +0x08, -1 = free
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
    char         pad4b0[0x4f0 - 0x4b0];
    int          m_4F0;                         // +0x4F0
    unsigned char m_gotHello;                   // +0x4F4 (set by the hello handler 0xFDB40)
    char         pad4f5;
    unsigned short m_4F6;                       // +0x4F6 newest stamp seen (0xFFFF = none)
    char         pad4f8[4];
    int          m_4FC;                         // +0x4FC
    char         pad500[0x580 - 0x500];
    int          m_blockA[8];                   // +0x580 (received by the two-block message)
    int          m_blockB[8];                   // +0x5A0
    char         pad5c0[0x5d4 - 0x5c0];
    unsigned char m_5D4;                        // +0x5D4
    char         pad5d5[0x6f0 - 0x5d5];
    struct CNetRaceState *m_race;               // +0x6F0
    char         pad6f4[0xbd0 - 0x6f4];
    unsigned char m_bd0;                        // +0xBD0 flags: 1 = peer list valid, 2 = stale
    char         padbd1;
    unsigned char m_bd2, m_bd3;                 // +0xBD2 (0xFDE90: set to 1 and 0xB)
    char         padbd4[0xbdc - 0xbd4];
    unsigned short m_bdc;                       // +0xBDC network clock when the list arrived
    char         padbde[0xbe0 - 0xbde];
    SPeerList    m_peers;                       // +0xBE0
    char         padc08[0xcd0 - 0xc08];
    CNetMsgHeader m_tickMsg;                    // +0xCD0 (type 0xF); payload int at +0xCE0
    int          m_tickValue;                   // +0xCE0
    CNetMsgHeader m_voteMsg;                    // +0xCE4 (p270_net: added; placeholder name) payload: a player id at +0xCF4
    int          m_voteId;                      // +0xCF4
    CNetMsgHeader m_orderMsg;                   // +0xCF8 (type 0x10) payload: the id list below at +0xD08
    int          m_orderFirst;                  // +0xD08
    int          m_orderIds[8];                 // +0xD0C
    CNetMsgHeader m_gridMsg;                    // +0xD2C; payload: 9 ints at +0xD3C
    int          m_gridFirst;                   // +0xD3C
    int          m_grid[8];                     // +0xD40
    char         padd60[0x4d8c - 0xd60];
    bool         m_dropped;                     // +0x4D8C

    char *Name4B8() { return (char *)this + 0x4b8; }    // +0x4B8: the player's record key for the lobby (W4C: added; placeholder)
    void Func_1027C0();                         // 0x1027C0 (this=ECX): clears the two 6-byte input tables at +0x4D8D/+0x4D93 (n2_net: added)
    void Func_1B7040(CNetMsgHeader *msg, int size);   // 0x1B7040 (this=EBX, msg=EAX, size on the stack, ret 4): routes an incoming message to its out slot
    void Func_1B7380();                         // 0x1B7380 (this=EDI; online_001) (n2_net: added)
    void Func_1002F0();                         // 0x1002F0 (this=ESI) (W4S: added)
    void ResetMessages();
    bool PostTick();                            // 0x0FC300 (this=EAX): queue the clock tick message
    bool TakeGrid(int *first, int *grid);       // 0x0FC360 (this=EAX, grid=ECX, first=ESI)
    void Func_1B6E10();                         // 0x1B6E10 (this=ESI; online_001: added)
    void Func_1B73F0(int state, int value);     // 0x1B73F0 (this=ESI, state=EDI, value on the stack, ret 4): sets m_inSlots[i].m_04 of the slot in `state`
    void Reset(int owner);                      // 0x1B6DB0 (this=ESI, owner=EAX): clears the record, strncpy "0.0.0.0" into +0x14 (online_001: added)
    void Func_100440();                         // 0x100440 (this=ESI): clears the record (n3_net: added)
    void Func_FFF00(int owner, int value);      // 0x0FFF00 (this=ECX, owner=EAX forwarded to Reset, value on the stack, ret 4; p282_net): constructs a record in place
    bool Func_101FA0(unsigned *out);            // 0x101FA0 (this=ESI, out on the stack, ret 4): next send stamp (p4_net: added)
    void Func_1020A0();                         // 0x1020A0 (this on the stack, ret 4; C_vt_003AC6E8)
    void Func_101120(const struct SCarPoseMsg *msg);   // 0x101120 (this=ESI, msg=EDI; p197_net)
    void Func_101C90();                         // 0x101C90 (this=EAX; p197_net)
    void Func_101790(struct SRingEntry *e);     // 0x101790 (e=EAX, this=ECX; not decompiled)
    void Func_100950();                         // 0x100950 (this=ESI; not decompiled)
    void RegisterMessages();                    // 0x100CD0 (this=EAX; p223_net): installs the message slots (join, peer list, hello, blocks, stamps...)
    void Func_100BB0(unsigned short id);                        // 0x100BB0 (id=EAX, this=ECX; p28_net)
    void Func_1012B0(struct CNetMsgHeader *m, unsigned short id);   // 0x1012B0 (this=ESI, m=EDI, id on the stack, ret 4; not decompiled: harness stand-in)
    bool SendSnapshotStep(const struct CSnapshotBuffer *snap, const void *data);   // 0x1024C0 (snap=EAX, this=ESI, data on the stack, ret 4; p28_net)
};

// Lobby slot (0x50 bytes; eight at session+0x30800, count at +0x30A80). Placeholder field names.
struct SNetSlot
{
    int            id;              // +0x00 player id, -1 = free
    unsigned char  m_04;            // +0x04
    char           pad05[0x14 - 0x05];
    unsigned char  m_14, m_15, m_16, m_17;      // +0x14
    int            m_18;            // +0x18
    float          m_1C;            // +0x1C
    float          m_20;            // +0x20
    int            m_24;            // +0x24
    char           pad28[0x2C - 0x28];
    int            m_2C;            // +0x2C
    int            m_30;            // +0x30
    int            m_34;            // +0x34
    int            m_38;            // +0x38
    unsigned char  m_3C, m_3D;      // +0x3C
    char           pad3E[2];
    int            m_40;            // +0x40
    int            m_44;            // +0x44
    int            m_48;            // +0x48
    unsigned char  m_4C, m_4D;      // +0x4C
    char           pad4E[2];
};

enum
{
    NET_SESSION_MSGS = 20,
};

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
    int          m_9A50;                        // +0x9A50 (1 = address parsed)
    char         pad9a54[4];
    unsigned short m_9A58;                      // +0x9A58
    char         pad9a5a[0x30800 - 0x9a5a];
    SNetSlot     m_slots[NET_MAX_PLAYERS];      // +0x30800 (reset by 0x0FE520)
    int          m_numSlots;                    // +0x30A80
    int          m_phase;                       // +0x30A84 (0x17 = in a game)
    char         pad30a88[0x30d70 - 0x30a88];
    float        m_30D70[4];                    // +0x30D70 clock offset samples
    int          m_30D80;                       // +0x30D80
    char         pad30d84;
    unsigned char m_30D85;                      // +0x30D85 number of samples in m_30D70
    char         pad30d86[0x30d98 - 0x30d86];
    float        m_30D98;                       // +0x30D98 (0xFDE90: compared with the peer list's time)
    char         pad30d9c[0x30da0 - 0x30d9c];
    int          m_rankOrder[NET_MAX_PLAYERS];  // +0x30DA0 player ids, sorted; -1 = empty
    char         pad30dc0[4];
    unsigned short m_30DC4;                     // +0x30DC4 stamp of the last tick message
    unsigned short m_30DC6;                     // +0x30DC6
    bool         m_30DC8;                       // +0x30DC8
    char         pad30dc9[0x30dd0 - 0x30dc9];
    unsigned     m_30DD0;                       // +0x30DD0
    int          m_30DD4;                       // +0x30DD4
    bool         m_30DD8;                       // +0x30DD8
    bool         m_isHost;                      // +0x30DD9
    bool         m_30DDA;                       // +0x30DDA
    char         pad30ddb;
    int          m_numHello;                    // +0x30DDC players that sent their hello
    char         pad30de0[4];
    float        m_30DE4;                       // +0x30DE4 time of the last accepted peer list (0xFDE90)
    int          m_30DE8;                       // +0x30DE8 id of that list's peer
    bool         m_30DEC;                       // +0x30DEC a peer list was accepted
    // (q35x) The object has at least 0x30E28 bytes. It was declared up to here, and netsession.cpp's writes to the fields below (Init, Func_FC9F0,
    // Func_FDAC0, NetPollLobbyPeer) went into whatever the linker put behind g_netSession.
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
    bool Func_FCC90(bool b);                    // 0x0FCC90 (this=ECX, b=DL)
    void Func_FCBF0();                          // 0x0FCBF0 (this=EAX)
    void Func_FD400();                          // 0x0FD400 (this=EDX)
    bool IsClockStable();                       // 0x0FE6F0 (this=EAX)
    SNetSlot *FindSlot(int id);                 // 0x0FE590 (this=ESI, id=EDI)
    void ResetSlots();                          // 0x0FE520 (this=EDI)
    void ParseLobbyAddress();                   // 0x0FD760 (this on the stack, ret 4)
    bool IsGameOwner();                         // 0x0FD660 (this=ESI)
    bool IsLastRanked();                        // 0x0FCD00 (this=ESI)
    void Func_FCB30();                          // 0x0FCB30 (this on the stack, ret 4; p79)
    void Func_FC990();                          // 0x0FC990 (this=ESI)
    void Func_FC420();                          // 0x0FC420 (this=EAX; p245: CB3Game::Init)
    void Func_FC710();                          // 0x0FC710 (this=ESI; R1: called by CB3Game::UpdateCurrent)
    void Func_FE4D0(bool full);                 // 0x0FE4D0 (this=EAX, bool on the stack, ret 4): drops every player (n2_net: added)
    void Func_FE5C0();                          // 0x0FE5C0 (this=ECX): marks every player's byte +0x4D79 = 3 (n2_net: added)
    void Func_1B80C0(int key, const unsigned char *data, int size);   // 0x1B80C0 (this=EAX, ret 0xC; p102): queues a reliable message (data, size) under key in the first free outgoing entry unless an identical one is pending
    void Func_1B81B0();                         // 0x1B81B0 (this=ECX; p93): resets the 32 outgoing message entries
    void Func_1B8270(CNetMsgHeader *msg, DWORD addr, DWORD port);   // 0x1B8270 (this=EBX, msg=ECX, ret 8; p93): echoes a reliable message (type 2) into the first free session slot of 0..9 and sends it
    void Func_1B8300(CNetMsgHeader *msg, DWORD addr, DWORD port);   // 0x1B8300 (this=EBX, msg=ECX, ret 8; p93): same with type 4 and slots 10..19
    bool Func_1B85A0(CNetMsgHeader *msg);       // 0x1B85A0 (msg=EAX, this on the stack, ret 4; p93)
    void Func_1B86A0();                         // 0x1B86A0 (this=ESI; p93): releases the pending peer connections
    void Func_1B7D80(int id, int a1, int a2, int a3);   // 0x1B7D80 (this=EAX, id=EBX, 3 stack args, ret 0xC): takes a pending/free player for `id`
    bool Func_1B8390(CNetMsgHeader *msg);       // 0x1B8390 (this=EAX, msg=EDX): true if a reliable message was already received (duplicate filter)
    bool Func_1B84E0(CNetMsgHeader *msg);       // 0x1B84E0 (msg=ESI, this on the stack, ret 4): acknowledges a sent message
    void Func_1B8750();                         // 0x1B8750 (this=EAX, ECX clobbered; online_001; n2_net: added)
    void Func_1B7EB0();                         // 0x1B7EB0 (this on the stack, ret 4; not decompiled)
    void Func_1B7EF0();                         // 0x1B7EF0 (this on the stack, ret 4; p166): drains the transport's receive queue (caller 0xFC8B1)
    // W4C (added; placeholder names): called by the online front-end screens.
    void Func_1B7CC0();                         // 0x1B7CC0 (this=ESI): walks m_players
    void Func_FC9F0();                          // 0x0FC9F0 (this=EDI): frees +0x91B8/+0x30E1C, walks m_players
    void Func_FDAC0();                          // 0x0FDAC0 (this=EDI; p172_fe): clears the players' flags, resets the 8 message slots (netsession.cpp)
    void Func_1B7460(const int *ids, int base, int total, int stride, int count);   // 0x1B7460 (this=EDI, count=EAX, ids=ECX, 3 stack args, ret 0xC; p351): resets the session for `count` players and the 32 entries, then 0x4E0 link Init
    void Func_1B79C0();                         // 0x1B79C0 (this=EAX; online_001, p83): clears the player tables, state 0x19
    int  FindFreeSlot();                        // 0x1B7E40 (this=ECX): first empty m_players slot, -1 if none
    bool IsOnlineFlag5() const { return pad5[0] != 0; }   // byte +0x05 (placeholder)
    void Func_1B7AB0(int id);                   // 0x1B7AB0 (this=ECX, id on the stack, ret 4) (W4C: added)
    void Func_FCE80(bool b);                    // 0x0FCE80 (this and flag on the stack, ret 8) (W4S: added; p270_net: int -> bool)
    void Func_FCD60(int id);                    // 0x0FCD60 (this=ESI, id=EAX; p270_net: added, not decompiled)
    int  GetHostId();                           // 0x029B20 (this=EAX): the host's player id (gamemodes_013) (W4S: added)
    bool Func_FCB90();                          // 0x0FCB90 (this=EAX; returns true, AL kept from the flag store; p425_net; p43_hot): per-state session upkeep before leaving the race
    void Func_FE410();                          // 0x0FE410 (this=EAX): clears the clock/lobby state (p4_net: added)
    int  FindPlayerSlot(int id);                // 0x1B8650 (this=ECX, id=EDI): slot of a player id (the local id finds a free slot), -1 if none (W4C: added)
    bool Func_FC5D0(int a);                     // 0x0FC5D0 (this=EAX, a on the stack, ret 4) (W4C: added)
    // 0x1B7A40 (this=EAX, ecx=a, link in EDI, two stack arguments, ret 8) (W4C: added): starts the
    // session on the Xbox Live link (session+0x92A8, 0x57BC28).
    bool Func_1B7A40(class CXNetLink *link, int a, int b, float time);
    int  ErrorTextId(int code);                 // 0x0FE7D0 (code=EAX, this on the stack, ret 4): text id for a lobby error
    void Func_FD6B0();                          // 0x0FD6B0 (this=EAX; r1-frontend: added, placeholder name)
    CNetSession();                              // 0x0FC3D0 (this=EBX; p425_net; dp1: until then Func_FC3D0): the link's, the lobby's and the players' (vtables of the link, lobby and 8 player records)
    CNetPlayer *FindPlayer(int id);             // 0x1B7E70 (this=EDI, id=EBX): the player with `id` (null for the local id), r1-frontend: added, placeholder name
    void Func_10C5B0(unsigned char b);          // 0x10C5B0 (this=EDI, b=DL): sets +0x4DA0 = 5 and +0x4D9C = b on every player (p7_veh: added)
};

// 0x0045B9C0 g_pal50Hz is declared in input/options.h.
// Session events go to the front-end menu flow's current state: the game reads g_menuFlow.m_current
// (0x00567174) and g_menuFlow.m_context (0x00567178) and calls the state's OnMessage(kind, context, code,
// value) (esc132; were the separate globals g_netEventSink / g_netEventArg, class CNetEventSink).
#include "frontend/menuflow.h"

extern CNetSession  g_netSession;               // 0x00572980

#endif

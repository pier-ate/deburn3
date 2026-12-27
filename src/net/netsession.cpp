// The session of an online game (g_netSession, 0x572980): who takes part, the per-frame service of the network and the
// voices, the votes for the host, and connecting to the other players.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/inobject.h"
#include "net/netsession_min.h"
#include <stdio.h>
#include <string.h>
#include "core/conv.h"
#include "cg1/netpeers.h"
#include "cg1/buddyclient.h"
#include "cg1/netclock.h"
#include "net/sessionhost.h"
#include "net/recentplayers.h"
#include "net/netvoice.h"
#include <new>
#include "app/feloader.h"                               // g_frontEnd 0x004D4008
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
const float krSessionPollStep = 0.05f;                                  // no reader found
const float krSessionTimeout  = 15.0f;                                  // no reader found

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants351(float r) { return r * krSessionPollStep + r * krSessionTimeout + r * krPopupWidth; }

#define g_netTick IN_OBJECT(g_netSession, 0x78, int *)  // 0x005729F8
extern bool g_pal50Hz;                                  // 0x0045B9C0 (input/options.h)
#define g_lobbyAddrText IN_OBJECT(g_netSession, 0x9778, char (*)[])  // 0x0057C0F8
#define g_lobbyAddr IN_OBJECT(g_netSession, 0xa5c, unsigned *)  // 0x005733DC
#define g_activeScreen IN_OBJECT(g_game, 0x2e1d0, char **)  // 0x004D5370
// Link-only (RULES p572): the game reloads 0x4D5370 after the host-id store (SetNewHost) and never takes its address; the
// harness escapes it (netsession.drv g_netEscP425), in the final link LTCG would hoist the load. /OPT:REF drops it.
__declspec(selectany) void *volatile g_linkEscapeNetScreen[] = { &g_activeScreen };

#include "cg1/xnetlink.h"
#include "cg1/netconn.h"
#include "net/netmsg.h"
#include "net/networkplayer.h"

#include "cg1/netclock.h"

                           // 0x004D6B2C

// FUNCTION: 0x000fc300
bool CNetPlayer::PostTick()
{
    unsigned char f = m_tickMsg.flags;
    if (!(f & NETMSG_PENDING)) {
        m_tickValue = g_netTick;
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xFFFF)
            clock = 0;
        if (f & NETMSG_STALE)
            m_tickMsg.flags = f & ~NETMSG_STALE;
        m_tickMsg.type = 0xF;
        m_tickMsg.stamp = clock;
        m_tickMsg.flags |= NETMSG_PENDING;
    }
    return true;
}

// FUNCTION: 0x000fc360
bool CNetPlayer::TakeGrid(int *first, int *grid)
{
    if (m_gridMsg.flags & NETMSG_PENDING) {
        *first = m_gridFirst;
        grid[0] = m_grid[0];
        grid[1] = m_grid[1];
        grid[2] = m_grid[2];
        grid[3] = m_grid[3];
        grid[4] = m_grid[4];
        grid[5] = m_grid[5];
        grid[6] = m_grid[6];
        grid[7] = m_grid[7];
        m_gridMsg.flags &= ~NETMSG_PENDING;
        return true;
    }
    return false;
}

#ifdef B3_MVP
// For a build that takes the vtables from the original's bytes: stands for the session's constructor 0x0FC3D0 and sets
// only the vtables of the Xbox Live link, the lobby client and the 8 player records.
extern "C" const void *const vtbl_3AC7CC[];
extern "C" const void *const vtbl_3AC6F8[];
extern "C" const void *const vtbl_3AC6E8[];
static struct SNetSessionInit
{
    SNetSessionInit()
    {
        char *self = (char *)&g_netSession;
        *(const void *const **)(self + 0x92A8) = vtbl_3AC7CC;
        *(const void *const **)(self + 0x937C) = vtbl_3AC6F8;
        for (int i = 0; i < 8; i++)
            *(const void *const **)(self + 0x9A60 + i * 0x4DB0) = vtbl_3AC6E8;
    }
} s_netSessionInit;
#endif

// Virtual slots reached through the vtable (the lobby's slot 19 and the screen listener's slot 32).
// (views of the vtable layout only: never constructed, so no vtable is emitted).
typedef bool (*LobbyPlayerCb)(const char *, int, bool, int, int, unsigned, const char *, bool, CNetSession *);
struct SLobbySlot19View
{
    virtual void s00(); virtual void s01(); virtual void s02(); virtual void s03(); virtual void s04();
    virtual void s05(); virtual void s06(); virtual void s07(); virtual void s08(); virtual void s09();
    virtual void s10(); virtual void s11(); virtual void s12(); virtual void s13(); virtual void s14();
    virtual void s15(); virtual void s16(); virtual void s17(); virtual void s18();
    virtual void Start(int a, int b, int c, int maxPlayers, LobbyPlayerCb cb, CNetSession *session);
};
struct SListenerSlot32View
{
    virtual void s00(); virtual void s01(); virtual void s02(); virtual void s03(); virtual void s04();
    virtual void s05(); virtual void s06(); virtual void s07(); virtual void s08(); virtual void s09();
    virtual void s10(); virtual void s11(); virtual void s12(); virtual void s13(); virtual void s14();
    virtual void s15(); virtual void s16(); virtual void s17(); virtual void s18(); virtual void s19();
    virtual void s20(); virtual void s21(); virtual void s22(); virtual void s23(); virtual void s24();
    virtual void s25(); virtual void s26(); virtual void s27(); virtual void s28(); virtual void s29();
    virtual void s30(); virtual void s31();
    virtual void HostChanged(int oldHost, int newHost);
};

class __single_inheritance Unk;
struct SVehicleFlags { SVehicleFlags *Func_1A9C40(); };
void __stdcall func_00011000(Unk *base, int stride, int count, void (Unk::*callback)());

// One of the 24 message entries of a player record (0xC0 bytes); its constructor 0x1A9C40 only returns this.
struct SNetMsgEntry
{
    char b[0xC0];
    SNetMsgEntry();
    ~SNetMsgEntry();
};
__declspec(noinline) SNetMsgEntry::SNetMsgEntry() { }

// FUNCTION: 0x000fc3d0 ??0CNetSession@@QAE@XZ
// Constructs the Xbox Live link (+0x92A8) and the lobby client (+0x937C) in front of the body, then each of the 8 player
// records (+0x9A60, 0x4DB0 bytes) with its 24 message entries (+0x3B70). The records are not members in our header, so
// their loop is written out. This is why the vtables 0x3AC7CC, 0x3AC6F8 and 0x3AC6E8 belong to this file.
CNetSession::CNetSession()
{
    char *rec = (char *)this + 0x9A60;
    for (int n = 8; n != 0; n--) {
        ((CB3NetworkPlayer *)rec)->CB3NetworkPlayer::CB3NetworkPlayer();
        func_00011000((Unk *)(rec + 0x3B70), 0xC0, 0x18, (void (Unk::*)())&SVehicleFlags::Func_1A9C40);
        rec += 0x4DB0;
    }
}

// Constructed by the start-up function 0x2B7CD0.
CNetSession g_netSession;                                // 0x00572980

extern char g_playerMsgBuffer[0x8000];               // 0x00468928 (the 8 player records' buffer; 0x1B7460)
extern char g_linkRecvBuffer[0x8000];                // 0x00470928 (the Xbox Live link's buffer)
extern void (*g_netTypeHook)(int);                  // 0x004A1EC0
bool IsReliableMsgType(int type);                   // 0x000FED70
bool LeaveOnlineSession(int unused, CNetSession *session);  // 0x000FE5F0

// FUNCTION: 0x000fc420
// Resets the net session: clears the link and its buffers, constructs the 8 player records and
// their pointer ring, then initialises the lobby client, message tables and session state.
void CNetSession::Construct()
{
    char *self = (char *)this;
    self[0x30DCB] = 0;
    CXNetLink *link = (CXNetLink *)(self + 0x92A8);
    link->Reset();
    link->m_recvBuf = g_linkRecvBuffer;
    link->m_08 = 0x8000;
    link->m_recvSize = 0x400;
    CNetPlayer **playerRing = (CNetPlayer **)(self + 0x307E0);
    char *playerRec = self + 0x9A60;
    for (int remaining = 8; remaining != 0; remaining--) {
        ((CNetPlayer *)playerRec)->Construct((int)this, (int)(self + 0xFAC));
        *playerRing++ = (CNetPlayer *)playerRec;
        playerRec += 0x4DB0;
    }
    ConstructManager((const int *)(self + 0x307E0), (int)g_playerMsgBuffer, 0x8000, 0x400, 8);
    CLobbyClient *lobby = &m_lobby;
    lobby->Construct(8);
    ((SNetMsgPair *)(self + 0x30D10))->Init(this);
    ((CNetMsgPairTable *)(self + 0x30D90))->Init((SNetMsgPair *)(self + 0x30A90), this, 8);
    self[0x30DC9] = 0;
    self[0x30DCA] = 0;
    m_phase = 1;
    m_lobby.RegisterServerDisconnectCallback((int)LeaveOnlineSession, (int)this);
    self[0x30DCC] = 0;
    *(int *)(self + 0x30E08) = 0;
    self[0x30E02] = 0;
    self[0x30E03] = 0;
    *(int *)(self + 0x30E1C) = 0;
    self[0x9A55] = 0;
    *(int *)(self + 0x30E18) = 0x3C;
    *(int *)(self + 0x30E20) = -1;
    g_netTypeHook = (void (*)(int))IsReliableMsgType;
}

// FUNCTION: 0x000fc5d0
// Steps the session start-up: phase 1 connects the Xbox Live link when `online`, else drops to
// phase 3; phase 2 waits for the link; phase 3 records reason 9 and moves to 4; any other phase
// resets the clock/lobby state and the players and enters phase 0x17 (in a game).
// Returns true when the caller can move on.
bool CNetSession::Prepare(int online)
{
    char *self = (char *)this;
    switch (m_phase) {
    case 1:
        if ((char)online) {
            self[0x30DC9] = 1;
            int linkStatus = ((CXNetLink *)(self + 0x92A8))->Connect();
            if (linkStatus == 1)
                return false;
            if (linkStatus == 2) {
                self[0x92E8] = 1;
                m_phase = linkStatus;
            } else {
                self[0x30DC9] = 0;
                m_phase = 1;
                return true;
            }
        } else {
            m_phase = 3;
            return false;
        }
        // fall through
    case 2: {
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xFFFF)
            clock = 0;
        NetConnIdle();
        *(int *)(self + 0x92B8) = clock;
        int linkStatus = *(int *)(self + 0x92BC);
        if (linkStatus == 1)
            return false;
        self[0x30DC9] = 0;
        if (linkStatus == 3) {
            m_phase = linkStatus;
            return true;
        }
    }
        // fall through
    case 3:
        *(int *)(self + 0x30E08) = 9;
        m_phase = 4;
        // fall through
    default:
        m_sessionClock = 0.0f;
        ResetNetworkTime();
        {
            char *slot = self + 0x9970;
            self[0x9A56] = 0;
            slot[0xA0] = 0;
            for (int i = 0; i < 10; i++)
                slot[i * 0x10] = 0;
        }
        ResetNATStatusData();
        m_countFramesDropped = false;
        m_numSlots = 0;
        *(int *)(self + 0x30DC0) = -1;
        m_phase = 0x17;
        return true;
    }
}

// The shared 32-bit network clock wraps: a value just past zero is later than one near the top.
static inline bool NetClockAfter(unsigned a, unsigned b)
{
    return (a < 0x55555555 && b > 0xAAAAAAAA) || (!(b < 0x55555555 && a > 0xAAAAAAAA) && a > b);
}
static inline unsigned NetClockSub(unsigned a, unsigned b)
{
    if (a < 0x55555555 && b > 0xAAAAAAAA)
        return a - b - 1;
    return a - b;
}
// Signed clock difference a - b.
static __forceinline int NetClockDelta(unsigned a, unsigned b)
{
    if (NetClockAfter(a, b))
        return NetClockSub(a, b);
    return -(int)NetClockSub(b, a);
}

// p561: the whole body, from the disassembly (it was a one-test draft calling a trap).
float g_net478928;                                       // 0x00478928
float g_net468924;                                       // 0x00468924
#define g_timeStep IN_OBJECT(g_game, 0x705c, float *)  // 0x004AE1FC (frame time, seconds)
void __stdcall ProcessNATData(CNetSession *sess);     // 0x000FD830 (below)
extern "C" void BuddyApiUpdate(BuddyApiRefT *ref);                  // 0x00211690 (EA buddy API)
extern "C" void BuddyApiSetPresence(BuddyApiRefT *ref, int presence);   // 0x00211750 (EA buddy API, cdecl; stores into the roster entry)
#define g_buddyClient IN_OBJECT(g_netSession, 0x984c, CBuddyClient *)  // 0x0057C1CC (the session's buddy client, named directly)

// Services NetConn and stamps the link (+0x10) with the 16-bit net clock; returns the link status (+0x14).
static inline int NetLinkPoll(CXNetLink *link)
{
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xFFFF)
        clock = 0;
    NetConnIdle();
    // MATCH_VOLATILE: the game loads m_14 after NetConnIdle although Update drops the result (plain: the
    // load is removed, 0xFC710 37; volatile 23).
    link->m_10 = clock;
    int status = *(MATCH_VOLATILE int *)&link->m_14;
    return status;
}

// (The game reads the link's status here without using it; the volatile read behind the time stamp must stay.)
// FUNCTION: 0x000fc710 ?Update@CNetSession@@
// Per-frame session service; everything happens only while a game is running (phase 0x17): the voice route
// follows the headset (no headset: the TV speakers, headset back: the headset unless the player chose otherwise),
// the clock offset to the shared 32-bit clock (+0x30DD4), the receive pump, the player ticks, the lobby client's
// update, the buddy API's flush and the headset presence, and the lobby peer sync.
void CNetSession::Update()
{
    static const float kNetDefaultRange = 50.0f;        // 0x003B16B8; must be a name of the function, not of the file
    if (m_phase != 0x17)
        return;
    VoipRefT *voip = g_netComms.m_voip;
    bool headset = false;
    if (voip)
        headset = (((unsigned)VoipLocal(voip) >> 6) & 1) != 0;
    if (!headset) {
        voip = g_netComms.m_voip;
        if (g_netComms.m_voiceMode == VOICE_HEADSET && voip) {
            VoipControl(voip, VOIP_CTRL_SPKR, 1);
            g_netComms.m_voiceMode = VOICE_SPEAKERS;
        }
    } else if (g_netComms.m_voiceMode != VOICE_HEADSET && g_netComms.m_voiceModeWanted == VOICE_HEADSET &&
               g_netComms.m_voip) {
        voip = g_netComms.m_voip;
        if (g_netComms.m_voiceMode == VOICE_OFF) {
            VoipSpeaker(voip, (unsigned)-1);
            VoipMicrophone(g_netComms.m_voip, (unsigned)-1);
            voip = g_netComms.m_voip;
        }
        VoipControl(voip, VOIP_CTRL_SPKR, 0);
        g_netComms.m_voiceMode = VOICE_HEADSET;
    }
    g_net478928 = kNetDefaultRange;
    g_net468924 = kNetDefaultRange;
    m_sessionClock += g_timeStep;
    if (m_countFramesDropped)
        m_numFramesDropped = m_frameClockOffset - NetClockDelta((unsigned)g_netClock, g_graphicsManager.m_netClock);
    else
        m_numFramesDropped = 0;
    unsigned short stamp = (unsigned short)g_netClock;
    if (stamp == 0xFFFF)
        stamp = 0;
    m_clockStart = stamp;
    if (m_state0 == 0x17)
        ReceiveMessages();
    NetLinkPoll((CXNetLink *)((char *)this + 0x92A8));
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i])
            m_players[i]->UpdateReceive();
    m_lobby.Update();
    CBuddyClient *buddy = (CBuddyClient *)((char *)this + 0x984C);
    if (buddy->m_created && buddy->m_ref) {
        BuddyApiFlush(buddy->m_ref);
        BuddyApiUpdate(buddy->m_ref);
    }
    VoipRefT *v = *(VoipRefT **)((char *)this + 0x91B8);
    if (v) {
        int hs;                                     // must be written in both arms
        if ((char)VoipLocal(v) & 0x40)
            hs = 1;
        else
            hs = 0;
        if (g_buddyClient.m_presence != hs) {
            g_buddyClient.m_presence = hs;
            if (g_buddyClient.m_ref)
                BuddyApiSetPresence(g_buddyClient.m_ref, hs);
        }
    }
    ProcessNATData(this);
}

// FUNCTION: 0x000fc990
void CNetSession::PostUpdate()
{
    if (m_phase == 0x17) {
        for (int i = 0; i < m_numPlayers; i++) {
            if (m_players[i])
                m_players[i]->SendCarPose();
        }
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xFFFF)
            clock = 0;
        if (m_state0 == 0x17) {
            m_clockStart = clock;
            SendMessages();
        }
    }
}

// Xbox-specific: the kernel import KeWaitForSingleObject (ordinal 159, xboxkrnl.lib) and the part of the
// D3D device object that the inlined D3D wait code (D3D__pDevice, 0x0035FB48) touches.
extern "C" __declspec(dllimport) long __stdcall KeWaitForSingleObject(void *object, int waitReason, int waitMode,
                                                                        unsigned char alertable, void *timeout);
// D3D__pDevice (0x0035FB48) is declared by the XDK d3d8.h (pulled in through the includes above).
struct SD3DWaitView
{
    char pad[0x1DBC];
    char event[4];                                      // +0x1DBC (the kernel object waited on)
    int  fence;                                         // +0x1DC0
};

// CRT/RW library code (non-LTCG): free() of a block, and a second release function.
void __cdecl Crt_2425D0(void *p);                       // 0x002425D0
void __cdecl Crt_214820(void *p);                       // 0x00214820

// FUNCTION: 0x000fc9f0
// Tears the session down: frees the lobby and player buffers, releases players, closes the peer
// link (retrying until it closes), destroys the buddy client, disconnects the transport and
// returns to phase 1.
void CNetSession::Release()
{
    char *base = (char *)this;
    void **pLobbyBlock = (void **)(base + 0x91B8);
    void **pBlock2 = (void **)(base + 0x30E1C);
    Crt_2425D0(*pLobbyBlock);
    *pLobbyBlock = 0;
    if (*pBlock2) {
        Crt_214820(*pBlock2);
        *pBlock2 = 0;
    }
    for (int i = 0; i < m_numPlayers; i++) {
        CB3NetworkPlayer *player = (CB3NetworkPlayer *)m_players[i];
        if (player)
            player->Reset();
    }
    bool linkClosed;
    do {
        m_transport = 0;
        *(int *)(base + 0x94) = 0;
        if (!((SPeerLink *)(base + 0x4E0))->Close()) {
            linkClosed = false;
        } else {
            m_state0 = 0x18;
            linkClosed = true;
        }
        SD3DWaitView *dev = (SD3DWaitView *)D3D__pDevice;
        dev->fence = 0;
        KeWaitForSingleObject(dev->event, 6, 1, 0, 0);
    } while (!linkClosed);

    CBuddyClient *buddy = (CBuddyClient *)(base + 0x984C);
    if (buddy->m_created) {
        if (buddy->m_connected) {
            BuddyApiDisconnect(buddy->m_ref);
            BuddyApiFlush(buddy->m_ref);
        }
        BuddyApiRefT *ref = buddy->m_ref;
        buddy->m_created   = false;
        buddy->m_busy      = false;
        buddy->m_connected = false;
        BuddyApiDestroy(ref);
        buddy->m_ref = 0;
    }
    CLobbyClient *lobby = &m_lobby;
    lobby->Release();
    ((CNetTransport *)(base + 0x92A8))->Disconnect();
    *(int *)(base + 0x30E08) = 0;
    *(int *)(base + 0x30E0C) = 0;
    *(char *)(base + 0x30E02) = 0;
    *(char *)(base + 0x30E03) = 0;
    m_phase = 1;
}

// FUNCTION: 0x000fcb30
// Clears every player record's slot count and, for those with a pending connection (+0x1654), drops
// message slots 3 and 2; then resets the player tables.
void CNetSession::Destruct()
{
    for (int i = 0; i < 8; i++) {
        CNetPlayer *player = (CNetPlayer *)((char *)this + 0x9A60 + i * 0x4DB0);
        int pending = *(int *)((char *)player + 0x1654);
        player->m_numMsgSlots = 0;
        *(int *)((char *)player + 0xC) = 0;
        if (pending) {
            UnRegisterMessageType(player, 3);
            UnRegisterMessageType(player, 2);
        }
    }
    DestructManager();
}

// FUNCTION: 0x000fcb90
// Per-state upkeep before leaving the race: the clock-sync pair table is dropped (owner) or the pair
// at +0x30D10 is released, then registered again (owner) or the sync restarted; flags the pair table set up.
bool CNetSession::PrepareSyncTime()
{
    char *self = (char *)this;
    bool ready = true;
    if (IsGameOwner())
        ((CNetMsgPairTable *)(self + 0x30D90))->UnregisterAll();
    else
        ((SNetMsgPair *)(self + 0x30D10))->Unregister();
    if (IsGameOwner()) {
        ((CNetMsgPairTable *)(self + 0x30D90))->RegisterAll();
        m_restartHostTimeout = ready;
        return ready;
    }
    ((CNetClockSync *)(self + 0x30D10))->Start();
    m_restartHostTimeout = ready;
    return ready;
}

// FUNCTION: 0x000fcbf0
// Every 10 frames (12 at 60 Hz) runs the periodic step of every player. The frame counter is 16 bits wide, hence the
// tests for its wrap-around.
void CNetSession::SendHostKeepAlive()
{
    unsigned short now = (unsigned short)g_netClock;
    if (now == 0xFFFF)
        now = 0;
    unsigned short stamp = m_keepAliveSentStamp;
    if ((stamp >= 0x5555 || now <= 0xAAAA) && ((now < 0x5555 && stamp > 0xAAAA) || stamp <= now)) {
        unsigned short elapsed;
        if (now < 0x5555 && stamp > 0xAAAA)
            elapsed = now - stamp - 1;
        else
            elapsed = now - stamp;
        if (elapsed > (unsigned short)((g_pal50Hz == 0) * 2 + 10)) {
            m_keepAliveSentStamp = now;
            int n = g_netSession.m_numPlayers;
            for (int i = 0; i < n; i++) {
                if (g_netSession.m_players[i])
                    g_netSession.m_players[i]->PostTick();
            }
        }
    }
}

// FUNCTION: 0x000fcc90
// True while the last stamp is at most 60 frames (72 at 60 Hz) old. `b` chooses between two limits that are equal in the
// original too. The result must be one bool set in both arms.
bool CNetSession::IsHostAvailable(bool b)
{
    unsigned short now = (unsigned short)g_netClock;
    if (now == 0xFFFF)
        now = 0;
    unsigned short stamp = m_hostHeardStamp;
    if (stamp < 0x5555 && now > 0xAAAA)
        return true;
    if (!(now < 0x5555 && stamp > 0xAAAA) && stamp > now)
        return true;
    unsigned short limit;
    if (b)
        limit = g_pal50Hz ? 60 : 72;
    else
        limit = g_pal50Hz ? 60 : 72;
    bool late;
    if (now < 0x5555 && stamp > 0xAAAA)
        late = (unsigned short)(now - stamp - 1) <= limit;
    else
        late = (unsigned short)(now - stamp) <= limit;
    return late;
}

// FUNCTION: 0x000fcd00
bool CNetSession::IsLastRanked()
{
    int id;
    if (m_isHost)
        id = m_hostPlayerId;
    else
        id = m_lobby.GetHostPlayerId();
    int i = 0;
    do {
        if (m_rankOrder[i] == id)
            break;
        i++;
    } while (i < NET_MAX_PLAYERS);
    if (i + 1 == NET_MAX_PLAYERS)
        return true;
    if (m_rankOrder[i + 1] == -1)
        return true;
    return false;
}

#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759

// FUNCTION: 0x000fcd60
// Host change: stamps the clock, re-registers the pair table (or restarts the sync) around
// the new host id, and tells the active screen's listener (slot 32) about the old and new host.
void CNetSession::SetNewHost(int newHostId)
{
    unsigned short clockStamp = (unsigned short)g_netClock;
    if (clockStamp == 0xFFFF)
        clockStamp = 0;
    m_hostHeardStamp = clockStamp;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    char *base = (char *)&g_netSession;
    if ((lobby->AmIInGame() || g_onlineStage) && IsSessionHost(lobby))
        ((CNetMsgPairTable *)(base + 0x30D90))->UnregisterAll();
    else
        ((SNetMsgPair *)(base + 0x30D10))->Unregister();
    int oldHostId = g_onlineStage ? g_netSession.m_hostPlayerId : lobby->GetHostPlayerId();
    m_hostPlayerId = newHostId;
    char *screen = g_activeScreen;                      // 0x4D5370, also named g_session (CSnapSession *)
    if (screen) {                                       // (reloaded after the host-id store: escaped in the driver)
        void *listener = *(void **)(screen + 0x1B8);
        if (listener)
            ((SListenerSlot32View *)listener)->HostChanged(oldHostId, newHostId);
    }
    if ((lobby->AmIInGame() || g_onlineStage) && IsSessionHost(lobby))
        ((CNetMsgPairTable *)(base + 0x30D90))->RegisterAll();
    else
        ((CNetClockSync *)(base + 0x30D10))->Start();
}

// Eight player ids copied as one block (rep movsd).
struct SNetIdBlock
{
    int ids[NET_MAX_PLAYERS];
};

// 0x1B7E70 expanded in place (the game inlines it here; the out-of-line copy is in online/netpeers).
static __forceinline CNetPlayer *FindPlayerInline(CNetSession *s, int id)
{
    if (id == s->m_localPlayerId)
        return 0;
    for (int i = 0; i < s->m_numPlayers; i++)
        if (s->m_players[i] && s->m_players[i]->id == id)
            return s->m_players[i];
    return 0;
}

// True if `a` stands before `b` in the session's rank order (false if neither is listed).
static __forceinline bool RankedBefore(CNetSession *s, int a, int b)
{
    for (int i = 0; i < NET_MAX_PLAYERS; i++) {
        if (s->m_rankOrder[i] == a)
            return true;
        if (s->m_rankOrder[i] == b)
            return false;
    }
    return false;
}

// The next player after `refId` in rank order that is still in the session (or the local player).
static __forceinline int NextRanked(CNetSession *s, int refId)
{
    int local = s->m_localPlayerId;
    if (s->IsLastRanked())
        return local;
    int j;
    for (j = 0; j < NET_MAX_PLAYERS; j++)
        if (s->m_rankOrder[j] == refId)
            break;
    for (j++; j < NET_MAX_PLAYERS; j++) {
        int id = s->m_rankOrder[j];
        if (id == local)
            break;
        if (FindPlayerInline(s, id))
            break;
    }
    return s->m_rankOrder[j];
}

// The low half of the network clock; 0xFFFF means "no stamp" and is skipped.
static __forceinline unsigned short NetClock16()
{
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xFFFF)
        clock = 0;
    return clock;
}

static __forceinline void QueueOrderMsg(CNetMsgHeader *msg, unsigned short clock)
{
    if (msg->flags & NETMSG_STALE)
        msg->flags &= ~NETMSG_STALE;
    msg->type = 0x10;
    msg->stamp = clock;
    msg->flags |= NETMSG_PENDING;
}

// Queues the order message (a player id and a list of eight ids) unless one is still waiting.
static __forceinline void SendOrder(CNetPlayer *p, int first, const SNetIdBlock &list)
{
    if (p->m_orderMsg.flags & NETMSG_PENDING)
        return;
    p->m_orderFirst = first;
    int *dst = p->m_orderIds;                           // indexing the member itself changes the store order
    for (int i = 0; i < NET_MAX_PLAYERS; i++)
        dst[i] = list.ids[i];
    QueueOrderMsg(&p->m_orderMsg, NetClock16());
}

// FUNCTION: 0x000fce80
// Collects the rank votes and order messages the players sent: works out which of the two newest
// ranks wins, forwards the id list to every player that is not in it, and falls back to the next
// player in rank order when nobody reported.
void CNetSession::UpdateHostKeepAlive(bool b)
{
    bool notified = false;
    if (m_restartHostTimeout) {
        unsigned short t = (unsigned short)g_netClock;
        if (t == 0xFFFF)
            t = 0;
        m_restartHostTimeout = false;
        t += g_pal50Hz ? 500 : 600;
        m_hostHeardStamp = t;
        if (t == 0xFFFF)
            m_hostHeardStamp = 0;
    }
    int hostId;
    if (m_isHost)
        hostId = m_hostPlayerId;
    else
        hostId = m_lobby.GetHostPlayerId();
    CNetPlayer *hostPlayer = FindPlayerInline(this, hostId);
    int refId = hostPlayer ? hostPlayer->id : m_localPlayerId;
    int i;
    int candA = -1;
    int candB = -1;
    SNetIdBlock grid;
    SNetIdBlock copy;
    for (i = 0; i < m_numPlayers; i++) {
        CNetPlayer *p = m_players[i];
        if (!p)
            continue;
        int first;
        if (p->m_voteMsg.flags & NETMSG_PENDING) {
            first = p->m_voteId;
            p->m_voteMsg.flags &= ~NETMSG_PENDING;
            m_hostHeardStamp = NetClock16();
            if (!RankedBefore(this, first, refId) && (candA == -1 || !RankedBefore(this, first, candA)))
                candA = first;
        }
        if (p->TakeGrid(&first, grid.ids) && first != refId) {
            if (candB == -1 || !RankedBefore(this, first, candB)) {
                candB = first;
                copy = grid;
                for (int j = 0; j < NET_MAX_PLAYERS; j++) {
                    if (copy.ids[j] == -1) {
                        copy.ids[j] = p->id;
                        break;
                    }
                }
            }
        }
    }
    if (candB != -1) {
        for (i = 0; i < m_numPlayers; i++) {
            CNetPlayer *p = m_players[i];
            if (!p)
                continue;
            int j;
            for (j = 0; j < NET_MAX_PLAYERS; j++)
                if (grid.ids[j] == p->id)
                    break;
            if (j == NET_MAX_PLAYERS)
                SendOrder(p, candB, copy);
        }
    }
    if (candA != -1 || candB != -1) {
        int sel;
        if (candA == -1)
            sel = candB;
        else if (candB == -1)
            sel = candA;
        else
            sel = !RankedBefore(this, candA, candB) ? candA : candB;
        if (!RankedBefore(this, sel, refId)) {
            notified = true;
            SetNewHost(sel);
        }
    }
    if (hostPlayer) {
        if (!notified && !IsHostAvailable(b)) {
            int target = NextRanked(this, refId);
            SNetIdBlock none;
            memset(&none, 0xFF, sizeof(none));          // every id -1 (free)
            for (i = 0; i < m_numPlayers; i++) {
                CNetPlayer *p = g_netSession.m_players[i];
                if (p)
                    SendOrder(p, target, none);
            }
            SetNewHost(target);
        }
    } else {
        SendHostKeepAlive();
    }
}

// FUNCTION: 0x000fd400 (g_netClock32 must escape in the driver: the game loads it after the two stores)
void CNetSession::ResetNumFramesDropped()
{
    m_countFramesDropped = true;
    m_numFramesDropped = 0;
    m_frameClockOffset = NetClockDelta((unsigned)g_netClock, (unsigned)g_graphicsManager.m_netClock);
}

bool LobbyPlayerCallback(const char *name, int id, bool joined, int v4, int v5, unsigned flags,
                         const char *text, bool refresh, CNetSession *session);

#ifdef B3_WHOLE_PROGRAM
// The online screens name the two lobby callbacks NetSessionLobbyCallbackA / B (frontend/online/onlinefe.h says why).
#pragma comment(linker, "/alternatename:?NetSessionLobbyCallbackA@@YAXPAX@Z=?PlayerListChangedCallback@@YA_NPAXPAUCNetSession@@@Z")
#pragma comment(linker, "/alternatename:?NetSessionLobbyCallbackB@@YAXPAX@Z=?NotifyLobbyEvent@@YA_NHPAUCNetSession@@@Z")
// Two EA library functions with empty bodies, folded onto 0x20CD0 (app/paddriving.cpp).
#pragma comment(linker, "/alternatename:?Crt_NullSub20CD0@@YAXPAX@Z=?NullFunction@@YAXXZ")
#pragma comment(linker, "/alternatename:?LobbyEventTrace@@YAXPAULobbyApiRefT@@PBUSLobbyEvent@@@Z=?NullFunction@@YAXXZ")
#endif

// Copies a C string (the original's inlined strcpy loop).
static __forceinline void CopyText(char *dst, const char *src)
{
    char *s = (char *)src;
    int off = dst - s;
    char c;
    do {
        c = *s;
        s[off] = c;
        s++;
    } while (c != 0);
}

// FUNCTION: 0x000fd490
// (formerly not matching:  register homes and address folding: the game keeps the session (arg 9) in EBP and the strcpy destinations as `lea edx,[ebp+K]; sub edx,src`, ours keeps it in EDI and adds K after the subtraction; the flags bits compile with the right operations; tried: index-form and pointer-difference copy loops, byte-3 read through &flags, !(flags & 1) vs == 0)
// Lobby callback for a player entering the room (9 stack arguments, address-taken: the 0xFD6B0 listener).
// `isLocal`: the local player (fills the session's own record at +0x9A18); otherwise a remote player (takes
// a pending player for `playerId`, fills its record at +0x4B8 and remembers the name in the recent list).
// Then, when `refreshHost`, re-derives the host id and marks the session as in a game if we own it.
bool LobbyPlayerCallback(const char *playerName, int playerId, bool isLocal, int stat0, int stat1, unsigned flags,
                         const char *address, bool refreshHost, CNetSession *session)
{
    char *self = (char *)session;
    if (isLocal) {
        session->ParseLobbyAddress();
        session->m_numPlayers++;
        session->m_localPlayerId = playerId;
        g_netSession.SetGameID(g_netSession.m_lobby.m_userId);
        g_netSession.m_active = true;
        *(int *)(self + 0x9A44) = playerId;
        strcpy(self + 0x9A28, address);
        *(int *)(self + 0x9A40) = *((unsigned char *)&flags + 3);
        strcpy(self + 0x9A18, playerName);
        self[0x9A48] = 0;
        *(int *)(self + 0x9A38) = stat0;
        *(int *)(self + 0x9A3C) = stat1;
        self[0x9A49] = (flags & 1) == 1;
        self[0x9A4A] = (flags & 2) == 2;
    } else {
        session->RegisterPlayer(playerId, (int)address, 1000, 0);
        char *rec = (char *)session->FindPlayer(playerId);
        *(int *)(rec + 0x4E4) = playerId;
        strcpy(rec + 0x4C8, address);
        *(int *)(rec + 0x4E0) = *((unsigned char *)&flags + 3);
        strcpy(rec + 0x4B8, playerName);
        *(int *)(rec + 0x4D8) = stat0;
        *(int *)(rec + 0x4DC) = stat1;
        rec[0x4E8] = 0;
        rec[0x4E9] = (flags & 1) == 1;
        rec[0x4EA] = (flags & 2) == 2;
        ((CRecentPlayers *)(self + 0x9970))->Add(playerName);
    }
    (*(int *)(self + 0x30D9C))++;
    if (refreshHost) {
        session->FinalisePlayerList();
        session->m_hostPlayerId = session->m_isHost ? session->m_hostPlayerId : session->m_lobby.GetHostPlayerId();
        if (session->IsGameOwner())
            self[0x9A56] = 1;
    }
    return true;
}


// FUNCTION: 0x000fd660
bool CNetSession::IsGameOwner()
{
    if (!m_lobby.AmIInGame() && !m_isHost)
        return false;
    if (m_onlineMenus)
        return m_lobby.IsGameOwner();
    if (m_hostPlayerId == m_localPlayerId)
        return true;
    return false;
}

// FUNCTION: 0x000fd6b0
// Drops every player (their pointers move to the previous-players list at +0x50) and asks the lobby
// (slot 19) to start listening for the host's player list, with the callback below.
void CNetSession::RebuildPlayerList()
{
    *(int *)(((char *)(char *)this) + 0x30D9C) = 0;
    ResetMessages();
    *(int *)(((char *)(char *)this) + 0x70) = 0;
    for (int i = 0; i < m_numPlayers; i++) {
        *(CNetPlayer * *)(((char *)(char *)this) + 0x50 + i * 4) = m_players[i];
        (*(int *)(((char *)(char *)this) + 0x70))++;
        m_players[i] = 0;
    }
    ((char *)(char *)this)[5] = m_numPlayers = 0;
    ((SLobbySlot19View *)(&m_lobby))->Start(0, -1, 0, 100, LobbyPlayerCallback, this);
}

// FUNCTION: 0x000fd710
// Lobby callback (cdecl; the user pointer is the session): restarts the player listening.
bool PlayerListChangedCallback(void *, CNetSession *session)
{
    session->RebuildPlayerList();
    return true;
}

// FUNCTION: 0x000fd720
bool NotifyLobbyEvent(int value, CNetSession *session)
{
    CONV_STACK(session);
    if (g_activeScreen == (char *)&g_frontEnd) {
        session->ClearAllPlayers();
        if (g_menuFlow.m_current)
            g_menuFlow.m_current->OnMessage(5, g_menuFlow.m_context, 0x28, value);
    }
    return true;
}

// FUNCTION: 0x000fd760
void CNetSession::ParseLobbyAddress()
{
    char text[16];
    int i = 0;
    char c;
    do {
        c = g_lobbyAddrText[i];
        text[i] = c;
        i++;
    } while (c != 0);
    int a, b, c2, d;
    sscanf(text, "%d.%d.%d.%d", &a, &b, &c2, &d);
    g_lobbyAddr = ((a * 256 + b) * 256 + c2) * 256 + d;
    m_lobbyAddressParsed = 1;
}

// CRT/RW library code (non-LTCG) used by the lobby peer sync below.
void *__cdecl Crt_2147A0(void *entry, int a, int b, int c);     // 0x002147A0
int __cdecl Crt_214910(void *blk, int *outA, int *outB);        // 0x00214910
void __cdecl Crt_214840(void *blk, int ms, void *entry);        // 0x00214840
void __cdecl Crt_NullSub20CD0(void *blk);                       // 0x00020CD0 (ICF'd empty function)
#define g_audioTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
#define g_inLobbyGame IN_OBJECT(g_netSession, 0x939c, bool *)  // 0x0057BD1C lobby client +0x20: in a game

// The player record's address part (the SetAddress body is src/net/ipaddress.cpp's).
struct CNetPlayerAddr
{
    char     pad[0x14];
    char     addrText[16];      // +0x14 "a.b.c.d"
    unsigned addr;              // +0x24 host order

    void SetAddress(unsigned int ip);
};

// Queues a reliable message of the given type, stamped with the network clock (0xFFFF is not skipped here).
static __forceinline void QueueReliableMsg(CNetMsgHeader *m, char type)
{
    if (m->flags & NETMSG_STALE)
        m->flags &= ~NETMSG_STALE;
    m->reliable = 1;
    m->type = type;
    m->stamp = (unsigned short)g_netClock;
    m->flags |= NETMSG_PENDING;
}

// FUNCTION: 0x000fd830 ProcessNATData
// (The message header must be filled by the inline helper, and the 15 s test must read `dt < 15.0f`.)
// Lobby peer sync, once a frame: while no voice peer is being resolved it
// looks for a player still at state 0 (+0x4F0), asks the lobby's list entry for it through the
// +0x30E1C block and waits (state 1); when the block reports an address the player gets it (state 2) and
// the voice peer is connected, otherwise (or after 15 s) the player is failed (state 4).
#define g_padTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200

// FUNCTION: 0x000fdac0
// Clears the players' flags (+0x5D4, +0x4F0), resets the 8 peer slots at +0x4E0 (0x90 bytes each) and the
// parsed-address state, and frees the block at +0x30E1C.
void CNetSession::ResetNATStatusData()
{
    char *self = (char *)this;
    for (int i = 0; i < m_numPlayers; i++) {
        CNetPlayer *p = m_players[i];
        if (p) {
            p->m_inGame = 0;
            p->m_lookupState = 0;
        }
    }
    SPeerSlot *slot = (SPeerSlot *)(self + 0x4E0);
    for (int n = 8; n != 0; n--, slot++)
        slot->Reset(-1);
    void *block = *(void **)(self + 0x30E1C);
    m_lobbyAddressParsed = 0;
    m_9A58 = 0xFFFF;
    if (block) {
        Crt_214820(block);
        *(void **)(self + 0x30E1C) = 0;
    }
}
void NullFunction();
void __stdcall ProcessNATData(CNetSession *sess)
{
    float now = g_padTime;
    int outA, outB;
    if (sess->m_lobbyAddressParsed == 0)
        return;
    if (*(void **)((char *)sess + 0x30E1C) == 0) {
        if (!g_inLobbyGame)
            return;
        CLobbyClient *l = &sess->m_lobby;
        int hostId = l->GetHostPlayerId();
        if (hostId == -1)
            return;
        void *entry = l->FindListEntry(hostId);
        *(void **)((char *)sess + 0x30E1C) = Crt_2147A0(entry, 0, 0, 0);
        *(int *)((char *)sess + 0x30E20) = -1;
    }
    if (*(int *)((char *)sess + 0x30E20) != -1) {
        void *blk = *(void **)((char *)sess + 0x30E1C);
        Crt_NullSub20CD0(blk);
        int r = Crt_214910(*(void **)((char *)sess + 0x30E1C), &outA, &outB);
        if (r == 0)
            return;
        CNetPlayer *p = g_netSession.FindPlayer(*(int *)((char *)sess + 0x30E20));
        int state = p ? p->m_lookupState : 0;
        if (state == 1) {
            if (r > 0) {
                char *pb = (char *)p;
                p->m_lookupState = 2;
                ((CNetPlayerAddr *)p)->SetAddress(outA);
                *(int *)(pb + 0x28) = outB;
                QueueReliableMsg((CNetMsgHeader *)(pb + 0x5C0), 6);
                *(float *)(pb + 0x5D0) = now;
                ((CNetComms *)((char *)sess + 0xFAC))->ConnectVoicePeer(p->id, pb + 0x14);
            } else {
                p->m_lookupState = 4;
            }
        }
        *(int *)((char *)sess + 0x30E20) = -1;
        *(float *)((char *)sess + 0x30E24) = now;
    }
    for (int k = 0; k < g_netSession.m_numPlayers; k++) {
        CNetPlayer *p = g_netSession.m_players[k];
        if (p && *(int *)((char *)sess + 0x30E20) == -1 && p->m_lookupState == 0) {
            void *entry = g_netSession.m_lobby.FindListEntry(p->id);
            if (entry) {
                Crt_214840(*(void **)((char *)sess + 0x30E1C), 1000, entry);
                p->m_lookupState = 1;
                *(int *)((char *)sess + 0x30E20) = p->id;
                *(float *)((char *)sess + 0x30E24) = 15.0f;
                return;
            }
        }
    }
    const float dt = now - *(float *)((char *)sess + 0x30E24);
    if (dt < 15.0f)
        return;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p && p->m_lookupState == 2)
            p->m_lookupState = 4;
    }
}

// ==== data this file owns (values and order from the XBE) ====
char g_playerMsgBuffer[0x8000];                            // 0x00468928
char g_linkRecvBuffer[0x8000];                            // 0x00470928
int g_netClock = 0;                                      // 0x004A1D84 (game/gameobj.cpp counts it)
extern unsigned g_dnasError;
unsigned g_dnasError = 0;                                // 0x004A1D88 (frontend/screens/awarddebug.cpp shows it)
#define g_netResults IN_OBJECT(g_netSession, 0x30800, char (*)[640])  // 0x005A3180
#define g_numNetResults IN_OBJECT(g_netSession, 0x30a80, int *)  // 0x005A3400
#define g_sessionClock IN_OBJECT(g_netSession, 0x30d98, float *)  // 0x005A3718
#define g_hostPlayerId IN_OBJECT(g_netSession, 0x30dc0, int *)  // 0x005A3740
#define g_netConnecting IN_OBJECT(g_netSession, 0x30dc9, bool *)  // 0x005A3749
#define g_netClockBase IN_OBJECT(g_netSession, 0x30de0, int *)  // 0x005A3760
#define g_netStartTime IN_OBJECT(g_netSession, 0x30de4, float *)  // 0x005A3764
#define g_netStartOwner IN_OBJECT(g_netSession, 0x30de8, int *)  // 0x005A3768
#define g_netStartReceived IN_OBJECT(g_netSession, 0x30dec, bool *)  // 0x005A376C
// ==== end of data ====

// The session of an online game (g_netSession, 0x572980): who takes part, the per-frame service of the network and the
// voices, who becomes the host when the host is gone, and connecting to the other players.
//
// How the consoles play together, and where it stands:
//   A lobby server on the internet brings the players together (cg1/online/lobbyclient.cpp) and is not needed during an event.
//     It names the players (LobbyPlayerCallback), whose addresses are then looked up (ProcessNATData). From there on every
//     console sends its messages straight to every other one.
//   Each other player has a CNetPlayer with the messages to and from him (net/networkplayer.cpp). Once a frame Update takes in
//     what has come and PostUpdate sends what waits. The sending, the receipts and the repeats are in cg1/online/netpeers.cpp.
//   Before an event the clients set their session clock by the host's (cg1/online/netclock.cpp) and greet him; the host then
//     names the time at which all begin (gamemodes/onlinemode.cpp, eventhandlers.cpp).
//   During the event each console moves its own car and sends its pose twelve times a second (at 60 Hz), except in the Crash
//     Party, where they take turns. Nobody's game is the true one: takedowns and contacts are told by the console where they
//     happened.
//   The host only looks after the start and the order of rounds. If he falls silent, the next in m_rankOrder takes over.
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
#include "net/netsession.h"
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

extern bool g_pal50Hz;                                  // 0x0045B9C0 (input/options.h)
#define g_lobbyAddrText IN_OBJECT(g_netSession, 0x9778, char (*)[])  // 0x0057C0F8
#define g_lobbyAddr IN_OBJECT(g_netSession, 0xa5c, unsigned *)  // 0x005733DC
// ONLY-MATCHING: this array makes the compiler believe that others may change g_session, so that it reads 0x4D5370 again
// after the host-id store (SetNewHost), as the game does. The linker drops it (/OPT:REF).
__declspec(selectany) void *volatile g_linkEscapeNetScreen[] = { &g_session };

#include "cg1/xnetlink.h"
#include "cg1/netconn.h"
#include "net/netmsg.h"
#include "net/networkplayer.h"
#include "app/stagebase.h"              // CStageBase::mode

#include "cg1/netclock.h"

// FUNCTION: 0x000fc300
bool CNetPlayer::PostHostKeepAlive()
{
    unsigned char f = m_keepAliveMsg.flags;
    if (!(f & NETMSG_PENDING)) {
        m_keepAliveHostId = g_netSession.m_localPlayerId;
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xFFFF)
            clock = 0;
        if (f & NETMSG_STALE)
            m_keepAliveMsg.flags = f & ~NETMSG_STALE;
        m_keepAliveMsg.type = NETMSGTYPE_KEEP_ALIVE;
        m_keepAliveMsg.stamp = clock;
        m_keepAliveMsg.flags |= NETMSG_PENDING;
    }
    return true;
}

// FUNCTION: 0x000fc360
// Takes the player's message about a new host, if one has arrived: whom he names, and which players know it already.
bool CNetPlayer::TakeNewHost(int *hostId, int *toldIds)
{
    if (m_newHostMsgIn.flags & NETMSG_PENDING) {
        *hostId = m_newHostInId;
        toldIds[0] = m_newHostInToldIds[0];
        toldIds[1] = m_newHostInToldIds[1];
        toldIds[2] = m_newHostInToldIds[2];
        toldIds[3] = m_newHostInToldIds[3];
        toldIds[4] = m_newHostInToldIds[4];
        toldIds[5] = m_newHostInToldIds[5];
        toldIds[6] = m_newHostInToldIds[6];
        toldIds[7] = m_newHostInToldIds[7];
        m_newHostMsgIn.flags &= ~NETMSG_PENDING;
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

class __single_inheritance Unk;
struct SEmptyRecord { SEmptyRecord *EmptyConstructor(); };          // as in world/entitymgr.h
// 0x00011000: the compiler's own helper for arrays of objects (??_H); runs the constructor over `count` elements of `stride` bytes.
void __stdcall ConstructArray(Unk *base, int stride, int count, void (Unk::*constructor)());

// Stands for one of the 24 poses of crashed traffic cars in a player record (CNetPlayer::m_trafficPoses, 0xC0 bytes each); its
// constructor 0x1A9C40 only returns this.
struct STrafficPoseCtor
{
    char b[0xC0];
    STrafficPoseCtor();
    ~STrafficPoseCtor();
};
__declspec(noinline) STrafficPoseCtor::STrafficPoseCtor() { }

// FUNCTION: 0x000fc3d0 ??0CNetSession@@QAE@XZ
// Constructs the Xbox Live link (+0x92A8) and the lobby client (+0x937C) in front of the body, then each of the 8 player
// records (+0x9A60, 0x4DB0 bytes) with its 24 traffic poses (+0x3B70). The records are not members in our header, so
// their loop is written out. This is why the vtables 0x3AC7CC, 0x3AC6F8 and 0x3AC6E8 belong to this file.
CNetSession::CNetSession()
{
    CNetPlayer *rec = m_playerPool;
    for (int n = 8; n != 0; n--) {
        ((CB3NetworkPlayer *)rec)->CB3NetworkPlayer::CB3NetworkPlayer();
        ConstructArray((Unk *)rec->m_trafficPoses, 0xC0, 0x18, (void (Unk::*)())&SEmptyRecord::EmptyConstructor);
        rec++;
    }
}

// Constructed by the start-up function 0x2B7CD0.
CNetSession g_netSession;                                // 0x00572980

extern char _gacNetReliableMsgBuffer[0x8000];               // 0x00468928 (the 32 messages of m_out, 0x400 bytes each)
extern char _gacNetAdapterMessageBuffer[0x8000];                // 0x00470928 (the Xbox Live link's buffer)
extern void (*g_netTypeHook)(int);                  // 0x004A1EC0
bool IsGameDataMsgType(int type);                   // 0x000FED70
bool ConnectionDropped(int unused, CNetSession *session);  // 0x000FE5F0

// FUNCTION: 0x000fc420
// Resets the net session: clears the link and its buffers, constructs the 8 player records and
// the list of pointers to them, then initialises the lobby client, message tables and session state.
void CNetSession::Construct()
{
    char *self = (char *)this;
    m_quitting = false;
    CXNetLink *link = &m_link;
    link->Reset();
    link->m_recvBuf = _gacNetAdapterMessageBuffer;
    link->m_recvBufSize = 0x8000;
    link->m_recvSize = 0x400;
    CNetPlayer **playerList = m_allPlayers;
    CNetPlayer *playerRec = m_playerPool;
    for (int remaining = 8; remaining != 0; remaining--) {
        playerRec->Construct((int)this, (int)(self + 0xFAC));
        *playerList++ = playerRec;
        playerRec++;
    }
    ConstructManager((const int *)m_allPlayers, (int)_gacNetReliableMsgBuffer, 0x8000, 0x400, 8);
    CLobbyClient *lobby = &m_lobby;
    lobby->Construct(8);
    ((SNetMsgPair *)(self + 0x30D10))->Init(this);
    ((CNetMsgPairTable *)(self + 0x30D90))->Init((SNetMsgPair *)(self + 0x30A90), this, 8);
    m_connecting = false;
    m_30DCA = false;
    m_prepareStep = LOADSTEP_BEGIN;
    m_lobby.RegisterServerDisconnectCallback((int)ConnectionDropped, (int)this);
    m_30DCC = false;
    m_30E08 = 0;
    m_30E02 = false;
    m_30E03 = false;
    m_lookup = 0;
    m_liveWarningShown = false;
    m_30E18 = 0x3C;
    m_lookupPlayerId = -1;
    g_netTypeHook = (void (*)(int))IsGameDataMsgType;
}

// FUNCTION: 0x000fc5d0
// Steps the session's start: brings up the connection to the internet if `online`, waits for it, then clears the clock, the
// lobby's state and the players. Returns true when the caller can move on.
bool CNetSession::Prepare(int online)
{
    char *self = (char *)this;
    switch (m_prepareStep) {
    case LOADSTEP_BEGIN:
        if ((char)online) {
            m_connecting = true;
            int linkStatus = m_link.UpInterface();
            if (linkStatus == XNETLINK_BUSY)
                return false;
            if (linkStatus == XNETLINK_READY) {
                m_link.m_connected = true;
                m_prepareStep = linkStatus;           // NETPREP_WAIT_LINK, the same number
            } else {
                m_connecting = false;
                m_prepareStep = LOADSTEP_BEGIN;
                return true;
            }
        } else {
            m_prepareStep = NETPREP_NO_LINK;
            return false;
        }
        // fall through
    case NETPREP_WAIT_LINK: {
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xFFFF)
            clock = 0;
        NetConnIdle();
        m_link.m_pollClock = clock;
        int linkStatus = m_link.m_status;
        if (linkStatus == XNETLINK_BUSY)
            return false;
        m_connecting = false;
        if (linkStatus == XNETLINK_FAILED) {
            m_prepareStep = linkStatus;               // NETPREP_NO_LINK, the same number
            return true;
        }
    }
        // fall through
    case NETPREP_NO_LINK:
        m_30E08 = 9;
        m_prepareStep = NETPREP_RESET;
        // fall through
    default:
        m_sessionClock = 0.0f;
        ResetForNewEvent();
        {
            char *recent = self + 0x9970;           // the CRecentPlayers: its count and the first letter of each name
            m_becameOwner = false;
            recent[0xA0] = 0;
            for (int i = 0; i < 10; i++)
                recent[i * 0x10] = 0;
        }
        ResetNATStatusData();
        m_countFramesDropped = false;
        m_numResults = 0;
        m_launchHostId = -1;
        m_prepareStep = LOADSTEP_READY;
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

// Set to 50 in every frame; no reader found.
float _grXOffset;                                       // 0x00478928
float _grYOffset;                                       // 0x00468924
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
    // MATCH_VOLATILE: the game loads m_status after NetConnIdle although Update drops the result; with a plain
    // read the load is removed (0xFC710).
    link->m_pollClock = clock;
    int status = *(MATCH_VOLATILE int *)&link->m_status;
    return status;
}

// (The game reads the link's status here without using it; the volatile read behind the time stamp must stay.)
// FUNCTION: 0x000fc710 ?Update@CNetSession@@
// Per-frame session service; everything happens only once Prepare is done: the voice route
// follows the headset (no headset: the TV speakers, headset back: the headset unless the player chose otherwise),
// the count of dropped frames (+0x30DD4), the receive pump, the player ticks, the lobby client's
// update, the buddy API's flush and the headset presence, and the search for the players' addresses (0xFD830).
void CNetSession::Update()
{
    static const float kNetDefaultRange = 50.0f;        // 0x003B16B8; must be a name of the function, not of the file
    if (m_prepareStep != LOADSTEP_READY)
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
    _grXOffset = kNetDefaultRange;
    _grYOffset = kNetDefaultRange;
    m_sessionClock += g_timeStep;
    if (m_countFramesDropped)
        m_numFramesDropped = m_frameClockOffset - NetClockDelta((unsigned)g_netClock, g_graphicsManager.m_netClock);
    else
        m_numFramesDropped = 0;
    unsigned short stamp = (unsigned short)g_netClock;
    if (stamp == 0xFFFF)
        stamp = 0;
    m_lastUpdateClock = stamp;
    if (m_managerStep == LOADSTEP_READY)
        ReceiveMessages();
    NetLinkPoll(&m_link);
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i])
            m_players[i]->UpdateReceive();
    m_lobby.Update();
    CBuddyClient *buddy = (CBuddyClient *)m_buddies;
    if (buddy->m_created && buddy->m_ref) {
        BuddyApiFlush(buddy->m_ref);
        BuddyApiUpdate(buddy->m_ref);
    }
    VoipRefT *v = m_voip;
    if (v) {
        int hs;                                     // must be written in both arms
        if ((char)VoipLocal(v) & 0x40)
            hs = 1;
        else
            hs = 0;
        if (g_buddyClient.m_hasHeadset != hs) {
            g_buddyClient.m_hasHeadset = hs;
            if (g_buddyClient.m_ref)
                BuddyApiSetPresence(g_buddyClient.m_ref, hs);
        }
    }
    ProcessNATData(this);
}

// FUNCTION: 0x000fc990
void CNetSession::PostUpdate()
{
    if (m_prepareStep == LOADSTEP_READY) {
        for (int i = 0; i < m_numPlayers; i++) {
            if (m_players[i])
                m_players[i]->SendCarPose();
        }
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xFFFF)
            clock = 0;
        if (m_managerStep == LOADSTEP_READY) {
            m_lastUpdateClock = clock;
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

// EA's library, called with plain pointers: the end of the voice chat and of an address look-up.
void __cdecl VoipShutdown(void *voip);                    // 0x002425D0
void __cdecl SocketLookupFree(void *lookup);                  // 0x00214820

// FUNCTION: 0x000fc9f0
// Tears the session down: ends the voice chat and the address look-up, resets the players, closes the peer
// link (retrying until it closes, with a wait for the GPU after every try), destroys the buddy client, releases the lobby
// client and the Xbox Live link and returns to LOADSTEP_BEGIN.
void CNetSession::Release()
{
    char *base = (char *)this;
    void **pVoip = (void **)&m_voip;
    void **pProbe = &m_lookup;
    VoipShutdown(*pVoip);
    *pVoip = 0;
    if (*pProbe) {
        SocketLookupFree(*pProbe);
        *pProbe = 0;
    }
    for (int i = 0; i < m_numPlayers; i++) {
        CB3NetworkPlayer *player = (CB3NetworkPlayer *)m_players[i];
        if (player)
            player->Reset();
    }
    bool linkClosed;
    do {
        m_transport = 0;
        m_ackHook = 0;
        if (!m_natDataManager.Release()) {
            linkClosed = false;
        } else {
            m_managerStep = LOADSTEP_RELEASED;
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
    ((CNetTransport *)&m_link)->Release();
    m_30E08 = 0;
    m_30E0C = 0;
    m_30E02 = false;
    m_30E03 = false;
    m_prepareStep = LOADSTEP_BEGIN;
}

// FUNCTION: 0x000fcb30
// Clears every player record's slot count, then drops the message types 3 and 2 (talk control and voice), which find nothing
// any more as the count is 0 already; then resets the player tables.
void CNetSession::Destruct()
{
    for (int i = 0; i < 8; i++) {
        CNetPlayer *player = &m_playerPool[i];
        int headset = player->m_headset;
        player->m_numMsgSlots = 0;
        player->m_session = 0;
        if (headset) {
            UnRegisterMessageType(player, NETMSGTYPE_HEADSET);
            UnRegisterMessageType(player, NETMSGTYPE_VOICE);
        }
    }
    DestructManager();
}

// FUNCTION: 0x000fcb90
// Starts to match the consoles' clocks for an event: the owner of the game registers its table of clock messages anew, the
// others release their pair at +0x30D10 and start to ask again. The wait for the host starts anew too.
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
// Tells every player that the host is still there, when more than 10 frames (12 at 60 Hz) have passed since the last time. The
// frame counter is 16 bits wide, hence the tests for its wrap-around.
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
                    g_netSession.m_players[i]->PostHostKeepAlive();
            }
        }
    }
}

// FUNCTION: 0x000fcc90
// True while the host was last heard at most 60 frames (72 at 60 Hz) ago. `b` chooses between two limits that are equal in the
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
    bool inTime;
    if (now < 0x5555 && stamp > 0xAAAA)
        inTime = (unsigned short)(now - stamp - 1) <= limit;
    else
        inTime = (unsigned short)(now - stamp) <= limit;
    return inTime;
}

// FUNCTION: 0x000fcd00
// True when nobody stands behind the host in the rank order, so that no other player can take over from him.
bool CNetSession::IsLastRanked()
{
    int id;
    if (m_onlineStage)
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
// Makes a player the host: he counts as heard now, the clock messages change over (who becomes the host answers the others, who
// is not asks the new host), and the game mode is told about the old and the new host (OnGameOwnerChanged).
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
    CStageBase *stage = g_session;
    if (stage) {                                        // must be read after the host's id is stored (g_linkEscapeNetScreen above)
        CB3StageLogic *mode = stage->mode;
        if (mode)
            mode->OnGameOwnerChanged(oldHostId, newHostId);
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

// The next player after `refId` in rank order who is still in the session; the local player counts too, and is the answer when
// nobody stands behind the host.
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

static __forceinline void QueueNewHostMsg(CNetMsgHeader *msg, unsigned short clock)
{
    if (msg->flags & NETMSG_STALE)
        msg->flags &= ~NETMSG_STALE;
    msg->type = NETMSGTYPE_NEW_HOST;
    msg->stamp = clock;
    msg->flags |= NETMSG_PENDING;
}

// Queues the message that names a new host (its player id, and the ids of the players that were told) unless one is still waiting.
static __forceinline void SendNewHost(CNetPlayer *p, int newHostId, const SNetIdBlock &toldIds)
{
    if (p->m_newHostMsg.flags & NETMSG_PENDING)
        return;
    p->m_newHostId = newHostId;
    int *dst = p->m_newHostToldIds;                           // indexing the member itself changes the store order
    for (int i = 0; i < NET_MAX_PLAYERS; i++)
        dst[i] = toldIds.ids[i];
    QueueNewHostMsg(&p->m_newHostMsg, NetClock16());
}

// FUNCTION: 0x000fce80
// Keeps the game going when its host leaves: another player becomes the host.
// The duty passes down the rank order, so of two hosts named the one further down is the newer. Reads the hosts' keep-alive
// messages and the messages that name a new host, passes the latter on to every player that was not told yet, and takes the host
// further down of the two. When the host has been silent for too long, names the next player in rank order. If this console is
// the host, it sends its own keep-alive messages instead of watching for silence; it too gives way to a host further down.
void CNetSession::UpdateHostKeepAlive(bool b)
{
    bool notified = false;
    // At the start of an event the host has 10 seconds more: his last sign of life is set into the future.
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
    if (m_onlineStage)
        hostId = m_hostPlayerId;
    else
        hostId = m_lobby.GetHostPlayerId();
    CNetPlayer *hostPlayer = FindPlayerInline(this, hostId);
    int refId = hostPlayer ? hostPlayer->id : m_localPlayerId;
    int i;
    int aliveHost = -1;                 // the host furthest down the rank order that a keep-alive message names
    int namedHost = -1;                 // the one furthest down that a new-host message names
    SNetIdBlock lastToldIds;            // the players that know of the new host read last
    SNetIdBlock toldIds;                // the same for namedHost, and the one who told us
    for (i = 0; i < m_numPlayers; i++) {
        CNetPlayer *p = m_players[i];
        if (!p)
            continue;
        int newHost;
        if (p->m_keepAliveMsgIn.flags & NETMSG_PENDING) {
            newHost = p->m_keepAliveInHostId;
            p->m_keepAliveMsgIn.flags &= ~NETMSG_PENDING;
            m_hostHeardStamp = NetClock16();
            if (!RankedBefore(this, newHost, refId) && (aliveHost == -1 || !RankedBefore(this, newHost, aliveHost)))
                aliveHost = newHost;
        }
        if (p->TakeNewHost(&newHost, lastToldIds.ids) && newHost != refId) {
            if (namedHost == -1 || !RankedBefore(this, newHost, namedHost)) {
                namedHost = newHost;
                toldIds = lastToldIds;
                for (int j = 0; j < NET_MAX_PLAYERS; j++) {
                    if (toldIds.ids[j] == -1) {
                        toldIds.ids[j] = p->id;
                        break;
                    }
                }
            }
        }
    }
    // Pass it on. (Whom to leave out is taken from the message read last, which need not be the one that named this host.)
    if (namedHost != -1) {
        for (i = 0; i < m_numPlayers; i++) {
            CNetPlayer *p = m_players[i];
            if (!p)
                continue;
            int j;
            for (j = 0; j < NET_MAX_PLAYERS; j++)
                if (lastToldIds.ids[j] == p->id)
                    break;
            if (j == NET_MAX_PLAYERS)
                SendNewHost(p, namedHost, toldIds);
        }
    }
    // Take over the new host.
    if (aliveHost != -1 || namedHost != -1) {
        int newHost;
        if (aliveHost == -1)
            newHost = namedHost;
        else if (namedHost == -1)
            newHost = aliveHost;
        else
            newHost = !RankedBefore(this, aliveHost, namedHost) ? aliveHost : namedHost;
        if (!RankedBefore(this, newHost, refId)) {
            notified = true;
            SetNewHost(newHost);
        }
    }
    // Nothing from the host for too long: the next in rank order takes over, and every player is told.
    if (hostPlayer) {
        if (!notified && !IsHostAvailable(b)) {
            int target = NextRanked(this, refId);
            SNetIdBlock none;
            memset(&none, 0xFF, sizeof(none));          // every id -1 (free)
            for (i = 0; i < m_numPlayers; i++) {
                CNetPlayer *p = g_netSession.m_players[i];
                if (p)
                    SendNewHost(p, target, none);
            }
            SetNewHost(target);
        }
    } else {
        SendHostKeepAlive();
    }
}

// FUNCTION: 0x000fd400
// Counts dropped frames from now on: takes the difference between the network clock and the picture's clock as the zero.
void CNetSession::StartCountingDroppedFrames()
{
    m_countFramesDropped = true;
    m_numFramesDropped = 0;
    m_frameClockOffset = NetClockDelta((unsigned)g_netClock, (unsigned)g_graphicsManager.m_netClock);
}

bool LobbyPlayerCallback(const char *playerName, int playerId, bool isLocal, int vehicleIdLow, int vehicleIdHigh, unsigned flags,
                         const char *address, bool isLast, CNetSession *session);

#ifdef B3_WHOLE_PROGRAM
// The online screens name the two lobby callbacks NetSessionLobbyCallbackA / B (frontend/online/onlinefe.h says why).
#pragma comment(linker, "/alternatename:?NetSessionLobbyCallbackA@@YAXPAX@Z=?PlayerListChangedCallback@@YA_NPAXPAUCNetSession@@@Z")
#pragma comment(linker, "/alternatename:?NetSessionLobbyCallbackB@@YAXPAX@Z=?LeftGameCallback@@YA_NHPAUCNetSession@@@Z")
// Two EA library functions with empty bodies, folded onto 0x20CD0 (app/nullfunction.cpp).
#pragma comment(linker, "/alternatename:?OnNetBlockFreed@@YAXPAX@Z=?NullFunction@@YAXXZ")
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

// The lobby's flags for a player (`flags` of LobbyPlayerCallback) byte by byte.
struct SLobbyPlayerFlags
{
    unsigned char state;                // bit 0: on the lobby screen, bit 1: on the red team
    unsigned char pad01[2];
    unsigned char carColour;
};

// FUNCTION: 0x000fd490
// Lobby callback for each player in the lobby's list of the game (9 stack arguments, address-taken: passed at 0xFD6B0).
// `isLocal`: the local player (fills the session's own record at +0x9A18; his place in m_players stays empty); otherwise another
// player (registers `playerId`, fills the player's record at +0x4B8 and remembers the name in the recent list).
// With the last player the list is complete: finds out who the host is and notes whether that is us.
bool LobbyPlayerCallback(const char *playerName, int playerId, bool isLocal, int vehicleIdLow, int vehicleIdHigh, unsigned flags,
                         const char *address, bool isLast, CNetSession *session)
{
    char *self = (char *)session;
    if (isLocal) {
        session->ParseLobbyAddress();
        session->m_numPlayers++;
        session->m_localPlayerId = playerId;
        g_netSession.SetGameID(g_netSession.m_lobby.m_gameId);
        g_netSession.m_active = true;
        session->m_localPlayer.id = playerId;
        strcpy(session->m_localPlayer.address, address);
        // Must be read as a byte, here and below: a shift gives other code.
        session->m_localPlayer.carColour = ((SLobbyPlayerFlags *)&flags)->carColour;
        strcpy(session->m_localPlayer.name, playerName);
        session->m_localPlayer.voiceState = 0;
        session->m_localPlayer.vehicleIdLow = vehicleIdLow;
        session->m_localPlayer.vehicleIdHigh = vehicleIdHigh;
        session->m_localPlayer.inLobby = (flags & 1) == 1;
        session->m_localPlayer.onRedTeam = (flags & 2) == 2;
    } else {
        session->RegisterPlayer(playerId, (int)address, 1000, 0);
        CNetPlayer *player = session->FindPlayer(playerId);
        player->m_lobbyInfo.id = playerId;
        strcpy(player->m_lobbyInfo.address, address);
        player->m_lobbyInfo.carColour = ((SLobbyPlayerFlags *)&flags)->carColour;
        strcpy(player->m_lobbyInfo.name, playerName);
        player->m_lobbyInfo.vehicleIdLow = vehicleIdLow;
        player->m_lobbyInfo.vehicleIdHigh = vehicleIdHigh;
        player->m_lobbyInfo.voiceState = 0;
        player->m_lobbyInfo.inLobby = (flags & 1) == 1;
        player->m_lobbyInfo.onRedTeam = (flags & 2) == 2;
        ((CRecentPlayers *)(self + 0x9970))->Add(playerName);
    }
    session->m_numListed++;
    if (isLast) {
        session->FinalisePlayerList();
        session->m_hostPlayerId = session->m_onlineStage ? session->m_hostPlayerId : session->m_lobby.GetHostPlayerId();
        if (session->IsGameOwner())
            session->m_becameOwner = true;
    }
    return true;
}


// FUNCTION: 0x000fd660
// Whether this console is the host: in the online menus the owner of the lobby's game, otherwise the host of the session. False
// when there is no online game.
bool CNetSession::IsGameOwner()
{
    if (!m_lobby.AmIInGame() && !m_onlineStage)
        return false;
    if (m_onlineMenus)
        return m_lobby.IsGameOwner();
    if (m_hostPlayerId == m_localPlayerId)
        return true;
    return false;
}

// FUNCTION: 0x000fd6b0
// Moves every player to the previous-players list (+0x50) and registers the players of the game anew: the lobby client calls
// LobbyPlayerCallback for each of them at once.
void CNetSession::RebuildPlayerList()
{
    m_numListed = 0;
    ResetMessages();
    m_numPreviousPlayers = 0;
    for (int i = 0; i < m_numPlayers; i++) {
        m_previousPlayers[i] = m_players[i];
        m_numPreviousPlayers++;
        m_players[i] = 0;
    }
    m_playersFinal = m_numPlayers = 0;
    m_lobby.ForAllPlayers(0, -1, 0, 100, (CLobbyClient::PlayerCallback)LobbyPlayerCallback, this);
}

// FUNCTION: 0x000fd710
// Lobby callback (cdecl; the user pointer is the session): the game's players have changed.
bool PlayerListChangedCallback(void *, CNetSession *session)
{
    session->RebuildPlayerList();
    return true;
}

// FUNCTION: 0x000fd720
// Lobby callback: we are out of the game, `value` is the reason (CLobbyClient::m_leaveCb). In the menus the screen is told.
bool LeftGameCallback(int value, CNetSession *session)
{
    CONV_STACK(session);
    if (g_session == &g_frontEnd) {
        session->ClearAllPlayers();
        if (g_menuFlow.m_current)
            g_menuFlow.m_current->OnMessage(STATEMSG_NOTIFY, g_menuFlow.m_context, 0x28, value);   // CFrontEndShared::RESULT_GAME_GONE
    }
    return true;
}

// FUNCTION: 0x000fd760
// Turns the address text of the lobby client into a number. No reader of the number was found; what counts is the flag, which
// lets ProcessNATData begin.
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
    int byte0, byte1, byte2, byte3;
    sscanf(text, "%d.%d.%d.%d", &byte0, &byte1, &byte2, &byte3);
    g_lobbyAddr = ((byte0 * 256 + byte1) * 256 + byte2) * 256 + byte3;
    m_lobbyAddressParsed = 1;
}

// EA's address look-up as the game calls it: three more arguments for the first one, which nothing reads, and plain pointers
// (eaonline/dirtynetxbox.h has the library's own declarations).
void *__cdecl SocketLookupNew(void *entry, int a, int b, int c);     // 0x002147A0
int __cdecl SocketLookupPoll(void *lookup, int *address, int *port);  // 0x00214910 0 = still busy, 1 = ended (address 0: not found)
void __cdecl SocketLookupStart(void *lookup, int port, void *entry);   // 0x00214840 `port` only comes back from the poll
void __cdecl OnNetBlockFreed(void *blk);                       // 0x00020CD0 (ICF'd empty function)
#define g_audioTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
#define g_inLobbyGame IN_OBJECT(g_netSession, 0x939c, bool *)  // 0x0057BD1C lobby client +0x20: in a game

// The player record's address part (the SetAddress body is src/net/playeraddress.cpp's).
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
    m->reliable = NETMSGREL_RELIABLE;
    m->type = type;
    m->stamp = (unsigned short)g_netClock;
    m->flags |= NETMSG_PENDING;
}

// FUNCTION: 0x000fd830 ProcessNATData
// (The message header must be filled by the inline helper, and the 15 s test must read `dt < 15.0f`.)
// Finds the addresses of the players, once a frame and one player at a time: takes a new player, looks up the address text of
// the lobby's list entry and waits. When the address is found the player gets it, a connect message is sent and the voice chat
// connected; otherwise, or if no receipt for the message has come 15 s after the last answer, the player has failed.
// (Its body follows behind the next function.)
#define g_padTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200

// FUNCTION: 0x000fdac0
// Forgets how the players are reached, so that the search for their addresses begins anew: every player is new again, the 8 peer
// slots at +0x4E0 are empty, and the look-up that runs is ended.
void CNetSession::ResetNATStatusData()
{
    for (int i = 0; i < m_numPlayers; i++) {
        CNetPlayer *p = m_players[i];
        if (p) {
            p->m_inGame = 0;
            p->m_natState = NATSTATE_NEW;
        }
    }
    SPeerSlot *slot = m_natDataManager.table.slots;
    for (int n = 8; n != 0; n--, slot++)
        slot->Reset(-1);
    void *block = m_lookup;
    m_lobbyAddressParsed = 0;
    m_9A58 = 0xFFFF;
    if (block) {
        SocketLookupFree(block);
        m_lookup = 0;
    }
}
void NullFunction();
void __stdcall ProcessNATData(CNetSession *sess)
{
    float now = g_padTime;
    int address, port;
    if (sess->m_lobbyAddressParsed == 0)
        return;
    // In a game the lobby knows: open the look-up of addresses.
    if (sess->m_lookup == 0) {
        if (!g_inLobbyGame)
            return;
        CLobbyClient *l = &sess->m_lobby;
        int hostId = l->GetHostPlayerId();
        if (hostId == -1)
            return;
        void *entry = l->GetMachineAddress(hostId);
        sess->m_lookup = SocketLookupNew(entry, 0, 0, 0);
        sess->m_lookupPlayerId = -1;
    }
    // The answer for the player it asks about.
    if (sess->m_lookupPlayerId != -1) {
        void *blk = sess->m_lookup;
        OnNetBlockFreed(blk);
        int result = SocketLookupPoll(sess->m_lookup, &address, &port);
        if (result == 0)
            return;
        CNetPlayer *p = g_netSession.FindPlayer(sess->m_lookupPlayerId);
        int state = p ? p->m_natState : NATSTATE_NEW;
        if (state == NATSTATE_LOOKING_UP) {
            if (result > 0) {
                p->m_natState = NATSTATE_FOUND;
                ((CNetPlayerAddr *)p)->SetAddress(address);
                p->m_port = port;
                QueueReliableMsg(&p->m_connectMsg, NETMSGTYPE_CONNECT);
                p->m_connectTime = now;
                ((CNetComms *)sess->m_comms)->ConnectVoicePeer(p->id, p->m_addressText);
            } else {
                p->m_natState = NATSTATE_FAILED;
            }
        }
        sess->m_lookupPlayerId = -1;
        sess->m_lookupTime = now;
    }
    // Ask for the next player.
    for (int k = 0; k < g_netSession.m_numPlayers; k++) {
        CNetPlayer *p = g_netSession.m_players[k];
        if (p && sess->m_lookupPlayerId == -1 && p->m_natState == NATSTATE_NEW) {
            void *entry = g_netSession.m_lobby.GetMachineAddress(p->id);
            if (entry) {
                SocketLookupStart(sess->m_lookup, 1000, entry);
                p->m_natState = NATSTATE_LOOKING_UP;
                sess->m_lookupPlayerId = p->id;
                sess->m_lookupTime = 15.0f;         // without effect: the answer sets the present time before it is read
                return;
            }
        }
    }
    // All asked for: who hasn't answered in 15 seconds cannot be reached.
    const float dt = now - sess->m_lookupTime;
    if (dt < 15.0f)
        return;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p && p->m_natState == NATSTATE_FOUND)
            p->m_natState = NATSTATE_FAILED;
    }
}

// ==== data this file owns (values and order from the XBE) ====
char g_unknown468914[0x10];                             // 0x00468914 nothing touches it
char _gacNetReliableMsgBuffer[0x8000];                            // 0x00468928
char _gacNetAdapterMessageBuffer[0x8000];                            // 0x00470928
int g_netClock = 0;                                      // 0x004A1D84 (game/gameobj.cpp counts it)
extern unsigned g_dnasError;
unsigned g_dnasError = 0;                                // 0x004A1D88 (frontend/screens/awarddebug.cpp shows it)
#define g_netResults IN_OBJECT(g_netSession, 0x30800, char (*)[640])  // 0x005A3180
#define g_numNetResults IN_OBJECT(g_netSession, 0x30a80, int *)  // 0x005A3400
#define g_sessionClock IN_OBJECT(g_netSession, 0x30d98, float *)  // 0x005A3718
#define g_launchHostId IN_OBJECT(g_netSession, 0x30dc0, int *)  // 0x005A3740
#define g_netConnecting IN_OBJECT(g_netSession, 0x30dc9, bool *)  // 0x005A3749
#define g_netClockBase IN_OBJECT(g_netSession, 0x30de0, int *)  // 0x005A3760
#define g_netStartTime IN_OBJECT(g_netSession, 0x30de4, float *)  // 0x005A3764
#define g_netStartOwner IN_OBJECT(g_netSession, 0x30de8, int *)  // 0x005A3768
#define g_netStartReceived IN_OBJECT(g_netSession, 0x30dec, bool *)  // 0x005A376C
// ==== end of data ====

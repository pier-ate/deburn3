// Online game session object (config/tu_split.csv tu 356, 0xFC300-0xFDB40; g_netSession, 0x572980).
#include "net/netsession_min.h"
#include <stdio.h>
#include "core/conv.h"
#include "cg1/netpeers.h"
#include "cg1/buddyclient.h"

extern int g_netTick;                                   // 0x005729F8
extern bool g_pal50Hz;                                  // 0x0045B9C0 (input/options.h)
extern char g_lobbyAddrText[];                          // 0x0057C0F8
extern unsigned g_lobbyAddr;                            // 0x005733DC
extern unsigned g_netClock32;                           // 0x004D6B2C (read at 0xFD41B)
extern char g_lobbyScreen[];                            // 0x004D4008
extern char *g_activeScreen;                            // 0x004D5370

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

// FUNCTION: 0x000fcbf0
void CNetSession::Func_FCBF0()
{
    unsigned short now = (unsigned short)g_netClock;
    if (now == 0xFFFF)
        now = 0;
    unsigned short stamp = m_30DC4;
    if ((stamp >= 0x5555 || now <= 0xAAAA) && ((now < 0x5555 && stamp > 0xAAAA) || stamp <= now)) {
        unsigned short elapsed;
        if (now < 0x5555 && stamp > 0xAAAA)
            elapsed = now - stamp - 1;
        else
            elapsed = now - stamp;
        if (elapsed > (unsigned short)((g_pal50Hz == 0) * 2 + 10)) {
            m_30DC4 = now;
            int n = g_netSession.m_numPlayers;
            for (int i = 0; i < n; i++) {
                if (g_netSession.m_players[i])
                    g_netSession.m_players[i]->PostTick();
            }
        }
    }
}

// FUNCTION: 0x000fcc90 (NONMATCHING block layout now matches (two single-condition `return true` statements: esc23 'Block layout'); left: the game computes each result in AL (`sbb al,al; inc al`, ours `sbb eax,eax; inc eax`) and has a dead `test dl,dl` on b before the limit load; tried: !(limit < e), ?: false:true, if/return, char cast, b in the result)
bool CNetSession::Func_FCC90(bool b)
{
    unsigned short now = (unsigned short)g_netClock;
    if (now == 0xFFFF)
        now = 0;
    unsigned short stamp = m_30DC6;
    if (stamp < 0x5555 && now > 0xAAAA)
        return true;
    if (!(now < 0x5555 && stamp > 0xAAAA) && stamp > now)
        return true;
    unsigned short limit = g_pal50Hz ? 60 : 72;
    if (now < 0x5555 && stamp > 0xAAAA)
        return (unsigned short)(now - stamp - 1) <= limit;
    return (unsigned short)(now - stamp) <= limit;
}

// FUNCTION: 0x000fd400 (NONMATCHING block layout/regs: original has four straight-line return blocks and keeps -(other-now-1) as sub/dec/neg; mine adds bool temps in EBX/DL; tried: signed negations, nowWrapped/otherWrapped bools, combined conditions)
void CNetSession::Func_FD400()
{
    unsigned now = (unsigned)g_netClock;
    m_30DD8 = true;
    m_30DD4 = 0;
    unsigned other = g_netClock32;
    bool nowWrapped = now < 0x55555555 && other > 0xAAAAAAAA;
    bool otherWrapped = other < 0x55555555 && now > 0xAAAAAAAA;
    if (nowWrapped || (!otherWrapped && now > other)) {
        if (nowWrapped)
            m_30DD0 = now - other - 1;
        else
            m_30DD0 = now - other;
    } else {
        if (otherWrapped)
            m_30DD0 = -(other - now - 1);
        else
            m_30DD0 = -(other - now);
    }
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

// FUNCTION: 0x000fc990
void CNetSession::Func_FC990()
{
    if (m_phase == 0x17) {
        for (int i = 0; i < m_numPlayers; i++) {
            if (m_players[i])
                m_players[i]->Func_1020A0();
        }
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xFFFF)
            clock = 0;
        if (m_state0 == 0x17) {
            m_clockStart = clock;
            Func_1B7EB0();
        }
    }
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

// Eight player ids copied as one block (rep movsd).
struct SNetIdBlock
{
    int ids[NET_MAX_PLAYERS];
};

// 0x1B7E70 expanded in place (the game inlines it here; the out-of-line copy is in online_001).
static __forceinline CNetPlayer *FindPlayerInline(CNetSession *s, int id)
{
    if (id == s->m_localPlayerId)
        return 0;
    for (int i = 0; i < s->m_numPlayers; i++)
        if (s->m_players[i] && s->m_players[i]->id == id)
            return s->m_players[i];
    return 0;
}

// FUNCTION: 0x000fce80 (NONMATCHING logic follows the original block for block, but register allocation differs everywhere: the game keeps `this` in EBX at entry (pushes ebx, loads it from the stack, then reloads this from [esp+0x78] inside the loops and holds refId in EDI) while ours keeps this in EDI; stack slot order A/B/refId also differs; tried: locals hoisted/declared in slot order, candA/candB assigned late, hostPlayer else-branch, function-wide loop counter, lid copy of m_localPlayerId)
// Collects the rank votes and order messages the players sent: works out which of the two newest
// ranks wins, forwards the id list to every player that is not in it, and falls back to the next
// player in rank order when nobody reported.
void CNetSession::Func_FCE80(bool b)
{
    SNetIdBlock grid;
    SNetIdBlock copy;
    int first;
    CNetPlayer *hostPlayer;
    int refId;
    int candA;
    int candB;
    bool notified = false;
    if (m_30DC8) {
        unsigned short t = (unsigned short)g_netClock;
        if (t == 0xFFFF)
            t = 0;
        m_30DC8 = false;
        t = t + (g_pal50Hz ? -100 : 0) + 600;
        m_30DC6 = t;
        if (t == 0xFFFF)
            m_30DC6 = 0;
    }
    int hostId;
    if (m_isHost)
        hostId = m_hostPlayerId;
    else
        hostId = m_lobby.GetHostPlayerId();
    refId = m_localPlayerId;
    if (hostId != refId) {
        hostPlayer = FindPlayerInline(this, hostId);
        if (hostPlayer)
            refId = hostPlayer->id;
    } else {
        hostPlayer = 0;
    }
    candA = -1;
    candB = -1;
    if (m_numPlayers > 0) {
        for (int i = 0; i < m_numPlayers; i++) {
            CNetPlayer *p = m_players[i];
            if (!p)
                continue;
            int newA = candA;
            if (p->m_voteMsg.flags & NETMSG_PENDING) {
                first = p->m_voteId;
                p->m_voteMsg.flags &= ~NETMSG_PENDING;
                unsigned short clock = (unsigned short)g_netClock;
                if (clock == 0xFFFF)
                    clock = 0;
                m_30DC6 = clock;
                int j = 0;
                bool seen = false;
                do {
                    if (m_rankOrder[j] == first) {
                        seen = true;
                        break;
                    }
                    if (m_rankOrder[j] == refId)
                        break;
                    j++;
                } while (j < NET_MAX_PLAYERS);
                if (!seen) {
                    newA = first;
                    if (candA != -1) {
                        j = 0;
                        do {
                            newA = candA;
                            if (m_rankOrder[j] == first)
                                break;
                            newA = first;
                            if (m_rankOrder[j] == candA)
                                break;
                            j++;
                        } while (j < NET_MAX_PLAYERS);
                    }
                }
            }
            candA = newA;
            if (p->TakeGrid(&first, grid.ids) && first != refId) {
                if (candB != -1) {
                    int j = 0;
                    do {
                        if (m_rankOrder[j] == first)
                            goto nextPlayer;
                        if (m_rankOrder[j] == candB)
                            break;
                        j++;
                    } while (j < NET_MAX_PLAYERS);
                }
                candB = first;
                copy = grid;
                for (int j = 0; j < NET_MAX_PLAYERS; j++) {
                    if (copy.ids[j] == -1) {
                        copy.ids[j] = p->id;
                        break;
                    }
                }
            }
        nextPlayer:;
        }
        if (candB != -1) {
            for (int i = 0; i < m_numPlayers; i++) {
                CNetPlayer *p = m_players[i];
                if (!p)
                    continue;
                int j = 0;
                do {
                    if (grid.ids[j] == p->id)
                        break;
                    j++;
                } while (j < NET_MAX_PLAYERS);
                if (j == NET_MAX_PLAYERS && !(p->m_orderMsg.flags & NETMSG_PENDING)) {
                    p->m_orderFirst = candB;
                    p->m_orderIds[0] = copy.ids[0];
                    p->m_orderIds[1] = copy.ids[1];
                    p->m_orderIds[2] = copy.ids[2];
                    p->m_orderIds[3] = copy.ids[3];
                    p->m_orderIds[4] = copy.ids[4];
                    p->m_orderIds[5] = copy.ids[5];
                    p->m_orderIds[6] = copy.ids[6];
                    p->m_orderIds[7] = copy.ids[7];
                    unsigned short clock = (unsigned short)g_netClock;
                    if (clock == 0xFFFF)
                        clock = 0;
                    if (p->m_orderMsg.flags & NETMSG_STALE)
                        p->m_orderMsg.flags &= ~NETMSG_STALE;
                    p->m_orderMsg.stamp = clock;
                    p->m_orderMsg.flags |= NETMSG_PENDING;
                    p->m_orderMsg.type = 0x10;
                }
            }
        }
        int sel;
        if (candA == -1) {
            sel = candB;
            if (candB == -1)
                goto done;
        } else {
            sel = candA;
            if (candB != -1) {
                int j = 0;
                do {
                    sel = candB;
                    if (m_rankOrder[j] == candA)
                        break;
                    sel = candA;
                    if (m_rankOrder[j] == candB)
                        break;
                    j++;
                } while (j < NET_MAX_PLAYERS);
            }
        }
        {
            int j = 0;
            do {
                if (m_rankOrder[j] == sel)
                    goto done;
                if (m_rankOrder[j] == refId)
                    break;
                j++;
            } while (j < NET_MAX_PLAYERS);
        }
        notified = true;
        Func_FCD60(sel);
    }
done:
    if (!hostPlayer) {
        Func_FCBF0();
    } else if (!notified && !Func_FCC90(b)) {
        int target = m_localPlayerId;
        if (!IsLastRanked()) {
            int j = 0;
            do {
                if (m_rankOrder[j] == refId)
                    break;
                j++;
            } while (j < NET_MAX_PLAYERS);
            j++;
            while (j < NET_MAX_PLAYERS) {
                int id = m_rankOrder[j];
                if (id == target)
                    break;
                if (FindPlayerInline(this, id))
                    break;
                j++;
            }
            target = m_rankOrder[j];
        }
        for (int i = 0; i < m_numPlayers; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p && !(p->m_orderMsg.flags & NETMSG_PENDING)) {
                unsigned short clock = (unsigned short)g_netClock;
                p->m_orderFirst = target;
                p->m_orderIds[0] = -1;
                p->m_orderIds[1] = -1;
                p->m_orderIds[2] = -1;
                p->m_orderIds[3] = -1;
                p->m_orderIds[4] = -1;
                p->m_orderIds[5] = -1;
                p->m_orderIds[6] = -1;
                p->m_orderIds[7] = -1;
                if (clock == 0xFFFF)
                    clock = 0;
                if (p->m_orderMsg.flags & NETMSG_STALE)
                    p->m_orderMsg.flags &= ~NETMSG_STALE;
                p->m_orderMsg.flags |= NETMSG_PENDING;
                p->m_orderMsg.type = 0x10;
                p->m_orderMsg.stamp = clock;
            }
        }
        Func_FCD60(target);
    }
}


// FUNCTION: 0x000fd660
bool CNetSession::IsGameOwner()
{
    if (!m_lobby.IsConnected() && !m_isHost)
        return false;
    if (m_30DDA)
        return m_lobby.IsGameOwner();
    if (m_hostPlayerId == m_localPlayerId)
        return true;
    return false;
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
    m_9A50 = 1;
}

// FUNCTION: 0x000fd720
bool NotifyLobbyEvent(int value, CNetSession *session)
{
    CONV_STACK(session);
    if (g_activeScreen == g_lobbyScreen) {
        session->Func_1B7CC0();
        if (g_netEventSink)
            g_netEventSink->OnEvent(5, g_netEventArg, 0x28, value);
    }
    return true;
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

// The slots called on CNetPlayer (slot 1: release) and the session's transport (slot 0: Disconnect).
struct CNetPlayerVt
{
    virtual void Slot0() = 0;
    virtual void Release() = 0;
};

// FUNCTION: 0x000fc9f0
void CNetSession::Func_FC9F0()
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
        CNetPlayerVt *player = (CNetPlayerVt *)m_players[i];
        if (player)
            player->Release();
    }
    bool closed;
    do {
        m_transport = 0;
        *(int *)(base + 0x94) = 0;
        if (!((SPeerLink *)(base + 0x4E0))->Close()) {
            closed = false;
        } else {
            m_state0 = 0x18;
            closed = true;
        }
        SD3DWaitView *dev = (SD3DWaitView *)D3D__pDevice;
        dev->fence = 0;
        KeWaitForSingleObject(dev->event, 6, 1, 0, 0);
    } while (!closed);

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
    lobby->Vfn05();
    ((CNetTransport *)(base + 0x92A8))->Disconnect();
    *(int *)(base + 0x30E08) = 0;
    *(int *)(base + 0x30E0C) = 0;
    *(char *)(base + 0x30E02) = 0;
    *(char *)(base + 0x30E03) = 0;
    m_phase = 1;
}

#include "cg1/xnetlink.h"
#include "cg1/netconn.h"
#include "net/netmsg.h"

#include "cg1/netclock.h"

extern char g_netBufA468928[0x8000];                // 0x00468928 (the 8 player records' buffer; 0x1B7460)
extern char g_netBufB470928[0x8000];                // 0x00470928 (the Xbox Live link's buffer)
extern void (*g_netTypeHook)(int);                  // 0x004A1EC0
bool IsReliableMsgType(int type);                   // 0x000FED70
bool LeaveOnlineSession(int unused, CNetSession *session);  // 0x000FE5F0

// FUNCTION: 0x000fc420 (NONMATCHING only the schedule of the two clock-slot initialisations (+0x30D10/+0x30D30): the game interleaves b0,b3,b2,f10,f14,i4,i8,b1(DL=0xFF),wC per slot, ours stores the -1 ints and 0xFFFF words of both slots first; everything else, incl. this=EAX->EDI, matches; tried: field store order permuted)
// Builds the session: the Xbox Live link at +0x92A8, the 8 player records (+0x9A60, 0x4DB0 each) and
// their ring at +0x307E0, the lobby client, the two clock/rank slots, the message-pair table, and
// phase 1. Called once from CRaceObj::Init.
void CNetSession::Func_FC420()
{
    char *self = (char *)this;
    self[0x30DCB] = 0;
    CXNetLink *link = (CXNetLink *)(self + 0x92A8);
    link->Reset();
    link->m_recvBuf = g_netBufB470928;
    link->m_08 = 0x8000;
    link->m_recvSize = 0x400;
    CNetPlayer **ring = (CNetPlayer **)(self + 0x307E0);
    char *rec = self + 0x9A60;
    for (int i = 8; i != 0; i--) {
        ((CNetPlayer *)rec)->Func_FFF00((int)this, (int)(self + 0xFAC));
        *ring++ = (CNetPlayer *)rec;
        rec += 0x4DB0;
    }
    Func_1B7460((const int *)(self + 0x307E0), (int)g_netBufA468928, 0x8000, 0x400, 8);
    CLobbyClient *lobby = &m_lobby;
    lobby->Reset(8);
    *(CNetSession **)(self + 0x30D50) = this;
    for (int k = 0; k < 2; k++) {
        char *b = self + 0x30D10 + k * 0x20;
        b[0] = 0;
        b[3] = (char)0xFF;
        b[2] = 0;
        *(float *)(b + 0x10) = 0.0f;
        *(float *)(b + 0x14) = 0.0f;
        *(int *)(b + 4) = -1;
        *(int *)(b + 8) = -1;
        b[1] = (char)0xFF;
        *(unsigned short *)(b + 0xC) = 0xFFFF;
    }
    ((CNetMsgPairTable *)(self + 0x30D90))->Init((SNetMsgPair *)(self + 0x30A90), this, 8);
    self[0x30DC9] = 0;
    self[0x30DCA] = 0;
    m_phase = 1;
    lobby->SetPresenceCallback((int)LeaveOnlineSession, (int)this);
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
// Steps the session start-up: phase 1 connects the Xbox Live link (session+0x92A8) when `online`,
// else drops to phase 3; phase 2 waits for the link; phase 3 records reason 9 and moves to 4; any
// other phase resets the clock/lobby state and the players and enters phase 0x17 (in a game).
// Returns true when the caller can move on.
bool CNetSession::Func_FC5D0(int online)
{
    char *self = (char *)this;
    switch (m_phase) {
    case 1:
        if ((char)online) {
            self[0x30DC9] = 1;
            int st = ((CXNetLink *)(self + 0x92A8))->Connect();
            if (st == 1)
                return false;
            if (st == 2) {
                self[0x92E8] = 1;
                m_phase = st;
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
        int st = *(int *)(self + 0x92BC);
        if (st == 1)
            return false;
        self[0x30DC9] = 0;
        if (st == 3) {
            m_phase = st;
            return true;
        }
    }
        // fall through
    case 3:
        *(int *)(self + 0x30E08) = 9;
        m_phase = 4;
        // fall through
    default:
        m_30D98 = 0.0f;
        Func_FE410();
        {
            char *slot = self + 0x9970;
            self[0x9A56] = 0;
            slot[0xA0] = 0;
            for (int i = 0; i < 10; i++)
                slot[i * 0x10] = 0;
        }
        Func_FDAC0();
        m_30DD8 = false;
        m_numSlots = 0;
        *(int *)(self + 0x30DC0) = -1;
        m_phase = 0x17;
        return true;
    }
}

#ifdef B3_MVP
// The session constructor 0x0FC3D0 (this=EBX), from the original's static initialiser 0x2B7CD0: the vtables
// of the Xbox Live link (+0x92A8), the lobby client (+0x937C) and the 8 player records (+0x9A60, 0x4DB0
// each). The records' 24 entries at +0x3B70 (0xC0 each) have a constructor 0x1A9C40 that only returns
// `this`, so the vector-constructor call is left out. MVP only (the original vtable VAs are not the
// vtables in the MVP image: vtbl_<hex> resolves to the blob copy).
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

#ifdef B3_MVP
// The in-game (online) part of 0xFC710 from 0xFC71F on: the voice/peer pumps, the clock sync of +0x30DD4 and the
// session ticks. Not decompiled; declared without a body so the MVP link stubs it as a trap.
void NetSession_FC710_InGame(CNetSession *session);

// FUNCTION: 0x000fc710 (NONMATCHING MVP draft: only the phase test is written, the rest is the trap above; this=ESI)
// Per-frame session service; everything happens only while a game is running (phase 0x17).
void CNetSession::Func_FC710()
{
    if (m_phase != 0x17)
        return;
    NetSession_FC710_InGame(this);
}
#endif  // B3_MVP

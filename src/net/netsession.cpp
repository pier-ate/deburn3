// Online game session object (config/tu_split.csv tu 356, 0xFC300-0xFDB40; g_netSession, 0x572980).
#include "net/netsession_min.h"
#include <stdio.h>
#include "core/conv.h"
#include "cg1/netpeers.h"
#include "cg1/buddyclient.h"
#include "cg1/netclock.h"
#include "net/sessionhost.h"
#include "net/recentplayers.h"
#include "net/netvoice.h"
#include <new>

extern int g_netTick;                                   // 0x005729F8
extern bool g_pal50Hz;                                  // 0x0045B9C0 (input/options.h)
extern char g_lobbyAddrText[];                          // 0x0057C0F8
extern unsigned g_lobbyAddr;                            // 0x005733DC
extern unsigned g_netClock32;                           // 0x004D6B2C (read at 0xFD41B)
extern char g_lobbyScreen[];                            // 0x004D4008
extern char *g_activeScreen;                            // 0x004D5370
// Link-only (RULES p572): the game reloads 0x4D5370 after the host-id store (Func_FCD60) and never takes its address; the
// harness escapes it (netsession.drv g_netEscP425), in the final link LTCG would hoist the load. /OPT:REF drops it.
__declspec(selectany) void *volatile g_linkEscapeNetScreen[] = { &g_activeScreen };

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

// p561: the whole body, from the disassembly (it was a one-test draft calling a trap).
extern float g_net478928;                               // 0x00478928 (set to 50.0 every frame; reader not identified)
extern float g_net468924;                               // 0x00468924 (same)
extern float g_timeStep;                                // 0x004AE1FC (frame time, seconds)
void __stdcall NetPollLobbyPeer(CNetSession *sess);     // 0x000FD830 (below)
void __stdcall BuddyApiUpdate(BuddyApiRefT *ref);                  // 0x00211690 (not decompiled; name from its caller)
void __stdcall BuddyApiSetPresence(BuddyApiRefT *ref, int presence);   // 0x00211750 (not decompiled; stores into the roster entry)
static const float kNetDefaultRange = 50.0f;            // 0x003B16B8

// FUNCTION: 0x000fc710 ?Func_FC710@CNetSession@@ (NONMATCHING p561: written from the disassembly, not compared in detail; this=ESI)
// Per-frame session service; everything happens only while a game is running (phase 0x17): the voice route
// follows the headset (no headset: the TV speakers, headset back: the headset unless the player chose otherwise),
// the clock offset to the shared 32-bit clock (+0x30DD4), the receive pump, the player ticks, the lobby client's
// update, the buddy API's flush and the headset presence, and the lobby peer sync.
void CNetSession::Func_FC710()
{
    if (m_phase != 0x17)
        return;
    VoipRefT *voip = g_netComms.m_voip;
    bool headset = false;
    if (voip)
        headset = ((VoipLocal(voip) >> 6) & 1) != 0;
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
    m_30D98 += g_timeStep;
    unsigned now = (unsigned)g_netClock;
    if (m_30DD8) {
        unsigned other = g_netClock32;
        bool nowWrapped = now < 0x55555555 && other > 0xAAAAAAAA;
        bool otherWrapped = other < 0x55555555 && now > 0xAAAAAAAA;
        if (nowWrapped || (!otherWrapped && now > other)) {
            unsigned ahead = nowWrapped ? now - other - 1 : now - other;
            m_30DD4 = m_30DD0 - ahead;
        } else {
            unsigned behind = otherWrapped ? other - now - 1 : other - now;
            m_30DD4 = m_30DD0 + behind;
        }
    } else {
        m_30DD4 = 0;
    }
    unsigned short stamp = (unsigned short)now;
    m_clockStart = stamp == 0xFFFF ? 0 : stamp;
    if (m_state0 == 0x17)
        Func_1B7EF0();
    stamp = (unsigned short)g_netClock;
    if (stamp == 0xFFFF)
        stamp = 0;
    NetConnIdle();
    *(int *)((char *)this + 0x92B8) = stamp;
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i])
            m_players[i]->Func_101C90();
    m_lobby.Vfn02();
    CBuddyClient *buddy = (CBuddyClient *)((char *)this + 0x984C);
    if (buddy->m_created && buddy->m_ref) {
        BuddyApiFlush(buddy->m_ref);
        BuddyApiUpdate(buddy->m_ref);
    }
    VoipRefT *v = *(VoipRefT **)((char *)this + 0x91B8);
    if (v) {
        int hs = (signed char)VoipLocal(v) & 0x40;
        hs >>= 6;
        if (buddy->m_presence != hs) {
            buddy->m_presence = hs;
            if (buddy->m_ref)
                BuddyApiSetPresence(buddy->m_ref, hs);
        }
    }
    NetPollLobbyPeer(this);
}

// ---- p425_net ----------------------------------------------------------------------------------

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

// The original vtable addresses (0x3AC7CC link, 0x3AC6F8 lobby, 0x3AC6E8 player record).
extern "C" const void *const vtbl_3AC7CC[];
extern "C" const void *const vtbl_3AC6F8[];
extern "C" const void *const vtbl_3AC6E8[];

// One of the 24 message entries of a player record (0xC0 bytes); its constructor 0x1A9C40 only returns this.
struct SNetMsgEntry
{
    char b[0xC0];
    SNetMsgEntry();
};
__declspec(noinline) SNetMsgEntry::SNetMsgEntry() { *(volatile char *)b = *(volatile char *)b; }

// FUNCTION: 0x000fc3d0 (NONMATCHING this arrives on the stack (ret 4) not in EBX, and LTCG expands the vector-constructor loop into a call of the element ctor per entry where the game keeps one `call 0x11000` (??_H) per record; the 8-record loop is also rotated; tried: placement new[] of a plain ctor class, noinline ctor with a volatile self-copy, driver helper call)
// The session constructor body, from the static initialiser 0x2B7CD0 (this=EBX): the vtables of the Xbox
// Live link (+0x92A8) and the lobby client (+0x937C), then each of the 8 player records (+0x9A60, 0x4DB0
// bytes): its vtable and the constructor loop over its 24 message entries (+0x3B70).
CNetSession *CNetSession::Func_FC3D0()
{
    char *self = (char *)this;
    *(const void *const **)(self + 0x92A8) = vtbl_3AC7CC;
    *(const void *const **)(self + 0x937C) = vtbl_3AC6F8;
    char *rec = self + 0x9A60;
    for (int n = 8; n != 0; n--) {
        *(const void *const **)rec = vtbl_3AC6E8;
        new (rec + 0x3B70) SNetMsgEntry[24];
        rec += 0x4DB0;
    }
    return this;
}

// FUNCTION: 0x000fcb30 (NONMATCHING the game walks one pointer (player+0xC) and computes `lea eax,[esi-0xc]` once for both calls (the callee keeps EAX); ours strength-reduces player and player+0xC as two induction variables and keeps `this` on the stack; tried: rec = this+0x9A6C, local player pointer, int-cast player, a stand-in that leaves EAX alone)
// Clears every player record's slot count and, for those with a pending connection (+0x1654), drops
// message slots 3 and 2; then resets the player tables.
void CNetSession::Func_FCB30()
{
    char *rec = (char *)this + 0x9A6C;                  // the walked pointer is player + 0xC
    for (int n = 8; n != 0; n--) {
        int pending = *(int *)(rec + 0x1648);
        *(int *)(rec + 0x4A0) = 0;                      // player->m_numMsgSlots
        *(int *)rec = 0;
        if (pending) {
            NetPlayerRemoveSlot((CNetPlayer *)((int)rec - 0xC), 3);
            NetPlayerRemoveSlot((CNetPlayer *)((int)rec - 0xC), 2);
        }
        rec += 0x4DB0;
    }
    Func_1B79C0();
}

// FUNCTION: 0x000fcb90
// Per-state upkeep before leaving the race: the clock-sync pair table is dropped (owner) or the pair
// at +0x30D10 is released, then registered again (owner) or the sync restarted; flags the pair table set up.
bool CNetSession::Func_FCB90()
{
    char *self = (char *)this;
    bool ready = true;
    if (IsGameOwner())
        ((CNetMsgPairTable *)(self + 0x30D90))->UnregisterAll();
    else
        ((SNetMsgPair *)(self + 0x30D10))->Func_1B88F0();
    if (IsGameOwner()) {
        ((CNetMsgPairTable *)(self + 0x30D90))->RegisterAll();
        m_30DC8 = ready;
        return ready;
    }
    ((CNetClockSync *)(self + 0x30D10))->Func_1B8820();
    m_30DC8 = ready;
    return ready;
}

// FUNCTION: 0x000fdac0
// Clears the players' flags (+0x5D4, +0x4F0), resets the 8 peer slots at +0x4E0 (0x90 bytes each) and the
// parsed-address state, and frees the block at +0x30E1C.
void CNetSession::Func_FDAC0()
{
    char *self = (char *)this;
    for (int i = 0; i < m_numPlayers; i++) {
        CNetPlayer *p = m_players[i];
        if (p) {
            p->m_5D4 = 0;
            p->m_4F0 = 0;
        }
    }
    SPeerSlot *slot = (SPeerSlot *)(self + 0x4E0);
    for (int n = 8; n != 0; n--, slot++)
        slot->Reset(-1);
    void *block = *(void **)(self + 0x30E1C);
    m_9A50 = 0;
    m_9A58 = 0xFFFF;
    if (block) {
        Crt_214820(block);
        *(void **)(self + 0x30E1C) = 0;
    }
}

extern bool g_fe_5A3759;                                // 0x005A3759

// FUNCTION: 0x000fcd60
// Host change (this=ESI, id=EAX): stamps the clock, re-registers the pair table (or restarts the sync) around
// the new host id, and tells the active screen's listener (slot 32) about the old and new host.
void CNetSession::Func_FCD60(int id)
{
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xFFFF)
        clock = 0;
    m_30DC6 = clock;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    char *base = (char *)&g_netSession;
    if ((lobby->IsConnected() || g_fe_5A3759) && IsSessionHost(lobby))
        ((CNetMsgPairTable *)(base + 0x30D90))->UnregisterAll();
    else
        ((SNetMsgPair *)(base + 0x30D10))->Func_1B88F0();
    int oldHost = g_fe_5A3759 ? g_netSession.m_hostPlayerId : lobby->GetHostPlayerId();
    m_hostPlayerId = id;
    char *screen = g_activeScreen;                      // 0x4D5370, also named g_session (CSnapSession *)
    if (screen) {                                       // (reloaded after the host-id store: escaped in the driver)
        void *listener = *(void **)(screen + 0x1B8);
        if (listener)
            ((SListenerSlot32View *)listener)->HostChanged(oldHost, id);
    }
    if ((lobby->IsConnected() || g_fe_5A3759) && IsSessionHost(lobby))
        ((CNetMsgPairTable *)(base + 0x30D90))->RegisterAll();
    else
        ((CNetClockSync *)(base + 0x30D10))->Func_1B8820();
}

bool LobbyPlayerCallback(const char *name, int id, bool joined, int v4, int v5, unsigned flags,
                         const char *text, bool refresh, CNetSession *session);

// FUNCTION: 0x000fd6b0 (NONMATCHING only the lobby slot-19 call set-up: the game loads the vtable pointer ([esi+0x937c]) before the six pushes and puts the two session stores between the pushes, ours loads it after the stores via ECX and has the stores earlier; everything before it matches; tried: the view-class virtual call, lobby pointer local)
// Drops every player (their pointers move to the previous-players list at +0x50) and asks the lobby
// (slot 19) to start listening for the host's player list, with the callback below.
void CNetSession::Func_FD6B0()
{
    char *self = (char *)this;
    *(int *)(self + 0x30D9C) = 0;
    ResetMessages();
    *(int *)(self + 0x70) = 0;
    for (int i = 0; i < m_numPlayers; i++) {
        *(CNetPlayer **)(self + 0x50 + i * 4) = m_players[i];
        (*(int *)(self + 0x70))++;
        m_players[i] = 0;
    }
    CLobbyClient *lobby = &m_lobby;
    m_numPlayers = 0;
    self[5] = 0;
    ((SLobbySlot19View *)lobby)->Start(0, -1, 0, 100, LobbyPlayerCallback, this);
}

// FUNCTION: 0x000fd710
// Lobby callback (cdecl; the user pointer is the session): restarts the player listening.
bool Func_FD710(void *, CNetSession *session)
{
    session->Func_FD6B0();
    return true;
}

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

// FUNCTION: 0x000fd490 (NONMATCHING register homes and address folding: the game keeps the session (arg 9) in EBP and the strcpy destinations as `lea edx,[ebp+K]; sub edx,src`, ours keeps it in EDI and adds K after the subtraction; the flags bits compile with the right operations; tried: index-form and pointer-difference copy loops, byte-3 read through &flags, !(flags & 1) vs == 0)
// Lobby callback for a player entering the room (9 stack arguments, address-taken: the 0xFD6B0 listener).
// `joined`: the local player (fills the session's own record at +0x9A18); otherwise a remote player (takes
// a pending player for `id`, fills its record at +0x4B8 and remembers the name in the recent list).
// Then, when `refresh`, re-derives the host id and marks the session as in a game if we own it.
bool LobbyPlayerCallback(const char *name, int id, bool joined, int v4, int v5, unsigned flags,
                         const char *text, bool refresh, CNetSession *s)
{
    char *self = (char *)s;
    if (joined) {
        s->ParseLobbyAddress();
        s->m_numPlayers++;
        s->m_localPlayerId = id;
        g_netSession.Func_1B7AB0(g_netSession.m_lobby.m_userId);
        g_netSession.m_active = true;
        *(int *)(self + 0x9A44) = id;
        CopyText(self + 0x9A28, text);
        *(int *)(self + 0x9A40) = *((unsigned char *)&flags + 3);
        CopyText(self + 0x9A18, name);
        self[0x9A48] = 0;
        *(int *)(self + 0x9A3C) = v5;
        *(int *)(self + 0x9A38) = v4;
        self[0x9A49] = !(flags & 1);
        self[0x9A4A] = (flags & 2) == 2;
    } else {
        s->Func_1B7D80(id, (int)text, 1000, 0);
        char *rec = (char *)s->FindPlayer(id);
        *(int *)(rec + 0x4E4) = id;
        CopyText(rec + 0x4C8, text);
        *(int *)(rec + 0x4E0) = *((unsigned char *)&flags + 3);
        CopyText(rec + 0x4B8, name);
        *(int *)(rec + 0x4D8) = v4;
        *(int *)(rec + 0x4DC) = v5;
        rec[0x4E8] = 0;
        rec[0x4E9] = !(flags & 1);
        rec[0x4EA] = (flags & 2) == 2;
        ((CRecentPlayers *)(self + 0x9970))->Add(name);
    }
    (*(int *)(self + 0x30D9C))++;
    if (refresh) {
        s->Func_1B86A0();
        CLobbyClient *lobby = &s->m_lobby;
        s->m_hostPlayerId = s->m_isHost ? s->m_hostPlayerId : lobby->GetHostPlayerId();
        if (s->IsGameOwner())
            self[0x9A56] = 1;
    }
    return true;
}

// CRT/RW library code (non-LTCG) used by the lobby peer sync below.
void *__cdecl Crt_2147A0(void *entry, int a, int b, int c);     // 0x002147A0
int __cdecl Crt_214910(void *blk, int *outA, int *outB);        // 0x00214910
void __cdecl Crt_214840(void *blk, int ms, void *entry);        // 0x00214840
void __cdecl Crt_NullSub20CD0(void *blk);                       // 0x00020CD0 (ICF'd empty function)
extern float g_audioTime;                                       // 0x004AE200
extern bool g_fe_57BD1C;                                        // 0x0057BD1C lobby client +0x20: in a game

// The player record's address part (the SetAddress body is src/net/net_009.cpp's).
struct CNetPlayerAddr
{
    char     pad[0x14];
    char     addrText[16];      // +0x14 "a.b.c.d"
    unsigned addr;              // +0x24 host order

    void SetAddress(unsigned int ip);
};

// FUNCTION: 0x000fd830 (NONMATCHING)
// Differs in register homes: the game spills the 214910 result (r) to [esp+0x10] (shared slot with the
// later loop index), keeps the FindListEntry id in EBX and the player in ESI, and hoists the constant 1
// into EBX (cmp eax,ebx / or al,bl / mov [..],bl) after FindPlayer; ours keeps r in ESI, the player in
// EBX and uses immediate 1s. Structure, calls and branches agree.
// tried: separate FindListEntry statement, r shared with the loop index, state local for the == 1 test,
// stand-in id use counts.
// Lobby peer sync, once a frame (ret 4; session on the stack): while no voice peer is being resolved it
// looks for a player still at state 0 (+0x4F0), asks the lobby's list entry for it through the
// +0x30E1C block and waits (state 1); when the block reports an address the player gets it (state 2) and
// the voice peer is connected, otherwise (or after 15 s) the player is failed (state 4).
void __stdcall NetPollLobbyPeer(CNetSession *sess)
{
    char *base = (char *)sess;
    float now = g_audioTime;
    int r;
    if (sess->m_9A50 == 0)
        return;
    if (*(void **)(base + 0x30E1C) == 0) {
        if (!g_fe_57BD1C)
            return;
        CLobbyClient *l = &sess->m_lobby;
        int hostId = l->GetHostPlayerId();
        if (hostId == -1)
            return;
        void *entry = l->FindListEntry(hostId);
        *(void **)(base + 0x30E1C) = Crt_2147A0(entry, 0, 0, 0);
        *(int *)(base + 0x30E20) = -1;
    }
    if (*(int *)(base + 0x30E20) != -1) {
        void *blk = *(void **)(base + 0x30E1C);
        Crt_NullSub20CD0(blk);
        int outA, outB;
        r = Crt_214910(*(void **)(base + 0x30E1C), &outA, &outB);
        if (r == 0)
            return;
        CNetPlayer *p = g_netSession.FindPlayer(*(int *)(base + 0x30E20));
        int state = p ? p->m_4F0 : 0;
        if (state == 1) {
            if (r > 0) {
                char *pb = (char *)p;
                p->m_4F0 = 2;
                ((CNetPlayerAddr *)p)->SetAddress(outA);
                *(int *)(pb + 0x28) = outB;
                if (pb[0x5C0] & 2)
                    pb[0x5C0] &= ~2;
                pb[0x5C2] = 1;
                pb[0x5C3] = 6;
                *(short *)(pb + 0x5CC) = (short)g_netClock;
                pb[0x5C0] |= 1;
                *(float *)(pb + 0x5D0) = now;
                ((CNetComms *)(base + 0xFAC))->ConnectVoicePeer(p->id, pb + 0x14);
            } else {
                p->m_4F0 = 4;
            }
        }
        *(int *)(base + 0x30E20) = -1;
        *(float *)(base + 0x30E24) = now;
    }
    for (r = 0; r < g_netSession.m_numPlayers; r++) {
        CNetPlayer *p = g_netSession.m_players[r];
        if (p && *(int *)(base + 0x30E20) == -1 && p->m_4F0 == 0) {
            void *entry = g_netSession.m_lobby.FindListEntry(p->id);
            if (entry) {
                Crt_214840(*(void **)(base + 0x30E1C), 1000, entry);
                p->m_4F0 = 1;
                *(int *)(base + 0x30E20) = p->id;
                *(float *)(base + 0x30E24) = 15.0f;
                return;
            }
        }
    }
    if (now - *(float *)(base + 0x30E24) >= 15.0f) {
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p && p->m_4F0 == 2)
                p->m_4F0 = 4;
        }
    }
}

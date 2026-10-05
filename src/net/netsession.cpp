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
extern unsigned g_netClock32;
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

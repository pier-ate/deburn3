// Receive handlers of the online session (config/tu_split.csv tu 357, 0xFDB40-0xFE320). Each is
// called with the received message and the session (cdecl: msg, unused, session) and first finds
// the sending player by id.
#include "net/netsession_min.h"
#include "core/conv.h"
#include "core/defs.h"
#include "game/raceobj.h"
#include "app/feloader.h"
#include "cg1/statemachine.h"
#include "app/racetask.h"
#include "frontend/screenmgr.h"
#include "frontend/menuflow.h"
#include "frontend/online/onlinefe.h"

// Message with two 8-word blocks (src/net/net_006.cpp).
struct CNetMsgBlocks : CNetMsgHeader
{
    int a[8];                   // +0x10
    int b[8];                   // +0x30

    bool Receive(int *outA, int *outB);
};

// FUNCTION: 0x000fdb40 (NONMATCHING register allocation: original keeps the session in ESI and the player index/pointer in ECX; mine puts the session in EAX; tried: goto-found form, break form, inline lookup)
void HandleHello(CNetMsgHeader *msg, int unused, CNetSession *session)
{
    CNetPlayer *player = 0;
    if (msg->seq != session->m_localPlayerId) {
        int i;
        for (i = 0; i < session->m_numPlayers; i++) {
            CNetPlayer *p = session->m_players[i];
            if (p && p->id == msg->seq) {
                player = session->m_players[i];
                goto found;
            }
        }
        player = 0;
    }
found:
    if (!player->m_gotHello) {
        session->m_numHello++;
        player->m_gotHello = true;
    }
}

// FUNCTION: 0x000fe2c0
void HandleBlocks(CNetMsgBlocks *msg, int unused, CNetSession *session)
{
    if (msg->seq != session->m_localPlayerId) {
        for (int i = 0; i < session->m_numPlayers; i++) {
            CNetPlayer *p = session->m_players[i];
            if (p && p->id == msg->seq) {
                if (session->m_players[i] == 0)
                    return;
                msg->Receive(session->m_players[i]->m_blockA, session->m_players[i]->m_blockB);
                return;
            }
        }
    }
}

// FUNCTION: 0x000fe230
// Remembers the newest stamp seen from a player (16-bit clock, 0xFFFF = none yet).
void HandleStamp(int unused, CNetMsgHeader *msg, CNetSession *session)
{
    if (msg->ack != session->m_localPlayerId) {
        int i = 0;
        if (0 < session->m_numPlayers) {
            CNetPlayer **pp = session->m_players;
            while (*pp == 0 || (*pp)->id != msg->ack) {
                i++;
                pp++;
                if (!(i < session->m_numPlayers))
                    return;
            }
            CNetPlayer *player = session->m_players[i];
            if (player) {
                unsigned short last = player->m_4F6;
                if (last == 0xFFFF
                    || (msg->stamp < 0x5555 && last > 0xAAAA)
                    || ((last >= 0x5555 || msg->stamp <= 0xAAAA) && msg->stamp > last))
                    player->m_4F6 = msg->stamp;
            }
        }
    }
}

// Message whose payload sits in a variable-length block (src/net/net_020.cpp).
struct CNetMsgData : CNetMsgHeader
{
    int  size;                  // +0x10
    int  offset;                // +0x14 (pad14 in net_020.cpp): where the payload goes in the snapshot buffer
    char data[1];               // +0x18

    bool Receive(void *out);
};

// 0x004D5148: the incoming snapshot buffer.
extern char *g_snapshotInData;

static __forceinline CNetPlayer *FindSender(CNetSession *session, int id)
{
    if (id != session->m_localPlayerId) {
        int i = 0;
        if (0 < session->m_numPlayers) {
            CNetPlayer **pp = session->m_players;
            do {
                if (*pp != 0 && (*pp)->id == id)
                    return session->m_players[i];
                i++;
                pp++;
            } while (i < session->m_numPlayers);
        }
    }
    return 0;
}

// FUNCTION: 0x000fe170 (NONMATCHING player and offset swap ESI/EDI after the lookup; tried: goto/do-while/for/break forms, FindSender forceinline helper, off declared first, operand swap)
// Copies a snapshot block into the shared buffer, once per newer offset from the sender.
void HandleSnapBlock(CNetMsgData *msg, int unused, CNetSession *session)
{
    int off;
    CNetPlayer *player = FindSender(session, msg->seq);
    if (g_snapshotInData && player) {
        off = msg->offset;
        if (off > player->m_4FC) {
            msg->Receive(g_snapshotInData + off);
            player->m_4FC = off;
        }
    }
}

// FUNCTION: 0x000fe1e0
void HandleMark(int unused, CNetMsgHeader *msg, CNetSession *session)
{
    if (msg->ack != session->m_localPlayerId) {
        int i = 0;
        if (0 < session->m_numPlayers) {
            CNetPlayer **pp = session->m_players;
            while (*pp == 0 || (*pp)->id != msg->ack) {
                i++;
                pp++;
                if (!(i < session->m_numPlayers))
                    return;
            }
            CNetPlayer *player = session->m_players[i];
            if (player)
                player->pad4f5 = 1;
        }
    }
}

extern int g_netClock;                  // 0x004A1D84

// Message carrying a peer list (payload at +0x10).
struct CNetMsgPeers : CNetMsgHeader
{
    SPeerList list;             // +0x10
};

// FUNCTION: 0x000fde90 (NONMATCHING entry compare loads m_30DE4 into XMM0 then m_30D98 into XMM1 (comiss xmm1,xmm0) where mine does comiss xmm0,[mem]; the player stores of ids[] are scheduled in a different order (orig: load/store pairs ascending); the -1 constant is not hoisted into ECX for the fill loop; tried: SPeerList struct local, scalar locals, struct{id,time}+int ids[8] (best: frame and the uninitialised-read slots match), >=/<= orientations, float local for m_30DE4)
// A peer list arrived (cdecl: msg, unused, session): remember it for every player that is not in
// it, and if it is newer than the session's own clock drop back to the lobby menu.
void HandlePeerList(CNetMsgPeers *msg, int unused, CNetSession *session)
{
    if (session->m_30DEC && session->m_30DE4 <= session->m_30D98)
        return;
    int from = msg->seq;
    struct { int id; float time; } list;
    int ids[8];
    if (msg->flags & NETMSG_PENDING) {
        list.id = msg->list.id;
        list.time = msg->list.time;
        for (int i = 0; i < 8; i++)
            ids[i] = msg->list.ids[i];
        msg->flags &= ~NETMSG_PENDING;
    }
    if (session->m_30DEC) {
        for (int i = 0; i < 8; i++) {
            if (session->m_rankOrder[i] == list.id)
                return;
            if (session->m_rankOrder[i] == session->m_30DE8)
                break;
        }
    }
    if (list.time < session->m_30D98) {
        if (g_feCurrentScreen)
            g_feFade.Reset();
        *((char *)&g_menuFlow + 0x6B1) = 0;
        g_fe_567822 = false;
        g_raceMusicId = 0x94414018F8506BD2ui64;
        g_menuFlow.SetState(0x94413FA737AAA797ui64, 0);
        if (g_race.mode == 5) {
            g_race.thing = &g_feLoader;
            g_race.state = 6;
        }
        g_fe_567822 = false;
    }
    int n = 0;
    do {
        if (ids[n] == -1) {
            ids[n] = from;
            break;
        }
        n++;
    } while (n < 8);
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (!p)
            continue;
        int j = 0;
        do {
            if (ids[j] == p->id)
                goto next;
            j++;
        } while (j < 8);
        if (!(p->m_bd0 & 1)) {
            p->m_peers.id = list.id;
            p->m_peers.time = list.time;
            for (int k = 0; k < 8; k++)
                p->m_peers.ids[k] = ids[k];
            int clock = g_netClock;
            if ((short)clock == -1)
                clock = 0;
            if (p->m_bd0 & 2)
                p->m_bd0 &= ~2;
            p->m_bdc = (unsigned short)clock;
            p->m_bd3 = 0xB;
            p->m_bd2 = 1;
            p->m_bd0 |= 1;
        }
    next:;
    }
    session->m_30DE8 = list.id;
    session->m_30DE4 = list.time;
    session->m_30DEC = true;
}

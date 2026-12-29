// Message handlers of the online session. Each is called with the message and the session and first finds the other player by
// id: the sender of a message that came (senderId), or the one who got ours (receiverId; HandleSnapHeaderDelivered and
// HandleSnapBlockDelivered, whose first argument is 0 for a refusal; they don't look at it).
#include "core/inobject.h"
#include "net/netsession.h"
#include "core/conv.h"
#include "core/defs.h"
#include "game/b3game.h"
#include "app/feloader.h"
#include "cg1/statemachine.h"
#include "app/racetask.h"
#include "frontend/screenmgr.h"
#include "frontend/menuflow.h"
#include "frontend/online/onlinefe.h"
#include "frontend/loadscreen.h"
#include "fx/fxtypes.h"
#include "gamemodes/onlinemodeglobals.h"
#include "game/racers.h"
#include "score/scoreprogress.h"
#include "vehicle/snapshotbuffer.h"
#include <string.h>

// How the sender's console reaches the players (type 9, src/net/netmsgpeers.cpp).
struct CNetMsgNATData : CNetMsgHeader
{
    int ids[8];                   // +0x10
    int states[8];                   // +0x30

    bool Receive(int *outIds, int *outStates);
};

static __forceinline CNetPlayer *FindSender(CNetSession *session, int id)
{
    if (id == session->m_localPlayerId)
        return 0;
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i] && session->m_players[i]->id == id)
            return session->m_players[i];
    return 0;
}

#include "game/snapshotin.h"        // g_snapshotIn.data (0x004D5148), the incoming snapshot buffer

// Message whose payload sits in a variable-length block (src/net/netmsgsnapshot.cpp).
struct CNetMsgData : CNetMsgHeader
{
    int  size;                  // +0x10
    int  offset;                // +0x14 where the payload goes in the snapshot buffer
    char data[1];               // +0x18

    bool Receive(void *out);
};

// FUNCTION: 0x000fe170
// Copies a block of the snapshot (the recording of the best crash, sent by the player who had it) into the shared buffer. Only a
// block that lies behind the last one is taken, which also leaves out one that comes twice.
void HandleSnapBlock(CNetMsgData *msg, int unused, CNetSession *session)
{
    CNetPlayer *player = FindSender(session, msg->senderId);
    char *buf = g_snapshotIn.data;
    if (buf && player) {
        int off = msg->offset;
        if (off > player->m_snapshotOffset) {
            msg->Receive(buf + off);
            player->m_snapshotOffset = off;
        }
    }
}

// A player confirmed the header of our snapshot: its pieces can follow.
// FUNCTION: 0x000fe1e0
void HandleSnapHeaderDelivered(int delivered, CNetMsgHeader *msg, CNetSession *session)
{
    if (msg->receiverId != session->m_localPlayerId) {
        int i = 0;
        if (0 < session->m_numPlayers) {
            CNetPlayer **pp = session->m_players;
            while (*pp == 0 || (*pp)->id != msg->receiverId) {
                i++;
                pp++;
                if (!(i < session->m_numPlayers))
                    return;
            }
            CNetPlayer *player = session->m_players[i];
            if (player)
                player->m_snapHeaderAcked = 1;
        }
    }
}

// FUNCTION: 0x000fe230
// A player confirmed a piece of our snapshot: remembers the newest stamp confirmed (16-bit clock, 0xFFFF = none yet), for
// which SendSnapshotStep (0x1024C0) waits.
void HandleSnapBlockDelivered(int delivered, CNetMsgHeader *msg, CNetSession *session)
{
    if (msg->receiverId != session->m_localPlayerId) {
        int i = 0;
        if (0 < session->m_numPlayers) {
            CNetPlayer **pp = session->m_players;
            while (*pp == 0 || (*pp)->id != msg->receiverId) {
                i++;
                pp++;
                if (!(i < session->m_numPlayers))
                    return;
            }
            CNetPlayer *player = session->m_players[i];
            if (player) {
                unsigned short last = player->m_snapAckedStamp;
                if (last == 0xFFFF
                    || (msg->stamp < 0x5555 && last > 0xAAAA)
                    || ((last >= 0x5555 || msg->stamp <= 0xAAAA) && msg->stamp > last))
                    player->m_snapAckedStamp = msg->stamp;
            }
        }
    }
}

// FUNCTION: 0x000fe2c0
// A player tells which other consoles he can reach; the lobby reads it from his record.
void NATDataMessageArrivedCallback(CNetMsgNATData *msg, int unused, CNetSession *session)
{
    if (msg->senderId != session->m_localPlayerId) {
        for (int i = 0; i < session->m_numPlayers; i++) {
            CNetPlayer *p = session->m_players[i];
            if (p && p->id == msg->senderId) {
                if (session->m_players[i] == 0)
                    return;
                msg->Receive(session->m_players[i]->m_receivedPeerIds, session->m_players[i]->m_receivedPeerStates);
                return;
            }
        }
    }
}

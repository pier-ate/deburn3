// Receive handlers of the online session (config/tu_split.csv tu 357, 0xFDB40-0xFE320). Each is
// called with the received message and the session (cdecl: msg, unused, session) and first finds
// the sending player by id.
#include "net/netsession_min.h"
#include "core/conv.h"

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

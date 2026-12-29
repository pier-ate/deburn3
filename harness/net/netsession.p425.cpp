// Stand-ins for the callees of 0xFC3D0, 0xFCB30, 0xFCB90, 0xFCD60, 0xFD490 and 0xFD6B0 (p425_net).
#include <string.h>
#include "core/conv.h"
#include "net/netsession.h"
#include "cg1/netclock.h"
#include "net/recentplayers.h"
#include "cg1/netpeers.h"
#include "common/pin.h"

static void (*volatile q_fp)();
static volatile int q_sink[16];
static volatile int q_cnt;

// 0x1B7240: player=EAX, id=ECX.
void UnRegisterMessageType(CNetPlayer *player, int id)
{
    // Leaves EAX (the player) alone, as the real body does: the caller reuses it for the second call.
    q_sink[4] = (int)player << id;                       // pins id in ECX
    for (int i = 0; i < player->m_numMsgSlots; i++) {
        if (player->m_sendSlots[i].type == id) {
            player->m_sendSlots[i].type = -1;
            player->m_numMsgSlots--;
        }
    }
}

// 0x1B6840: this=EAX, id=ECX.
void SPeerSlot::Reset(int id)
{
    q_sink[0] += (int)this << id;
    q_fp();
}

// 0x1B79C0: this=EAX.
void CNetSession::DestructManager()
{
    q_sink[1] = (int)this;
    q_fp();
}

// 0xFBF50: this=ESI (kept), calls out.
void CNetSession::ResetMessages()
{
    q_fp();
    q_sink[2] = m_numPlayers;
    q_sink[3] = m_managerStep;
}

// 0x1B8D70: this on the stack (ret 4).
void CNetMsgPairTable::UnregisterAll()
{
    CONV_STACK_THIS();
    q_sink[4] = (int)this;
    q_fp();
}

// 0x1B88F0: this=EAX.
void SNetMsgPair::Unregister()
{
    q_sink[5] = (int)this;
    q_fp();
}

// 0x1B8820: this=EDI.
void CNetClockSync::Start()
{
    int v = q_cnt;
    q_fp();
    q_sink[6] = v + m_replies;
    q_fp();
    q_sink[7] = v + m_numOffsets;
    q_fp();
    q_sink[7] += v + m_lastStamp;
}

static int *volatile q_arr;
// 0x1B8CE0: this=EBX (used after a call and twice after a loop, never inside it).
void CNetMsgPairTable::RegisterAll()
{
    q_fp();
    q_sink[8] = (int)m_pairs;
    int *p = q_arr;
    for (int n = q_cnt; n; n--, p++) {
        q_fp();
        *p = n;
    }
    q_sink[9] = (int)m_session;
    q_sink[9] += (int)m_pairs;
}

// 0x1B7AB0: this=ECX, id on the stack (ret 4).
void CNetSession::SetGameID(int id) { CONV_STACK(id); q_sink[10] = (int)this + id; q_fp(); }
typedef void (CNetSession::*PFN_Q1)(int);
PIN_METHOD(CNetSession, SetGameID, PFN_Q1);

struct SPlayerInitQ { virtual void Init(int a1, int a2, void *transport, int id, int a3); };

// 0x1B7D80: this=EAX, id=EBX, three stack arguments (ret 0xC).
void CNetSession::RegisterPlayer(int id, int a1, int a2, int a3)
{
    CONV_STACK(a1);
    CONV_STACK(a2);
    CONV_STACK(a3);
    // Shaped like the real body (online/netpeers): a search of the pending list, then a virtual Init.
    char *b = (char *)this;
    CNetPlayer **conns = (CNetPlayer **)(b + 0x50);
    for (int i = 0; i < *(int *)(b + 0x70); i++) {
        if (conns[i] && conns[i]->m_numMsgSlots == a3) {
            m_players[m_numPlayers] = conns[i];
            conns[i] = 0;
            m_numPlayers++;
            return;
        }
    }
    (*(int *)(b + 0x4C))--;
    SPlayerInitQ *p = *(SPlayerInitQ **)(b + 0x2C + *(int *)(b + 0x4C) * 4);
    m_players[m_numPlayers] = (CNetPlayer *)p;
    m_numPlayers++;
    p->Init(a1, a2, *(void **)(b + 0x7C), id, a3);
    memcpy((void *)q_sink, q_arr, 0x40);              // rep movs: keeps id out of ESI/EDI
    for (int j = 0; j < 8; j++) {
        if (q_sink[j] < 0) {
            q_sink[j] = id;
            q_fp();
            break;
        }
    }
    q_sink[13] = id;
}

// 0x1B7E70: this=EDI, id=EBX (the real body).
CNetPlayer *CNetSession::FindPlayer(int id)
{
    if (id == m_localPlayerId)
        return 0;
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i] && m_players[i]->id == id)
            return m_players[i];
    return 0;
}

// 0x1B86A0: this=ESI (kept), calls out.
void CNetSession::FinalisePlayerList()
{
    q_fp();
    q_sink[14] = (int)this;
    q_fp();
    q_sink[14] += (int)this;
}

// 0xFEF30: this=ESI, name=EDI.
void CRecentPlayers::Add(const char *name)
{
    // The real body (net/recentplayers).
    unsigned char i;
    for (i = 0; i < count; i++) {
        if (_stricmp(names[i], name) == 0)
            return;
    }
    if (count == 10) {
        for (i = 0; i < count - 1; i++)
            strncpy(names[i], names[i + 1], 16);
        count--;
    }
    strncpy(names[count], name, 16);
    if (count < 10)
        count++;
}

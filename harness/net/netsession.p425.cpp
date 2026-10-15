// Stand-ins for the callees of 0xFC3D0, 0xFCB30, 0xFCB90, 0xFCD60, 0xFD490 and 0xFD6B0 (p425_net).
#include "core/conv.h"
#include "net/netsession_min.h"
#include "cg1/netclock.h"
#include "net/recentplayers.h"
#include "cg1/netpeers.h"
#include "common/pin.h"

static void (*volatile q_fp)();
static volatile int q_sink[16];
static volatile int q_cnt;

// 0x1B7240: player=EAX, id=ECX.
void NetPlayerRemoveSlot(CNetPlayer *player, int id)
{
    // Leaves EAX (the player) alone, as the real body does: the caller reuses it for the second call.
    q_sink[4] = (int)player << id;                       // pins id in ECX
    for (int i = 0; i < player->m_numMsgSlots; i++) {
        if (player->m_inSlots[i].state == id) {
            player->m_inSlots[i].state = -1;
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
void CNetSession::Func_1B79C0()
{
    q_sink[1] = (int)this;
    q_fp();
}

// 0xFBF50: this=ESI (kept), calls out.
void CNetSession::ResetMessages()
{
    q_fp();
    q_sink[2] = m_numPlayers;
    q_sink[3] = m_state0;
}

// 0x1B8D70: this on the stack (ret 4).
void CNetMsgPairTable::UnregisterAll()
{
    CONV_STACK_THIS();
    q_sink[4] = (int)this;
    q_fp();
}

// 0x1B88F0: this=EAX.
void SNetMsgPair::Func_1B88F0()
{
    q_sink[5] = (int)this;
    q_fp();
}

// 0x1B8820: this=EDI.
void CNetClockSync::Func_1B8820()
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
void CNetSession::Func_1B7AB0(int id) { CONV_STACK(id); q_sink[10] = (int)this + id; q_fp(); }
typedef void (CNetSession::*PFN_Q1)(int);
PIN_METHOD(CNetSession, Func_1B7AB0, PFN_Q1);

// 0x1B7D80: this=EAX, id=EBX, three stack arguments (ret 0xC).
void CNetSession::Func_1B7D80(int id, int a1, int a2, int a3)
{
    CONV_STACK(a1);
    CONV_STACK(a2);
    CONV_STACK(a3);
    q_sink[11] = (int)this + a1 + a2 + a3;
    q_fp();
    q_sink[12] = id;
    q_fp();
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
void CNetSession::Func_1B86A0()
{
    q_fp();
    q_sink[14] = (int)this;
    q_fp();
    q_sink[14] += (int)this;
}

// 0xFEF30: this=ESI, name=EDI.
void CRecentPlayers::Add(const char *name)
{
    q_fp();
    q_sink[15] = count;
    q_fp();
    q_sink[15] += name[0];
}

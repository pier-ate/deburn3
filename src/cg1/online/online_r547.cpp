// online_r547: the game's source file of row 547 of config/xcu/header_profiles.csv. Part of online_009.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include "core/consts/oldnames.h"
#include <string.h>
#include "cg1/peerjoin.h"
#include "core/conv.h"

// The player's first message slot in use, or 0.
static inline unsigned char *FirstLiveIn(const SJoinPlayerView *player)
{
    for (int i = 0; i < player->m_numMsgSlots; i++)
        if (player->m_inSlots[i].m_state == 2)
            return player->m_inSlots[i].m_msg;
    return 0;
}

static inline unsigned char *FirstLiveOut(const SJoinPlayerView *player)
{
    for (int i = 0; i < player->m_numMsgSlots; i++)
        if (player->m_outSlots[i].m_state == 2)
            return player->m_outSlots[i].m_msg;
    return 0;
}

// FUNCTION: 0x001be9b0
void __stdcall ClearPendingSends(CPeerJoin *join)
{
    if (!join->m_clearPending)
        return;
    for (int i = 0; i < join->m_session->m_numPlayers; i++) {
        SJoinPlayerView *player = join->m_session->m_players[i];
        if (player) {
            unsigned char *in = FirstLiveIn(player);
            unsigned char *out = FirstLiveOut(player);
            *in &= ~1;
            *out &= ~1;
        }
    }
}

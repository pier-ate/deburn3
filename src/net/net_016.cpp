// Session vote count (provisional; config/tu_split.csv tu 360, 0xFEE80-0xFEEE0, .CRT$XCU segment
// 341; header blocks H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "net/netsession_min.h"

static int s_flaggedPlayers;            // 0x0047892C
static int s_players;                   // 0x00478930

// FUNCTION: 0x000fee80
bool CountPlayer(void *ctx, int a, int b, int c, int d, unsigned flags)     // not static: the final link's /ORDER needs the name, LNK4037
{
    if (flags & 2)
        s_flaggedPlayers++;
    s_players++;
    return true;
}

// FUNCTION: 0x000feea0
// True while fewer than half of the players have flag bit 1 set.
bool FewerThanHalfFlagged(void *ctx, int id)
{
    s_flaggedPlayers = 0;
    s_players = 0;
    g_netSession.m_lobby.QueryPlayers(0, id, 0, 100, CountPlayer, ctx);
    if (s_flaggedPlayers < s_players / 2)
        return true;
    return false;
}

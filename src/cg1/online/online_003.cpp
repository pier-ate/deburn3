// Lobby client: opening a rank query, config/tu_split.csv tu 535. The CSV range starts at
// 0x1BCDD0, which is the tail of 0x1BCA20 (a lobby error-code switch in the lobby client's own
// file); the only function of this TU is 0x1BD0A0, and it probably shares a file with tu 536.
#include "cg1/lobbyclient.h"

// FUNCTION: 0x001bd0a0
bool CLobbyClient::OpenRankQuery(const char *product)
{
    m_rankQuery = RankQueryCreate(m_lobby, 0);
    RankQueryOpen(m_rankQuery, product, LobbyCallback, this);
    m_aborted = false;
    m_failed = false;
    m_resultReady = false;
    m_resultCount = 0;
    m_busy = true;
    return true;
}

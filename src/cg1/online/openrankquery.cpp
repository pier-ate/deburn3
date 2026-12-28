// Lobby client: opening a leaderboard (rank) query. Probably one source file with rankrequests.cpp in the game.
#include "cg1/lobbyclient.h"

// FUNCTION: 0x001bd0a0
bool CLobbyClient::OpenRankQuery(const char *product)
{
    m_rankQuery = RankQueryCreate(m_lobby, 0);
    RankQueryOpen(m_rankQuery, product, LobbyCallback, this);
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    m_busy = true;
    return true;
}

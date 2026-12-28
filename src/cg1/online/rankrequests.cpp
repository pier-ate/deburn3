// Lobby client leaderboard (rank) queries.
#include "cg1/lobbyclient.h"

enum { RANK_AROUND_TOP = -0x5d };

// FUNCTION: 0x001bd0e0
bool CLobbyClient::CloseRankQuery()
{
    if (m_rankQuery) {
        if (GetLobbyStatus() != LOBBYREQ_DONE) {
            if (RankQueryStatus(m_rankQuery, RANKSEL_CATEGORIES) == 0
                || RankQueryStatus(m_rankQuery, RANKSEL_LIST) == 0)
                m_requestDone = true;
        }
        if (m_rankQuery) {
            RankQueryDestroy(m_rankQuery);
            m_rankQuery = 0;
        }
    }
    return true;
}

// FUNCTION: 0x001bd150
int CLobbyClient::RequestRankRange(int board, int column, int sort, int around, int count)
{
    RankQueryReset(m_rankQuery, 1);
    if (RankQuerySelectBoard(m_rankQuery, board, column, sort) != 0)
        return LOBBYREQ_FAILED;
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_resultReady = false;
    m_lastError = 0;
    if (RankQueryRequest(m_rankQuery, 0, around, count, 0, 0, LobbyCallback, this) != 0)
        return LOBBYREQ_FAILED;
    return GetLobbyStatus();
}

// FUNCTION: 0x001bd1d0
int CLobbyClient::RequestRankTop(int board, int column, int sort, int count)
{
    RankQueryReset(m_rankQuery, 1);
    if (RankQuerySelectBoard(m_rankQuery, board, column, sort) != 0)
        return LOBBYREQ_FAILED;
    m_requestDone = false;
    m_failed = false;
    m_resultReady = false;
    m_lastError = 0;
    m_busy = true;
    if (RankQueryRequest(m_rankQuery, 0, RANK_AROUND_TOP, count, 0, 0, LobbyCallback, this) != 0)
        return LOBBYREQ_FAILED;
    return GetLobbyStatus();
}

// FUNCTION: 0x001bd250
int CLobbyClient::RequestRankUsers(int board, int column, int sort, int around, const void *users,
                                   int numUsers)
{
    RankQueryReset(m_rankQuery, 1);
    if (RankQuerySelectBoard(m_rankQuery, board, column, sort) != 0)
        return LOBBYREQ_FAILED;
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_resultReady = false;
    m_lastError = 0;
    if (RankQueryRequest(m_rankQuery, 0, around, numUsers, users, numUsers, LobbyCallback, this) != 0)
        return LOBBYREQ_FAILED;
    return GetLobbyStatus();
}

// FUNCTION: 0x001bd2d0
// The local user: an empty name (looked up by the library as "me").
int CLobbyClient::RequestRankSelf(int board, int column, int sort)
{
    char self[2];
    self[0] = 0;
    self[1] = 0;
    const char *users = self;
    RankQueryReset(m_rankQuery, 1);
    if (RankQuerySelectBoard(m_rankQuery, board, column, sort) != 0)
        return LOBBYREQ_FAILED;
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_resultReady = false;
    m_lastError = 0;
    if (RankQueryRequest(m_rankQuery, 0, 0, 1, &users, 1, LobbyCallback, this) != 0)
        return LOBBYREQ_FAILED;
    return GetLobbyStatus();
}

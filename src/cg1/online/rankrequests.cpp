// Lobby client leaderboard (rank) queries.
#include "cg1/lobbyclient.h"

enum { RANK_START_OWN_PLACE = -0x5d };      // instead of a first row: the rows around the player himself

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

// The requests below select a leaderboard by three numbers, one per level of the server's lists: the group (0 around the player,
// 1 from the top, 2 friends), the board and its entry (track or junction). LOBBYREQ_FAILED when there is none, or not sent.

// The rows from `start` on; count -1: as many as the server likes.
// FUNCTION: 0x001bd150
int CLobbyClient::RequestRankRange(int group, int board, int entry, int start, int count)
{
    RankQueryReset(m_rankQuery, 1);
    if (RankQuerySelectBoard(m_rankQuery, group, board, entry) != 0)
        return LOBBYREQ_FAILED;
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    if (RankQueryRequest(m_rankQuery, 0, start, count, 0, 0, LobbyCallback, this) != 0)
        return LOBBYREQ_FAILED;
    return GetLobbyStatus();
}

// Asks for the rows around the player's own place ("my leaderboard").
// FUNCTION: 0x001bd1d0
int CLobbyClient::RequestRankAroundSelf(int group, int board, int entry, int count)
{
    RankQueryReset(m_rankQuery, 1);
    if (RankQuerySelectBoard(m_rankQuery, group, board, entry) != 0)
        return LOBBYREQ_FAILED;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    m_busy = true;
    if (RankQueryRequest(m_rankQuery, 0, RANK_START_OWN_PLACE, count, 0, 0, LobbyCallback, this) != 0)
        return LOBBYREQ_FAILED;
    return GetLobbyStatus();
}

// The rows of the players named (the friends).
// FUNCTION: 0x001bd250
int CLobbyClient::RequestRankUsers(int group, int board, int entry, int start, const void *users,
                                   int numUsers)
{
    RankQueryReset(m_rankQuery, 1);
    if (RankQuerySelectBoard(m_rankQuery, group, board, entry) != 0)
        return LOBBYREQ_FAILED;
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    if (RankQueryRequest(m_rankQuery, 0, start, numUsers, users, numUsers, LobbyCallback, this) != 0)
        return LOBBYREQ_FAILED;
    return GetLobbyStatus();
}

// FUNCTION: 0x001bd2d0
// The player's own row: an empty name, which the library sends as "$".
int CLobbyClient::RequestRankSelf(int group, int board, int entry)
{
    char self[2];
    self[0] = 0;
    self[1] = 0;
    const char *users = self;
    RankQueryReset(m_rankQuery, 1);
    if (RankQuerySelectBoard(m_rankQuery, group, board, entry) != 0)
        return LOBBYREQ_FAILED;
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    if (RankQueryRequest(m_rankQuery, 0, 0, 1, &users, 1, LobbyCallback, this) != 0)
        return LOBBYREQ_FAILED;
    return GetLobbyStatus();
}

// The real bodies of the callees of CB3OnlineRecordsDisplayMenuPage::RequestRows (0xB0AC0): the lobby rank requests
// (src/cg1/online/rankrequests.cpp) and the buddy roster queries (online_007 / online/buddyclient). The EA library
// functions below them are opaque stand-ins (rankings.buddy.nogl.cpp).
#include <string.h>
#include "frontend/online/rankings.h"
#include "net/netsession_min.h"
#include "cg1/buddyclient.h"
#include "cg1/lobbyclient.h"

enum { RANK_AROUND_TOP = -0x5d };

// 0x1BD150
int CLobbyClient::RequestRankRange(int board, int column, int sort, int around, int count)
{
    RankQueryReset(m_rankQuery, 1);
    if (RankQuerySelectBoard(m_rankQuery, board, column, sort) != 0)
        return LOBBYREQ_FAILED;
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    if (RankQueryRequest(m_rankQuery, 0, around, count, 0, 0, LobbyCallback, this) != 0)
        return LOBBYREQ_FAILED;
    return GetLobbyStatus();
}

// 0x1BD1D0
int CLobbyClient::RequestRankAroundSelf(int board, int column, int sort, int count)
{
    RankQueryReset(m_rankQuery, 1);
    if (RankQuerySelectBoard(m_rankQuery, board, column, sort) != 0)
        return LOBBYREQ_FAILED;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    m_busy = true;
    if (RankQueryRequest(m_rankQuery, 0, RANK_AROUND_TOP, count, 0, 0, LobbyCallback, this) != 0)
        return LOBBYREQ_FAILED;
    return GetLobbyStatus();
}

// 0x1BD250
int CLobbyClient::RequestRankUsers(int board, int column, int sort, int around, const void *users,
                                   int numUsers)
{
    RankQueryReset(m_rankQuery, 1);
    if (RankQuerySelectBoard(m_rankQuery, board, column, sort) != 0)
        return LOBBYREQ_FAILED;
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    if (RankQueryRequest(m_rankQuery, 0, around, numUsers, users, numUsers, LobbyCallback, this) != 0)
        return LOBBYREQ_FAILED;
    return GetLobbyStatus();
}

// 0x1BDC90
int CBuddyClient::GetBuddyName(int index, char *out)
{
    BuddyRosterT *entry = BuddyApiGetRoster(m_ref, index);
    if (entry == 0)
        return 5;
    strncpy(out, BuddyRosterName(entry), 0x10);
    return 0;
}

// 0x1BE360
int CBuddyClient::IsFriend(const char *name, bool *out)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry == NULL) {
        *out = false;
        return 5;
    }
    *out = BuddyRosterIsFriend(entry) == 1;
    return 0;
}

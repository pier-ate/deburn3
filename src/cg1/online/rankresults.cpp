// Lobby client: rank results, ranking submission and leaving a game.
#include <stdio.h>
#include <string.h>
#include "cg1/lobbyclient.h"
#include "eaonline/lobbygame.h"

// FUNCTION: 0x001bd370
// One column of a row of the leaderboard as text. LOBBYREQ_DONE, or LOBBYREQ_FAILED when there is no such row or column.
int CLobbyClient::GetRankField(int column, int entry, char *buf, int size)
{
    if (entry >= 0 && entry < RankQueryCount(m_rankQuery))
        return RankQueryGetField(m_rankQuery, column, entry, buf, size) ? LOBBYREQ_DONE : LOBBYREQ_FAILED;
    return LOBBYREQ_FAILED;
}

// FUNCTION: 0x001bd3c0
// The entry flagged as the local user's (flag bit 0), or -1.
int CLobbyClient::FindOwnRankEntry()
{
    for (int i = 0; i < RankQueryCount(m_rankQuery); i++) {
        unsigned flags;
        if (RankQueryGetFlags(m_rankQuery, i, &flags) != 0)
            return -1;
        if (flags & 1)
            return i;
    }
    return -1;
}

// FUNCTION: 0x001bd420
// Builds the ranking record (time, reporter, authority, venue, then name/team/weight per player)
// followed by the race results, and sends it as a 'rank' command.
int CLobbyClient::SubmitRanking(char *record, const char *results, int size)
{
    *record = 0;
    TagFieldSetDate(record, size, "WHEN", g_lobbyPlayInfo.uWhen);
    TagFieldSetString(record, size, "REPT", m_userName);
    TagFieldSetString(record, size, "AUTH", g_lobbyPlayInfo.aAuth);
    TagFieldSetNumber(record, size, "VENUE", 0);
    for (int i = 0; i < g_lobbyPlayInfo.iCount; i++) {
        char tag[32];
        sprintf(tag, "NAME%d", i);
        TagFieldSetString(record, size, tag, g_lobbyPlayInfo.aOpp[i].aName);
        sprintf(tag, "TEAM%d", i);
        TagFieldSetNumber(record, size, tag, i);
        sprintf(tag, "WEIGHT%d", i);
        TagFieldSetNumber(record, size, tag, 0);
    }
    strncat(record, results, size);
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    LobbyApiRequest(m_lobby, LOBBYCMD_RANK, record, LobbyCallback, this);
    return GetLobbyStatus();
}

// FUNCTION: 0x001bd550
// The game's owner deletes it; anyone else leaves.
int CLobbyClient::LeaveGame()
{
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", m_game->m_name);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "FORCE", "1");
    if (IsGameOwner())
        LobbyApiRequest(m_lobby, LOBBYCMD_GAMEDELETE, g_lobbyRecord, LobbyGameCallback, this);
    else
        LobbyApiRequest(m_lobby, LOBBYCMD_GAMELEAVE, g_lobbyRecord, LobbyGameCallback, this);
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    m_busy = true;
    return GetLobbyStatus();
}

// FUNCTION: 0x001bd5f0
int CLobbyClient::MoveToLobby()
{
    char *record = g_lobbyRecord;
    *record = 0;
    LobbyApiRequest(m_lobby, LOBBYCMD_MOVE, record, LobbyCallback, this);
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    m_busy = true;
    return GetLobbyStatus();
}

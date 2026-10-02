// Lobby client: player feedback, web text download and game locking, config/tu_split.csv tu 538.
#include <string.h>
#include "cg1/lobbyclient.h"

// FUNCTION: 0x001bd630
// persona is reloaded from its stack slot at every use in the game, as if its address escaped
// (debug code, presumably); a volatile parameter reproduces that.
void CLobbyClient::ReportPlayer(int feedback, const char *volatile persona)
{
    const char *type;
    switch (feedback) {
    case FEEDBACK_HONEST:       type = "honest"; break;
    case FEEDBACK_GOOD_SESSION: type = "goodsession"; break;
    case FEEDBACK_BAD_NAME:     type = "badname"; break;
    case FEEDBACK_LANGUAGE:
    case FEEDBACK_LANGUAGE_VOICE:
                                type = "language"; break;
    case FEEDBACK_CHEATING:     type = "cheating"; break;
    case FEEDBACK_SCREAMING:    type = "screaming"; break;
    case FEEDBACK_HARASSMENT:   type = "harassment"; break;
    default:                    type = persona; break;
    }
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "PERS", persona);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "TYPE", type);
    LobbyApiSend(m_lobby, LOBBYCMD_REPORT, g_lobbyRecord, 0, 0);
}

// FUNCTION: 0x001bd6f0  (NONMATCHING: register allocation only (which scratch register takes each field load); layout and order match)
// Polls the web text transfer. Returns the text length when complete, 0 while in progress, and a
// negative value on error, on timeout, or when the server sent an HTML page instead of text.
int CLobbyClient::ReceiveWebText()
{
    if (--m_webPollsLeft <= 0)
        return -1;
    ProtoHttpUpdate(m_webHttp);
    if (m_webSize <= 0) {
        m_webSize = ProtoHttpStatus(m_webHttp, HTTPSEL_BODY_SIZE);
        if (m_webSize <= 0)
            return 0;
    }
    if (m_webText == 0)
        m_webText = (char *)g_onlineAlloc(m_webSize + 1, 0);
    int received = ProtoHttpRecv(m_webHttp, m_webText + m_webReceived, 1, m_webSize - m_webReceived);
    if (received < 0)
        return received;
    m_webReceived += received;
    if (m_webReceived + 1 < m_webSize)
        return 0;
    const char *doctype = "<!DOCTYPE";
    const char *html = "<html>";
    if (_strnicmp(m_webText, doctype, strlen(doctype)) == 0)
        return -1;
    if (_strnicmp(m_webText, html, strlen(html)) == 0)
        return -1;
    m_webText[m_webReceived] = 0;
    return m_webReceived;
}

// FUNCTION: 0x001bd830
void CLobbyClient::FreeWebText()
{
    if (m_webText) {
        g_onlineFree(m_webText);
        m_webText = 0;
    }
    if (m_webHttp) {
        ProtoHttpDestroy(m_webHttp);
        m_webHttp = 0;
    }
}

// FUNCTION: 0x001bd870
int CLobbyClient::UnlockGame()
{
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", m_game->m_name);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "SYSFLAGS", m_game->m_sysFlags & ~LOBBYGAME_SYSFLAG_LOCKED);
    LobbyApiSend(m_lobby, LOBBYCMD_GAMESET, g_lobbyRecord, LobbyCallback, this);
    m_aborted = false;
    m_failed = false;
    m_resultReady = false;
    m_resultCount = 0;
    m_busy = true;
    return GetRequestStatus();
}

// FUNCTION: 0x001bd8f0
int CLobbyClient::LockGame()
{
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", m_game->m_name);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "SYSFLAGS", m_game->m_sysFlags | LOBBYGAME_SYSFLAG_LOCKED);
    LobbyApiSend(m_lobby, LOBBYCMD_GAMESET, g_lobbyRecord, LobbyCallback, this);
    m_aborted = false;
    m_failed = false;
    m_resultReady = false;
    m_resultCount = 0;
    m_busy = true;
    return GetRequestStatus();
}

// FUNCTION: 0x001bd970
// Looks an id up in the list at m_3f0 (entries start with the id) and returns the entry's
// record at +0x198, or 0.
void *CLobbyClient::FindListEntry(int id)
{
    LobbyListUpdate(m_3f0);
    for (int i = 0; i < LobbyListCount(m_3f0); i++) {
        int *entry = (int *)LobbyListGet(m_3f0, i);
        if (entry && *entry == id)
            return (char *)entry + 0x198;
    }
    return 0;
}

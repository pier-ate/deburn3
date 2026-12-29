// The list of online lobbies to choose from (CB3OnlineLobbySelectPage). Opened with a lobby's number it only goes there.
// "Room" in the names means a lobby.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/inobject.h"
#include "frontend/online/lobbylist.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "net/netsession.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "frontend/screenmgr.h"
#include "frontend/online/boardinput.h"                // g_frontEndShared.m_strings.m_next
#include "frontend/helpbar.h"
#include "cg1/lobbyclient.h"
#include "audio/sfxplayer.h"
#include "frontend/online/onlinefe.h"
#include "frontend/fecommon.h"
#include "frontend/felist.h"
#include "game/b3game.h"
#include <string.h>

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krBoxMidX = krMenuPageCentreX;                              // 0x0056EC3C 320
const float krWaitBoxOriginY = krLayoutCentreY;                         // 0x0056EC18 240
const float krInviteBoxWidth = 610.0f - krBoxMidX;                      // 0x0056EC1C 290
const float krRoomTextOffsetY = 275.0f - krWaitBoxOriginY;              // 0x0056EC94 35

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants259(float r) { return r * krPopupWidth; }

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// FUNCTION: 0x000a4900 ?Activate@CB3OnlineLobbySelectPage@@
// Makes this the current screen: the row text buffers and title, then the list of the lobbies (roomId = -1), or
// the way to lobby `roomId`: at once, to a friend who is there, or after leaving the game that is running.
bool CB3OnlineLobbySelectPage::Activate(int roomId, bool toFriend)
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    SetCurrentScreen(this);
    if (!g_sfx.m_verticalStarted) {
        g_sfx.m_verticalStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(g_sfx.m_gameBank, SOUND_VERTICAL, 0.6f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_VERTICAL, 0.6f, 1.0f, false, 0.0f);
    }
    // Room for the names of the lobbies and for the help text.
    CMenuItem *items = (CMenuItem *)m_cells;
    unsigned short **rows = m_rows;
    for (int n = 100; n != 0; n--) {
        unsigned short *row = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x10;
        *rows++ = row;
        items->text = row;
        items->disabled = false;
        items++;
    }
    unsigned short *playersText = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x20;
    m_text = playersText;
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_LOBBY_SELECT]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    // The list: "retrieving games" until the server has sent the lobbies.
    if (roomId == -1) {
        CFeHelpText *help = &g_singleHelp;
        const unsigned short *helpText = g_textBank->strings[TEXT_RETRIEVING_GAMES];
        help->list.pos = 0;
        help->text = helpText;
        help->list.count = 1;
        g_widgetMgr.m_helpBar.SetHelp(help, krPopupTop, &help->list, 1);
        g_widgetMgr.m_promptBar.Refresh();
        g_widgetMgr.m_globe.Show();
        g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
        m_state = STATE_LIST;
        m_count = 0;
        CFeListPos *list = (CFeListPos *)&m_pos;
        list->pos = 0;
        list->count = 1;
        m_filled = 0;
        m_timer = 0;
        g_netSession.m_lobby.ForAllLobbys(OnlineListEntryCb, this);
        g_widgetMgr.m_scrollVSelect.Setup(list, (CMenuItem *)m_cells);
        return true;
    }
    // A known lobby: leaves the game that is running first; Update enters the lobby after that.
    m_roomId = roomId;
    if (!toFriend) {
        m_state = STATE_LEAVING_GAME;
        if (g_inLobbyGame) {
            g_netSession.ClearAllPlayers();
            g_netSession.m_lobby.LeaveGame();
        }
        const unsigned short *text = g_textBank->strings[TEXT_CONTINUE_TO_LOBBY];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[MSGBOX_TEXT].first <= 9)
            button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].first]];
        if (g_promptButtons[MSGBOX_TEXT].second <= 9)
            button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].second]];
        g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_TEXT, text, button1, button2, ANSWER_NONE, false);
        return true;
    }
    // To a friend: enters the lobby at once.
    const unsigned short *text = g_textBank->strings[TEXT_JOINING_FRIEND];
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[MSGBOX_CANCEL].first <= 9)
        button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_CANCEL].first]];
    if (g_promptButtons[MSGBOX_CANCEL].second <= 9)
        button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_CANCEL].second]];
    g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_CANCEL, text, button1, button2, ANSWER_CANCEL, false);
    m_state = STATE_ENTERING;
    m_roomId = roomId;
    g_netSession.m_lobby.SelectRoom(roomId);
    return true;
}

// FUNCTION: 0x000a4bc0 ?OnlineListEntryCb@@YA_NHPBDHH_NPAX@Z
// ForAllLobbys callback: appends one entry; stops (false) when the list is full. After the last one the list is asked for
// again in 60 frames. The pointer `l` must stay.
bool OnlineListEntryCb(int id, const char *name, int players, int limit, bool last, void *ctx)
{
    CB3OnlineLobbySelectPage *s = (CB3OnlineLobbySelectPage *)ctx;
    s->m_entries[s->m_filled].id = id;
    strncpy(s->m_entries[s->m_filled].name, name, 0x21);
    s->m_entries[s->m_filled].players = players;
    s->m_entries[s->m_filled].limit = limit;
    Utf8ToUnicode(name, s->m_rows[s->m_filled], 0x10);
    int n = ++s->m_filled;
    if (n > s->m_count) {
        CFeListPos *l = (CFeListPos *)&s->m_pos;
        l->pos = 0;
        l->count = (unsigned short)n;
        s->m_count = s->m_filled;
    }
    if (s->m_filled == 100) {
        s->m_timer = 0x3C;
        s->RefreshCounts();
        return false;
    }
    if (last) {
        s->m_timer = 0x3C;
        s->RefreshCounts();
    }
    return true;
}

// The lobby failed (or refused) the request: close the message box, clear the lobby flags and show
// the text of the lobby's error code (m_lastError).
static __forceinline void OnlineListLobbyFailed(CB3OnlineLobbySelectPage *s)
{
    s->m_state = CB3OnlineLobbySelectPage::STATE_FAILED;
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    g_netSession.m_lobby.m_failed = false;
    g_netSession.m_lobby.m_busy = false;
    g_netSession.m_lobby.m_requestDone = true;
    FeSetPrompt(MSGBOX_OK, g_textBank->strings[g_netSession.ErrorTextId(g_netSession.m_lobby.m_lastError)], ANSWER_OK, false);
}

// FUNCTION: 0x000a4cb0 ?Update@CB3OnlineLobbySelectPage@@
// Per-frame update by m_state: waits until the game is left, shows the list (up/down, accept selects a
// lobby, Y opens the friends list, back leaves), waits for the way into the lobby, or shows the failure prompt. The failure of
// STATE_LEAVING_GAME must end in `break`, and STATE_ENTERING must set m_pad last. All ways back out share the code at `back`.
void CB3OnlineLobbySelectPage::Update()
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (m_state) {
    case STATE_LEAVING_GAME:
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_PENDING:
            return;
        case LOBBYREQ_DONE:
            m_state = STATE_ENTERING;
            lobby->CLobbyClient::SelectRoom(m_roomId);
            return;
        case LOBBYREQ_FAILED:
            OnlineListLobbyFailed(this);
            break;
        }
        break;
    case STATE_LIST:
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_DONE:
            if (m_count == 0) {
                m_state = STATE_FAILED;
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_NO_GAMES_FOUND], ANSWER_OK, false);
            }
            break;
        case LOBBYREQ_FAILED:
            OnlineListLobbyFailed(this);
            break;
        }
        if (g_widgetMgr.m_messageBox.m_active) {
            if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_CANCEL) {
                g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
                goto back;
            }
        }
        if (m_count > 0 && g_game.input.MenuAccept(0)) {
            m_roomId = m_entries[m_pos].id;
            lobby->CLobbyClient::SelectRoom(m_roomId);
            m_state = STATE_ENTERING;
            g_widgetMgr.m_prompts.Release();
        } else {
            if (g_game.input.MenuBack(0)) {
                g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
                goto back;
            }
            if ((g_game.input.MenuUp(0) && ((CFeListPos *)&m_pos)->Prev())
                || (g_game.input.MenuDown(0) && ((CFeListPos *)&m_pos)->Next())) {
                RefreshCounts();
                return;
            }
            if (g_game.input.MenuPressedY(0)) {
                g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_LIST;
                g_frontEndShared.m_startFlag = false;
                g_frontEndShared.m_timer = g_feFadeDuration;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
                if (!g_sfx.m_selectStarted) {
                    g_sfx.m_selectStarted = true;
                    if (g_sfx.m_inGame)
                        g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
                    else
                        g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
                }
                return;
            }
        }
        // Asks for the list again when its time is up.
        if (m_timer != 0) {
            m_timer--;
            if (m_timer == 0) {
                m_filled = 0;
                m_timer = 0;
                lobby->CLobbyClient::ForAllLobbys(OnlineListEntryCb, this);
            }
        }
        break;
    case STATE_ENTERING:
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_DONE:
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            if (!g_sfx.m_selectStarted) {
                g_sfx.m_selectStarted = true;
                if (g_sfx.m_inGame)
                    g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
            }
            break;
        case LOBBYREQ_FAILED:
            OnlineListLobbyFailed(this);
            break;
        }
        break;
    case STATE_FAILED:
        if (g_game.input.MenuAccept(0)) {
            if (m_count == 0) {
                g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            back:
                g_frontEndShared.m_startFlag = false;
                g_frontEndShared.m_timer = g_feFadeDuration;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
                if (!g_sfx.m_backStarted) {
                    g_sfx.m_backStarted = true;
                    if (g_sfx.m_inGame)
                        g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
                    else
                        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
                }
            } else {
                m_state = STATE_LIST;
                g_widgetMgr.m_messageBox.DoRelease();
                g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
            }
        }
        break;
    }
}

// FUNCTION: 0x000a5250 ?RefreshCounts@CB3OnlineLobbySelectPage@@
// Shows "<n> players in room of <m>" for the selected lobby in the help bar.
void CB3OnlineLobbySelectPage::RefreshCounts()
{
    unsigned short minus = g_minusSign;
    int value = m_entries[m_pos].players;
    unsigned short *out = m_text;
    if (value < 0) {
        value = -value;
        *out++ = minus;
    }
    out = IntToWStr(out, value, 1, 0);
    out = WStrNCat(out, 0x20, g_textBank->strings[TEXT_PLAYERS_IN_ROOM]);
    value = m_entries[m_pos].limit;
    if (value < 0) {
        value = -value;
        *out++ = minus;
    }
    IntToWStr(out, value, 1, 0);
    g_widgetMgr.m_helpBar.SetText(m_text, 0, 0, 80.0f);
}

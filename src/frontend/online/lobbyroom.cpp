// The online lobby room (screen object at 0x564490): its menu, the chat with its keyboard, the list of players in the
// room and what can be done with one of them (ask as a friend, send a message, mute ...).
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
#include "core/consts/highlightfade.h"
#include "frontend/online/lobbyroom.h"
#include <string.h>
#include "audio/sfxplayer.h"
#include "cg1/unicode.h"
#include "frontend/screenmgr.h"          // g_frontEndShared
#include "frontend/feicons.h"            // CFeSpriteDef::SetupGrid
#include "frontend/barsprites.h"         // CFeSpriteSetup::SetupPanelEx
#include "frontend/scrollbar.h"
#include "frontend/online/messagereply.h"            // SentMailCallback
#include "frontend/online/boardinput.h"              // g_frontEndShared.m_strings.m_next
#include "frontend/online/lobbypage.h"               // ChatMessageCallback
#include "frontend/online/onlinefe.h"                // g_buddyClient, g_onlineLocales
#include "frontend/chatdisplay.h"
#include "cg1/wstring.h"
#include "cg1/buddyclient.h"
#include "net/netsession.h"
#include "core/textbank.h"
#include "game/b3game.h"
#include "core/conv.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krListIndent = 8.0f;

const CVec2 kListAnchor(32.0f, 128.0f);                                 // 0x00405870
const CVec2 kListSize(241.0f, 240.0f);                                  // 0x00405878
const CVec2 kListPivot(0.5f, 0.0f);                                     // 0x00405880
const CVec2 kScrollBarAnchorValue(kListAnchor.x + kListSize.x + 8.0f, kListAnchor.y); // 0x0056EEF0 281 128
const float krScrollBoxHeight = kListSize.y;                            // 0x0056EF10 240
const float krItemExtentX = krTilePixels * 12.0f;                       // 0x0056EEFC 192

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants263(float r) { return r * krPopupWidth; }


// Has the lobby's chat lines sent to this screen's chat box. ONLY-MATCHING: must be a helper of its own, or ChatMessageCallback 0x9F790 changes.
static __forceinline void SetChatCallback(void *screen)
{
    g_netSession.m_lobby.m_chatCb[0] = (int)ChatMessageCallback;
    g_netSession.m_lobby.m_chatCb[1] = (int)screen;
}
#include "core/vec2init.h"

// FUNCTION: 0x000a6ee0 ?Open@CB3OnlineOpenLobbyPage@@QAE_NXZ
// Becomes the current screen: reserves the row texts, shows the lobby's name and the page widgets,
// resets the menu and (unless the player appears offline, BUDDYSTATE_HIDDEN) tells his friends where he is: the texts
// "In room <name>" and "Playing Burnout 3: Takedown".
bool CB3OnlineOpenLobbyPage::Open()
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    unsigned short **row = m_rows;
    int n = 9;
    do {
        unsigned short *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x20;
        *row = text;
        row++;
        n--;
    } while (n != 0);
    unsigned short *text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x20;
    m_rowText = text;
    text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x20;
    m_titleText = text;
    Utf8ToUnicode(g_netSession.m_lobby.m_room + 0x1C, m_titleText, 0x20);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, m_titleText);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_chatDisplay.Prepare(CB3ChatDisplayComponent::STYLE_ROOM);
    SetChatCallback(this);
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    ResetMenu();
    LayoutPlayerTable();

    const unsigned short *format = g_textBank->strings[TEXT_IN_ROOM];
    struct { unsigned short text[30]; const unsigned short *override; } lobbyName;
    lobbyName.override = 0;
    Utf8ToUnicode(g_netSession.m_lobby.m_room + 0x1C, lobbyName.text, 30);
    const unsigned short *name = lobbyName.override;
    if (name == 0)
        name = lobbyName.text;
    unsigned short wide[100];
    WStrFormat(wide, format, name, 0, 0, 0);
    char sameGame[104];
    char otherGame[104];
    UnicodeToUtf8(wide, sameGame, 100);
    UnicodeToUtf8(g_textBank->strings[TEXT_PLAYING_BURNOUT_3], otherGame, 100);
    const char *locale = g_onlineLocales[g_language];
    strncpy(g_buddyClient.m_statusSameGame, sameGame, 100);
    strncpy(g_buddyClient.m_statusOtherGame, otherGame, 100);
    strncpy(g_buddyClient.m_statusLanguage, locale, 3);
    if (g_buddyClient.m_state != BUDDYSTATE_HIDDEN) {
        g_buddyClient.m_state = BUDDYSTATE_ONLINE;
        BuddyApiPresenceDiff(g_buddyClient.m_ref, g_buddyClient.m_statusOtherGame, g_buddyClient.m_statusLanguage);
        BuddyApiPresence(g_buddyClient.m_ref, BUDDYSTATE_ONLINE, g_buddyClient.m_hasHeadset, &g_buddyClient, 0);
    }
    return true;
}

// FUNCTION: 0x000a7130 ?Update@CB3OnlineOpenLobbyPage@@
// The per-frame update: dispatches on the menu state once the screen is fully faded in.
void CB3OnlineOpenLobbyPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    switch ((unsigned char)m_state) {
    case STATE_MENU:
    case STATE_WAITING:
        UpdateMenu();
        return;
    case STATE_CHAT:
        UpdateChat();
        return;
    case STATE_PLAYERLIST:
        UpdateViewPlayers();
        return;
    case STATE_PLAYER_MENU:
        UpdatePlayerSelected();
        return;
    case STATE_ADDING_FRIEND:
        PollFriendPrompt();
        return;
    case STATE_TYPING_MAIL:
        UpdateSendingMail();
        return;
    case STATE_MAIL_SENT:
        PollMailSentPrompt();
        return;
    case STATE_BLOCK_QUESTION:
        PollBlockQuestion();
        return;
    case STATE_LEAVEPROMPT:
        PollLobbyRequest();
        break;
    }
}

// FUNCTION: 0x000a71e0 ?UpdateMenu@CB3OnlineOpenLobbyPage@@
// The main menu, first waiting for the end of a game that was open. Accept runs the selected entry, back leaves the lobby, Y
// opens the friends list.
// "Create game" and "join game" must each carry the whole tail.
void CB3OnlineOpenLobbyPage::UpdateMenu()
{
    if (m_state == STATE_WAITING) {
        // Called through a pointer: the game's call is virtual.
        CLobbyClient *lobby = &g_netSession.m_lobby;
        if (lobby->GetLobbyStatus() == LOBBYREQ_PENDING)
            return;
        m_state = STATE_MENU;
    }
    if (g_game.input.MenuAccept(0)) {
        switch (m_list.pos) {
        case ENTRY_CREATE_GAME:
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            PlayFeStartSound();
            return;
        case ENTRY_JOIN_GAME:
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            PlayFeStartSound();
            return;
        case ENTRY_CHAT:
            CloseMenuWidget();
            OpenChatKeyboard();
            g_sfx.PlaySelect();
            return;
        case ENTRY_VIEW_PLAYERS:
            CloseMenuWidget();
            ShowPlayerList();
            g_sfx.PlaySelect();
            return;
        }
    } else if (g_game.input.MenuBack(0)) {
        m_state = STATE_LEAVEPROMPT;
        FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_LEAVING_LOBBY], ANSWER_NONE, false);
        g_netSession.m_lobby.MoveToLobby();
    } else if (g_game.input.MenuUp(0) && m_list.pos != 0) {
        m_list.pos--;
    } else if (g_game.input.MenuDown(0) && m_list.Next()) {
    } else if (g_game.input.MenuPressedY(0)) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_LIST;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000a7410 ?UpdateChat@CB3OnlineOpenLobbyPage@@QAEXXZ
// Typing a chat line: moves over the on-screen keyboard and presses its keys; back returns to where the player
// was, Y opens the friends list.
void CB3OnlineOpenLobbyPage::UpdateChat()
{
    CONV_STACK_THIS();
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_onScreenKeyboard;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[kMenuBack].pressed) {
            LeaveKeyboard();
            return;
        }
    }
    if (g_game.input.MenuLeft(0)) {
        w.SelectNextLeft();
    playMove:                           // left and right share the call, up and down have their own
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
        return;
    }
    if (g_game.input.MenuRight(0)) {
        w.SelectNextRight();
        goto playMove;
    }
    if (g_game.input.MenuUp(0)) {
        w.SelectNextUp();
        g_sfx.PlayKbMove();
        return;
    }
    if (g_game.input.MenuDown(0)) {
        w.SelectNextDown();
        g_sfx.PlayKbMove();
        return;
    }
    if (g_game.input.MenuAccept(0)) {
        w.PressKey(w.m_selectedKey);
        g_sfx.PlayKbSelect();
        return;
    }
    if (g_game.input.MenuPressedLeftTrigger(0)) {
        w.PressShift();
        g_sfx.PlayKbSelect();
        return;
    }
    if (g_game.input.MenuPressedRightTrigger(0)) {
        w.PressCapsLock();
        g_sfx.PlayKbSelect();
        return;
    }
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        bool pressed = false;
        if (p)
            pressed = p->menu.rep[kMenuBlack].pressed != 0;
        if (pressed) {
            w.PressSymbols();
            g_sfx.PlayKbSelect();
            return;
        }
    }
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        bool pressed = false;
        if (p)
            pressed = p->menu.rep[kMenuWhite].pressed != 0;
        if (pressed) {
            g_sfx.PlayKbSelect();
            w.PressAccents();
            return;
        }
    }
    if (g_game.input.MenuPressedY(0)) {
        bool started = g_sfx.m_selectStarted;
        float timer = g_feFadeDuration;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_LIST;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = timer;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        if (!started) {                     // PlayFeStartSound
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
    }
}
bool OnlineMenuNameCallback(const char *name, int id, int self, int unused1, int unused2, int unused3, int noText,
                            int last, CB3OnlineOpenLobbyPage *menu);

// CFeListPos::Next 0xCBDC0, inlined here.
static inline bool ListNextInline(CFeListPos *l)
{
    if (l->pos + 1 >= l->count)
        return false;
    l->pos++;
    return true;
}

// CFeListPos::SetCount, inlined here; returns the clamped position.
static inline unsigned short ListSetCountInline(CFeListPos *l, int n)
{
    unsigned short p = l->pos;
    l->count = (unsigned short)n;
    if (p >= n)
        p = (unsigned short)(n - 1);
    l->pos = p;
    return p;
}

// The "select" sound, not that of "back". UpdateViewPlayers must play it through this helper: called directly, functions further
// down (FindSound 0x1C9E50) take their parameters in other registers.
static __forceinline void LobbySelectSound(bool loud)
{
    g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, loud, 0.0f);
}

// FUNCTION: 0x000a76d0 ?UpdateViewPlayers@CB3OnlineOpenLobbyPage@@QAEXXZ
// The list of players: refreshes the nine rows from the lobby list, then handles the pads: up/down
// move the cursor (scrolling at the ends), accept opens the menu of the picked player, back returns to the main menu, Y opens
// the friends list. At `done` the cursor's row gets its colour again; where the list moves, the next frame does that.
void CB3OnlineOpenLobbyPage::UpdateViewPlayers()
{
    CPad *pads[kNumPads];
    // The names that are shown; the rows after the last one are emptied.
    LobbyListUpdate(g_netSession.m_lobby.m_playerList);
    int total = LobbyListCount(g_netSession.m_lobby.m_playerList);
    if (m_scroll >= total)
        m_scroll = total - 1;
    m_numListed = 0;
    m_ownRow = -1;
    g_netSession.m_lobby.ForAllPlayersInLobby(m_scroll, m_scroll + ROWS - 1, (LobbyPlayerListCb)OnlineMenuRowCallback, this);
    for (int i = m_numListed; i < ROWS; i++)
        *m_rows[i] = 0;
    // The cursor stays on a player, and the scroll bar shows its place in the whole list.
    int shown = total - m_scroll;
    if (shown >= ROWS)
        shown = ROWS;
    unsigned short cur = ListSetCountInline(&m_playerPos, shown);
    CFeListPos *view = &m_scrollPos;
    unsigned short top = (unsigned short)(m_playerPos.pos + m_scroll);
    view->count = (unsigned short)total;
    view->pos = top;
    CB3PromptsComponent *pr = &g_widgetMgr.m_prompts;
    // ONLY-MATCHING: all arms are equal, the tests mean nothing.
    unsigned __int64 flags = cur > (unsigned short)shown
        ? (cur ? pr->m_prompts | HINT_SELECT : pr->m_prompts | HINT_SELECT)
        : (cur ? pr->m_prompts | HINT_SELECT : pr->m_prompts | HINT_SELECT);
    m_labels[m_playerPos.pos].colour = g_frontEndShared.colour;
    if (pr->m_active) {
        CFeWidget *w = pr;
        w->Release();
    }
    pr->Prepare(flags, PADARROW_UP_DOWN);
    // Up and down: the cursor first, at the ends the list.
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[kMenuUp].pressed) {
            if (m_playerPos.pos) {
                m_playerPos.pos--;
                return;
            }
            if (m_scroll > 0) {
                m_scroll--;
                return;
            }
            goto done;
        }
    }
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[kMenuDown].pressed) {
            if (ListNextInline(&m_playerPos))
                return;
            if (m_playerPos.pos < total - m_scroll - 1) {
                m_scroll++;
                return;
            }
            goto done;
        }
    }
    // Accept picks the player under the cursor.
    if (g_game.input.MenuAccept(0)) {
        m_name[0] = 0;
        g_netSession.m_lobby.GetPlayerInLobby(m_playerPos.pos + m_scroll, (PlayerListCb)OnlineMenuNameCallback, this);
        if (m_name[0]) {
            ClosePlayerList();
            ShowPlayerMenu();
        }
    } else if (g_game.input.MenuBack(0)) {
        ClosePlayerList();
        ResetMenu();
    } else if (g_game.input.MenuPressedY(0)) {
        bool started = g_sfx.m_selectStarted;
        float timer = g_feFadeDuration;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_LIST;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = timer;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        if (!started) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                LobbySelectSound(true);
            else
                LobbySelectSound(false);
        }
        return;
    }
done:
    m_labels[m_playerPos.pos].colour = g_frontEndShared.m_selected;
}

// FUNCTION: 0x000a7a00 ?UpdatePlayerSelected@CB3OnlineOpenLobbyPage@@QAEXXZ
// The menu of the picked player: no "Select" prompt on a disabled item; accept runs the others (ask as a
// friend, write a message, block messages, ...; the player's own row has another first item); back returns to the list of players;
// Y opens the friends list.
void CB3OnlineOpenLobbyPage::UpdatePlayerSelected()
{
    unsigned __int64 hintFlags = g_widgetMgr.m_prompts.m_prompts;
    if (m_items[m_list.pos].disabled)
        hintFlags &= ~(unsigned __int64)HINT_SELECT;
    else
        hintFlags |= HINT_SELECT;
    g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(hintFlags, PADARROW_UP_DOWN);
    if (g_game.input.MenuAccept(0) && !m_items[m_list.pos].disabled) {
        switch (m_list.pos) {
        case ENTRY_ADD_FRIEND:
            if (m_ownRow == m_playerPos.pos) {      // the own player's only entry: view profile
                g_frontEndShared.m_result = CFrontEndShared::RESULT_PLAYER_STATS;
                g_frontEndShared.m_startFlag = false;
                g_frontEndShared.m_timer = g_feFadeDuration;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
                PlayFeStartSound();
                return;
            }
            m_state = STATE_ADDING_FRIEND;
            if (g_buddyClient.AskFriend(m_name, (BuddyDoneT)LobbyAddUserCallback, this) == 0) {
                FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_ADDING_FRIEND], ANSWER_NONE, false);
                g_widgetMgr.m_prompts.Release();
            } else {
                FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_ADDED], ANSWER_OK, false);
                g_widgetMgr.m_prompts.Release();
                g_widgetMgr.m_prompts.Prepare(HINT_SELECT, PADARROW_UP_DOWN);
            }
            return;
        case ENTRY_SEND_MAIL:
            m_state = STATE_TYPING_MAIL;
            g_widgetMgr.m_onScreenKeyboard.Show(true, 0);
            g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(TEXT_LETTERS_CHAT);
            g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_ALL);
            return;
        case ENTRY_VIEW_PROFILE:
            g_frontEndShared.m_result = CFrontEndShared::RESULT_PLAYER_STATS;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            return;
        case ENTRY_BLOCK_MAIL:
            m_state = STATE_BLOCK_QUESTION;
            FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_ASK_BLOCK_MESSAGES], ANSWER_NO, false);
            g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(HINT_SELECT | HINT_CHANGE, PADARROW_LEFT_RIGHT);
            return;
        case ENTRY_FEEDBACK:
            g_frontEndShared.m_result = CFrontEndShared::RESULT_REPORT_PLAYER;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            return;
        }
    } else if (g_game.input.MenuBack(0)) {
        if (g_widgetMgr.m_vSelect.m_active)
            g_widgetMgr.m_vSelect.Release();
        ShowPlayerList();
    } else if (g_game.input.MenuUp(0) && m_list.pos != 0) {
        m_list.pos--;
    } else if (g_game.input.MenuDown(0) && m_list.pos + 1 < m_list.count) {
        m_list.pos++;
    } else if (g_game.input.MenuPressedY(0)) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_LIST;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000a7d50 ?OnKeyboardDone@CB3OnlineOpenLobbyPage@@
// The text entry was confirmed. A chat line goes out to the lobby (an empty one closes the chat). A message
// goes to the picked player and the result prompt is shown; an empty one returns to the main menu.
void CB3OnlineOpenLobbyPage::OnKeyboardDone()
{
    char chat[0x80];
    char text[200];
    if (m_state == STATE_CHAT) {
        const UTF16 *typed = g_widgetMgr.m_onScreenKeyboard.m_text;
        if (WStrLen(typed) > 0) {
            UnicodeToUtf8(typed, chat, 0x80);
            g_netSession.m_lobby.SendChat(chat);
        } else {
            LeaveKeyboard();
        }
    } else if (m_state == STATE_TYPING_MAIL) {
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        const UTF16 *typed = g_widgetMgr.m_onScreenKeyboard.m_text;
        if (WStrLen(typed) > 0) {
            UnicodeToUtf8(typed, text, 200);
            m_state = STATE_MAIL_SENT;
            g_buddyClient.m_sendDone = SentMailCallback;
            g_buddyClient.m_sendUser = this;
            int error = BuddyTranslateError(BuddyApiSendText(g_buddyClient.m_ref, m_name, text,
                                                             BuddySendCallback, &g_buddyClient));
            if (error == 0) {
                g_widgetMgr.m_buddyDisplay.GetSelectedName(text);
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_SENDING_MAIL], ANSWER_NONE, false);
            } else {
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MAIL_NOT_DELIVERED], ANSWER_OK, false);
            }
        } else {
            ResetMenu();
        }
    }
}

// FUNCTION: 0x000a7f50 ?LeaveKeyboard@CB3OnlineOpenLobbyPage@@
// Leaves the keyboard (a chat line or a message) for the state saved in m_returnState and sets that state up again. Only
// OpenChatKeyboard saves one, so that after a message it is the state from before the last chat.
void CB3OnlineOpenLobbyPage::LeaveKeyboard()
{
    if (m_state == STATE_CHAT || m_state == STATE_TYPING_MAIL) {
        m_state = m_returnState;
        ::CloseChatKeyboard();
        if (m_state == STATE_MENU)
            ResetMenu();
        else if (m_state == STATE_PLAYERLIST)
            ShowPlayerList();
        else if (m_state == STATE_PLAYER_MENU)
            ShowPlayerMenu();
    }
}

// FUNCTION: 0x000a7fa0 ?StartChat@CB3OnlineOpenLobbyPage@@
// The chat was asked for: closes what the current state shows and opens the chat keyboard, unless it is open.
void CB3OnlineOpenLobbyPage::StartChat()
{
    char state = m_state;
    if (state == STATE_CHAT)
        return;
    if (state != STATE_MENU) {
        if (state == STATE_PLAYERLIST) {
            ClosePlayerList();
            OpenChatKeyboard();
            return;
        }
        if (state != STATE_PLAYER_MENU)
            goto done;                  // no menu to close
    }
    CloseMenuWidget();
done:
    OpenChatKeyboard();
}

static __forceinline void SetMenuItem(CMenuItem *item, const unsigned short *text, bool disabled)
{
    item->text = text;
    item->disabled = disabled;
    item->isNew = false;
}

// FUNCTION: 0x000a7ff0 ?ResetMenu@CB3OnlineOpenLobbyPage@@
// Back to the four-entry main menu; leaves any lobby game still open.
void CB3OnlineOpenLobbyPage::ResetMenu()
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    m_state = STATE_MENU;
    SetMenuItem(&m_items[ENTRY_CREATE_GAME], g_textBank->strings[TEXT_CREATE_GAME], false);
    SetMenuItem(&m_items[ENTRY_JOIN_GAME], g_textBank->strings[TEXT_JOIN_GAME], false);
    SetMenuItem(&m_items[ENTRY_CHAT], g_textBank->strings[TEXT_CHAT], false);
    SetMenuItem(&m_items[ENTRY_VIEW_PLAYERS], g_textBank->strings[TEXT_VIEW_PLAYERS], false);
    CFeListPos *menuList = &m_list;
    menuList->pos = 0;
    menuList->count = MENU_ENTRIES;
    CloseMenuWidget();
    g_widgetMgr.m_vSelect.Setup(krMenuIndent, 240.0f, krMenuGapX, krMenuGapY, menuList, m_items, false, krItemExtentX, false);
    g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
    if (g_inLobbyGame) {
        m_state = STATE_WAITING;
        g_netSession.ClearAllPlayers();
        g_netSession.m_lobby.LeaveGame();
    }
}

extern const CVec2 kTypingBoxPosition;  // 0x00406C60 where the chat box stands while the keyboard is open
extern const CVec2 kTypingBoxPivot;  // 0x00406C68
extern const CVec2 kTypingBoxSize;  // 0x00406C70
extern const CVec2 kTypingTextSize;  // 0x00406C78

// FUNCTION: 0x000a80f0 ?OpenChatKeyboard@CB3OnlineOpenLobbyPage@@QAEXXZ
// Starts typing a chat line (the old state is kept in m_returnState): closes the menu, opens the keyboard and moves
// the chat box to its place above it. CloseChatKeyboard undoes this.
void CB3OnlineOpenLobbyPage::OpenChatKeyboard()
{
    m_returnState = m_state;
    m_state = STATE_CHAT;
    CloseMenuWidget();
    g_widgetMgr.m_onScreenKeyboard.Show(true, 0);
    g_widgetMgr.m_onScreenKeyboard.m_allowedTextId = TEXT_LETTERS_CHAT;
    g_widgetMgr.m_onScreenKeyboard.SetupKeys(g_widgetMgr.m_onScreenKeyboard.m_capsLock ^ g_widgetMgr.m_onScreenKeyboard.m_shift,    // m_capsLock must stand first
                                    g_widgetMgr.m_onScreenKeyboard.m_symbols, g_widgetMgr.m_onScreenKeyboard.m_accents);
    g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(HINT_SELECT | HINT_FRIENDS | HINT_CHANGE | HINT_CLOSE, PADARROW_ALL);
    CB3ChatDisplayComponent &w = g_widgetMgr.m_chatDisplay;
    w.m_position = kTypingBoxPosition;
    w.m_pivot = kTypingBoxPivot;
    w.m_boxSize = kTypingBoxSize;
    w.m_textSize = kTypingTextSize;
    w.m_table.maxSize = kTypingTextSize;
    w.m_columns[0].gap = 16.0f;
    {
        CVec2 anchor(w.m_position.x, w.m_position.y - 1.0f);
        w.m_tableSprite->SetupGrid(&w.m_table, &anchor, &g_frontEndShared.m_black, &w.m_pivot, &w.m_textSize);
    }
    CVec2 off = w.m_position - w.m_boxSize * w.m_pivot;
    off.y += 2.0f;
    w.m_root->pos = off;
    w.m_root->size = CVec2(w.m_boxSize.x, w.m_boxSize.y);
    ((CFeSpriteSetup *)w.m_panel)->SetupPanelEx(&w.m_position, &w.m_pivot, &w.m_boxSize, 0x1D, 0);
    w.CheckTextLengths(9);
}

// FUNCTION: 0x000a8330 ?ShowPlayerList@CB3OnlineOpenLobbyPage@@QAEXXZ
// Opens the list of players: a framed table with a background panel, the scroll bar and
// the button hints, and sets the nine row styles to the normal colour. The layout is at 0x405870..0x405880.
void CB3OnlineOpenLobbyPage::ShowPlayerList()
{
    CVec2 zero(0.0f, 0.0f);
    m_state = STATE_PLAYERLIST;
    m_scroll = 0;
    CB3TableComponent &box = g_widgetMgr.m_table;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    box.m_active = true;
    box.m_0B = false;
    box.m_flags = 1;
    box.m_headingPanel = 0;
    CFeSpriteDef *text = g_frontEndShared.m_spritePool.Alloc(root, box.m_layer + 1);
    box.m_text = text;
    text->SetupGrid(&m_table, &kListAnchor, &g_frontEndShared.m_black, &zero, &kListSize);
    if (box.m_flags & 1) {
        CFeSpriteSetup *back = (CFeSpriteSetup *)g_frontEndShared.m_spritePool.Alloc(root, box.m_layer);
        box.m_panel = back;
        if (box.m_flags & 2)
            back->SetupPanelEx(&kListAnchor, &zero, &((CFeSpriteDef *)box.m_text)->size, 0x1F, 0);
        else
            back->SetupPanelEx(&kListAnchor, &zero, &kListSize, 0x1F, 0);
    }
    m_playerPos.pos = 0;
    CFeListPos *playerPos = &m_playerPos;
    playerPos->count = ROWS;
    CB3TableSelectComponent &bar = g_widgetMgr.m_tableSelect;
    bar.m_list = playerPos;
    bar.m_active = true;
    bar.m_0B = false;
    bar.m_shown = -1;
    bar.m_firstLine = 0;
    bar.m_table = box.m_text;
    CFeListPos *scrollList = &m_scrollPos;
    scrollList->pos = 0;
    scrollList->count = ROWS;
    g_widgetMgr.m_scrollBar.Init(&kScrollBarAnchorValue, &kListPivot, scrollList, krScrollBoxHeight);
    g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
    CVec4 *colour = &m_labels[0].colour;
    int n = ROWS;
    do {
        *colour = g_frontEndShared.colour;
        colour = (CVec4 *)((char *)colour + sizeof(CFeStyledCell));
    } while (--n);
}

// FUNCTION: 0x000a84a0 ?ShowPlayerMenu@CB3OnlineOpenLobbyPage@@QAEXXZ
// Builds the menu for the picked player. The buddy list tells which of the five rows are greyed out
// (`askedUs` = wants to be a friend, `asked` = we have asked him).
void CB3OnlineOpenLobbyPage::ShowPlayerMenu()
{
    CONV_ALIGN_NEED();
    BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    bool isFriend;
    if (!entry)
        isFriend = false;
    else
        isFriend = BuddyRosterIsFriend(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    bool muted;
    if (!entry)
        muted = false;
    else
        muted = BuddyRosterIsMuted(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    bool askedUs;
    if (!entry)
        askedUs = false;
    else
        askedUs = BuddyRosterAskedUs(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    bool asked;
    if (!entry)
        asked = false;
    else
        asked = BuddyRosterIsAsked(entry) == 1;
    bool plain = !isFriend && !askedUs && !asked;
    CFeListPos *menuList;
    if (m_ownRow == m_playerPos.pos) {
        menuList = &m_list;
        SetMenuItem(&m_items[0], g_textBank->strings[TEXT_VIEW_PROFILE], false);
        menuList->count = 1;
    } else {
        SetMenuItem(&m_items[ENTRY_ADD_FRIEND], g_textBank->strings[TEXT_ADD_AS_FRIEND], !(plain && g_buddyClient.m_connected));
        SetMenuItem(&m_items[ENTRY_SEND_MAIL], g_textBank->strings[TEXT_SEND_MAIL], !(isFriend && g_buddyClient.m_connected));
        SetMenuItem(&m_items[ENTRY_VIEW_PROFILE], g_textBank->strings[TEXT_VIEW_PROFILE], false);
        SetMenuItem(&m_items[ENTRY_BLOCK_MAIL], g_textBank->strings[TEXT_BLOCK_MAIL], muted || !g_buddyClient.m_connected);
        SetMenuItem(&m_items[ENTRY_FEEDBACK], g_textBank->strings[TEXT_FEEDBACK], false);
        menuList = &m_list;
        menuList->count = PLAYER_ENTRIES;
    }
    menuList->pos = 0;
    CloseMenuWidget();
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, menuList, m_items, false, krItemExtentX, false);
    m_state = STATE_PLAYER_MENU;
    g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
}

void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const struct CFeIconXform *xf, CFeStyledCell *cell);  // 0x001C3750 (sprites.cpp)
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell);                                                                      // 0x001C4750

// FUNCTION: 0x000a86d0 ?LayoutPlayerTable@CB3OnlineOpenLobbyPage@@QAEXXZ
// Sets up the table of the player list: every row gets the normal colour, the small font and its text slot; the
// rows are 26 high, the one column is 216 wide.
// Every table must be addressed from `this`, no pointer locals.
void CB3OnlineOpenLobbyPage::LayoutPlayerTable()
{
    m_table.rows = m_rowTracks;
    m_table.numRows = ROWS;
    m_table.cols = m_colTracks;
    m_table.workText = m_rowText;
    m_table.maxSize = CVec2(-1.0f, -1.0f);
    m_table.numCols = 1;
    m_table.cells = m_cells;
    m_colTracks[0].gap = krListIndent;
    m_colTracks[0].size = 216.0f;
    m_colTracks[0].flexible = false;
    m_rowTracks[0].gap = krListIndent;
    m_rowTracks[0].size = 26.0f;
    m_rowTracks[0].flexible = false;
    int i;
    for (i = 1; i < ROWS; i++) {
        m_rowTracks[i].gap = 0.0f;
        m_rowTracks[i].size = 26.0f;
        m_rowTracks[i].flexible = false;
    }
    for (i = 0; i < ROWS; i++) {
        m_labels[i].colour = g_frontEndShared.colour;
        m_labels[i].height = 26.0f;
        m_labels[i].font = g_graphicsManager.m_fontSmall;
        m_labels[i].style = 0;
        m_labels[i].text = m_rows[i];
        m_labels[i].pivot = CVec2(0.0f, 0.5f);
        m_cells[i].draw = (PTableCellCb)DrawFeCellFitB;
        m_cells[i].measure = (PTableCellCb)FeGetCellTextSize;
        m_cells[i].record = &m_labels[i];
    }
}

// FUNCTION: 0x000a8b80 ?CloseMenuWidget@@YAXXZ
// Closes the menu widget (g_widgetMgr+0xAC4) if it is open.
inline void CloseMenuWidget()
{
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.Release();
}

// Where the chat box stands without the keyboard (0x406C80, 0x406C88, 0x4A3270).
extern const CVec2 kRoomBoxPosition;
extern const CVec2 kRoomBoxSize;
extern const CVec2 kRoomBoxPivot;

// FUNCTION: 0x000a8ba0
// Closes the keyboard and puts the chat box back in its normal place, with its frame (called from LeaveKeyboard).
void CloseChatKeyboard()
{
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
    CB3ChatDisplayComponent &w = g_widgetMgr.m_chatDisplay;
    w.m_position = kRoomBoxPosition;
    w.m_pivot = kRoomBoxPivot;
    w.m_textSize = w.m_boxSize = kRoomBoxSize;
    w.m_table.maxSize = kRoomBoxSize;
    w.m_columns[0].gap = 9.0f;
    {
        CVec2 anchor(w.m_position.x, w.m_position.y - 1.0f);
        w.m_tableSprite->SetupGrid(&w.m_table, &anchor, &g_frontEndShared.m_black, &w.m_pivot, &w.m_textSize);
    }
    CVec2 spritePos = w.m_position - w.m_boxSize * w.m_pivot;
    spritePos.y += 2.0f;
    CFeSpriteDef *root = w.m_root;
    root->pos = spritePos;
    w.m_root->size = CVec2(w.m_boxSize.x, w.m_boxSize.y);
    ((CFeSpriteSetup *)w.m_panel)->SetupPanelEx(&w.m_position, &w.m_pivot, &w.m_boxSize, 0x1E, 0);
    w.CheckTextLengths(9);
}

// FUNCTION: 0x000a8d70 ?ClosePlayerList@@YAXXZ
// Closes the list of players: the table, the bar on its cursor and the scroll bar.
void ClosePlayerList()
{
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.Release();
    if (g_widgetMgr.m_tableSelect.m_active) {
        g_widgetMgr.m_tableSelect.m_active = false;
        if (g_widgetMgr.m_tableSelect.m_bar) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.m_bar);
            g_widgetMgr.m_tableSelect.m_bar = 0;
        }
    }
    if (g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Release();
}

// FUNCTION: 0x000a8dd0 ?OnlineMenuRowCallback@@
bool OnlineMenuRowCallback(const char *name, int id, bool self, int unused1, int unused2, int unused3, int noText,
                           int last, CB3OnlineOpenLobbyPage *menu)
{
    Utf8ToUnicode(name, menu->m_rows[menu->m_numListed], 0x20);
    if (self)
        menu->m_ownRow = menu->m_numListed;
    menu->m_labels[menu->m_numListed].colour = g_frontEndShared.colour;
    menu->m_numListed++;
    return true;
}

// FUNCTION: 0x000a8e40
// Enumeration callback (0x1BB4B0, user = the menu): keeps the name of the entry.
bool OnlineMenuNameCallback(const char *name, int id, int self, int unused1, int unused2, int unused3, int noText,
                            int last, CB3OnlineOpenLobbyPage *menu)
{
    strncpy(menu->m_name, name, sizeof(menu->m_name));
    return true;
}

// FUNCTION: 0x000a8e60 ?PollFriendPrompt@CB3OnlineOpenLobbyPage@@
// What became of the request to be a friend: OK goes back to the main menu.
void CB3OnlineOpenLobbyPage::PollFriendPrompt()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_OK) {
        g_widgetMgr.m_messageBox.DoRelease();
        CloseMenuWidget();
        ResetMenu();
    }
}

// FUNCTION: 0x000a8ea0 ?PollLobbyRequest@CB3OnlineOpenLobbyPage@@
// Waits for the lobby while leaving the room: once it has answered, with success or not, backs out of the screen.
// The equal ends must be written in each case.
void CB3OnlineOpenLobbyPage::PollLobbyRequest()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (lobby->GetLobbyStatus()) {
    case LOBBYREQ_DONE:
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        if (g_sfx.m_backStarted)
            return;
        g_sfx.m_backStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        return;
    case LOBBYREQ_FAILED:
        lobby->m_failed = false;
        lobby->m_busy = false;
        lobby->m_requestDone = true;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        if (g_sfx.m_backStarted)
            return;
        g_sfx.m_backStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        return;
    default:
        return;
    }
}
void LobbyBanBuddyCallback(char worked, void *user);

// FUNCTION: 0x000a8f80 ?PollBlockQuestion@CB3OnlineOpenLobbyPage@@QAEXXZ
// "Block messages from this person?": yes sends the request for the picked name and shows its result; no
// goes back to the player's menu; the OK of the result's message leads to the main menu.
void CB3OnlineOpenLobbyPage::PollBlockQuestion()
{
    int answer = g_widgetMgr.m_messageBox.Poll(0, true);
    if (answer == ANSWER_YES) {
        g_buddyClient.m_muteDone = (BuddyDoneT)LobbyBanBuddyCallback;
        g_buddyClient.m_muteUser = this;
        int error = BuddyTranslateError(
            BuddyApiMute(g_buddyClient.m_ref, m_name, BuddyMuteCallback, &g_buddyClient));
        if (error == 0) {
            BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
            if (entry)
                BuddyRosterFreeMsgs(entry, error);
            g_widgetMgr.m_messageBox.DoRelease();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[TEXT_BLOCKING_MESSAGES];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[MSGBOX_TEXT].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].first]];
            if (g_promptButtons[MSGBOX_TEXT].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_TEXT, text, button1, button2, ANSWER_NONE, false);
            g_widgetMgr.m_prompts.Release();
        } else {
            g_widgetMgr.m_messageBox.DoRelease();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[TEXT_MESSAGES_NOT_BLOCKED];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[MSGBOX_OK].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].first]];
            if (g_promptButtons[MSGBOX_OK].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK, text, button1, button2, ANSWER_OK, false);
            g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(HINT_SELECT, PADARROW_UP_DOWN);
        }
    } else if (answer == ANSWER_NO) {
        g_widgetMgr.m_messageBox.DoRelease();
        m_state = STATE_PLAYER_MENU;
    } else if (answer == ANSWER_OK) {
        g_widgetMgr.m_messageBox.DoRelease();
        CloseMenuWidget();
        ResetMenu();
    }
}

// FUNCTION: 0x000a9120 ?UpdateSendingMail@CB3OnlineOpenLobbyPage@@QAEXXZ
// Typing a message to the picked player: moves over the on-screen keyboard and presses its keys;
// back returns to the player's menu.
void CB3OnlineOpenLobbyPage::UpdateSendingMail()
{
    CONV_STACK_THIS();
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_onScreenKeyboard;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[kMenuBack].pressed) {
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBDEL, 0.3f, 1.0f, false, 0.0f);
            w.Show(false, 0);
            CloseMenuWidget();
            ShowPlayerMenu();
            return;
        }
    }
    if (g_game.input.MenuLeft(0)) {
        w.SelectNextLeft();
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuRight(0)) {
        w.SelectNextRight();
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuUp(0)) {
        w.SelectNextUp();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuDown(0)) {
        w.SelectNextDown();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuAccept(0)) {
        w.PressKey(w.m_selectedKey);
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressedLeftTrigger(0)) {
        w.PressShift();
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressedRightTrigger(0)) {
        w.PressCapsLock();
        g_sfx.PlayKbSelect();
    } else {
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[kMenuBlack].pressed != 0;
            if (pressed) {
                w.PressSymbols();
                g_sfx.PlayKbSelect();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[kMenuWhite].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.PressAccents();
                return;
            }
        }
    }
}

// FUNCTION: 0x000a93b0 ?PollMailSentPrompt@CB3OnlineOpenLobbyPage@@
// What became of the message: OK goes back to the player's menu.
void CB3OnlineOpenLobbyPage::PollMailSentPrompt()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_OK) {
        g_widgetMgr.m_messageBox.DoRelease();
        ShowPlayerMenu();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000a9420 ?LobbyAddUserCallback@@YAXDPAX@Z
void LobbyAddUserCallback(char worked, void *user)
{
    if (worked) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_ADDED], ANSWER_OK, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_ADDED], ANSWER_OK, false);
    }
    g_widgetMgr.m_prompts.Prepare(HINT_SELECT, PADARROW_UP_DOWN);
}

// FUNCTION: 0x000a94c0 ?LobbyBanBuddyCallback@@YAXDPAX@Z
void LobbyBanBuddyCallback(char worked, void *user)
{
    if (worked) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MESSAGES_BLOCKED], ANSWER_OK, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MESSAGES_NOT_BLOCKED], ANSWER_OK, false);
    }
    g_widgetMgr.m_prompts.Prepare(HINT_SELECT, PADARROW_UP_DOWN);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
// ==== end of data ====

// The online friends list (CB3OnlineBuddiesMenuPage): the list itself, the menu of what can be done with one friend, the keyboard for
// messages and for adding a friend by name, and the prompts of each request. The states are listed at EState in the header.
// "Mute" in the names is what the game calls BLOCK MAIL: messages from that player are refused.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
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
#include "frontend/online/friendslist.h"
#include "net/netsession.h"
#include "core/conv.h"
#include "frontend/screenmgr.h"
#include "frontend/online/boardinput.h"                // g_frontEndShared.m_strings.m_next
#include "cg1/lobbyclient.h"
#include "cg1/buddyclient.h"
#include "gamemodes/modetext.h"         // FormatWithText, CUtf8Text (0x932B0)

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const CVec2 kScrollBarAnchor(600.0f, 112.0f);                           // 0x00404DF0
const CVec2 kScrollBarPivot(0.5f, 0.0f);                                // 0x00404DF8
const float krBrowseScrollSpanY = krTilePixels * 17.0f;                 // 0x0056E4C0 272

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants249(float r) { return r * krPopupWidth; }
#include "render/graphicsmgr.h"
#include "core/textbank.h"
#include "frontend/scrollbar.h"         // CFeSprite
#include "frontend/fesprite.h"          // Draw2DImage
#include "frontend/fecommon.h"
#include "frontend/barsprites.h"        // CFeSpriteSetup
#include "frontend/onscreenkeyboard.h"
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "frontend/online/messagereply.h"              // SentMailCallback

// FUNCTION: 0x00092160 ?AddEntry@CB3OnlineBuddiesMenuPage@@
inline void CB3OnlineBuddiesMenuPage::AddEntry(int textId, int value, bool disabled)
{
    SEntry *entry = &m_entries[m_numEntries];
    entry->text = g_textBank->strings[textId];
    entry->disabled = disabled;
    m_values[m_numEntries] = value;
    m_numEntries++;
}

// FUNCTION: 0x000921a0 ?Activate@CB3OnlineBuddiesMenuPage@@
// Makes this the current screen: the text buffers, the title widgets and the list, then either
// shows the "connecting" prompt and connects to the buddy server (when not connected yet) or
// just shows the list.
bool CB3OnlineBuddiesMenuPage::Activate()
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    unsigned short *heap = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x300 / 2;
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    m_messageBuffer = heap;
    m_listTextSize = 0x8A8 / 2;
    void *buf = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x8A8 / 2;
    m_listText = buf;
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_FRIENDS]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(g_buddyClient.m_state == BUDDYSTATE_HIDDEN
                                      ? HINT_BACK | HINT_SELECT | HINT_CHANGE | HINT_SEARCH | HINT_APPEAR_ONLINE
                                      : HINT_BACK | HINT_SELECT | HINT_CHANGE | HINT_SEARCH | HINT_APPEAR_OFFLINE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_buddyDisplay.Prepare((int)m_listText);
    CFeListPos *view = &m_view;
    view->pos = 0;
    view->count = 1;
    g_widgetMgr.m_scrollBar.Init(&kScrollBarAnchor, &kScrollBarPivot, view, krBrowseScrollSpanY);
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    m_state = STATE_LIST;
    g_widgetMgr.m_buddyDisplay.m_inputEnabled = true;
    if (g_widgetMgr.m_buddyDisplay.m_cursorBar == 0)
        g_widgetMgr.m_buddyDisplay.m_cursorBar = g_frontEndShared.m_spritePool.Alloc((int)g_widgetMgr.m_buddyDisplay.m_root, g_widgetMgr.m_buddyDisplay.m_layer + 1);
    g_widgetMgr.m_buddyDisplay.PlaceCursorBar();
    m_nameFound = false;
    m_answer = false;
    m_answered = false;
    m_nameAnswered = false;
    if (!g_buddyClient.m_connected) {
        m_state = STATE_SIGNING_IN;
        const unsigned short *text = g_textBank->strings[TEXT_SIGNING_IN];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[MSGBOX_CANCEL].first <= 9)
            button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_CANCEL].first]];
        if (g_promptButtons[MSGBOX_CANCEL].second <= 9)
            button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_CANCEL].second]];
        g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_CANCEL, text, button1, button2, ANSWER_CANCEL, false);
        char host[0x100];
        int port;
        g_netSession.m_lobby.GetBuddyServer(host, sizeof(host), &port);
        g_buddyClient.Connect(g_netSession.m_lobby.m_sessionKey, "", (int)host, port);
        g_widgetMgr.m_buddyDisplay.m_inputEnabled = false;
        if (g_widgetMgr.m_buddyDisplay.m_cursorBar) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_buddyDisplay.m_layer + 1, g_widgetMgr.m_buddyDisplay.m_cursorBar);
            g_widgetMgr.m_buddyDisplay.m_cursorBar = 0;
        }
    }
    return true;
}

int FriendsErrorTextId(int code);                 // 0x000FECE0 (code=EAX; sessionresults.cpp)

// Leaves the screen with the back sound.
static __forceinline void LeaveWithBackCue()
{
    g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = g_feFadeDuration;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
    PlayFeBackSound();
}

// STATE_ADDING_FRIEND. The original had this second function equal to PollJoinMessage: the linker folded both into 0x93890.
void CB3OnlineBuddiesMenuPage::PollFriendRequestMessage()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_OK) {
        g_widgetMgr.m_messageBox.DoRelease();
        EnterBrowse();
    }
}

// FUNCTION: 0x000923f0 ?Update@CB3OnlineBuddiesMenuPage@@
// The screen's per-frame update: leaves when the lobby's game starts, reconnects to the buddy server, takes the size of
// the list, then polls the input of the current state.
// The first two cases must end with `break`, not `return`.
void CB3OnlineBuddiesMenuPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    if (g_inLobbyGame && (g_netSession.m_lobby.m_game->m_sysFlags & LOBBYGAME_SYSFLAG_STARTED)) {
        LeaveWithBackCue();
        return;
    }
    int state = m_state;
    if (state != STATE_SIGNING_IN && state != STATE_SIGN_IN_FAILED && !g_buddyClient.m_connected) {
        m_state = STATE_SIGNING_IN;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        const unsigned short *text = g_textBank->strings[TEXT_SIGNING_IN];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[MSGBOX_CANCEL].first <= 9)
            button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_CANCEL].first]];
        if (g_promptButtons[MSGBOX_CANCEL].second <= 9)
            button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_CANCEL].second]];
        g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_CANCEL, text, button1, button2, ANSWER_CANCEL, false);
        char host[0x100];
        int port;
        g_netSession.m_lobby.GetBuddyServer(host, sizeof(host), &port);
        g_buddyClient.Connect(g_netSession.m_lobby.m_sessionKey, "", (int)host, port);
    }
    if (g_buddyClient.m_connected) {
        int count = BuddyApiRosterCount(g_buddyClient.m_ref);
        if (count == 0)
            count = 1;
        unsigned short first = g_widgetMgr.m_buddyDisplay.m_list.pos;
        int scroll = g_widgetMgr.m_buddyDisplay.m_scroll;
        m_view.count = (unsigned short)count;
        if (first + scroll == count)
            m_view.pos = (unsigned short)(scroll + first - 1);
        else
            m_view.pos = (unsigned short)(scroll + first);
    }
    switch (m_state) {
    case STATE_SIGNING_IN:  // "SIGNING IN" with a CANCEL, until the friends server answers
        if (g_buddyClient.m_connected) {
            g_widgetMgr.m_messageBox.DoRelease();
            EnterBrowse();
            return;
        }
        if (!g_buddyClient.m_busy) {
            m_state = STATE_SIGN_IN_FAILED;
            g_widgetMgr.m_messageBox.DoRelease();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[FriendsErrorTextId(g_buddyClient.m_error)];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[MSGBOX_OK].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].first]];
            if (g_promptButtons[MSGBOX_OK].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK, text, button1, button2, ANSWER_OK, false);
            return;
        }
        if (g_widgetMgr.m_messageBox.Poll(0, true) != ANSWER_CANCEL)
            return;
        LeaveWithBackCue();
        break;
    case STATE_SIGN_IN_FAILED:
        if (g_widgetMgr.m_messageBox.Poll(0, true) != ANSWER_OK)
            return;
        LeaveWithBackCue();
        break;
    case STATE_JOIN:    // leaves as soon as the lobby has nothing else to do
        {
            CLobbyClient *lobby = &g_netSession.m_lobby;    // must be called through a pointer (a virtual call)
            int status = lobby->GetLobbyStatus();
            if (status <= 0 || status > 2)
                return;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_GAME;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
        }
        return;
    case STATE_TYPE_PASSWORD:
        if (g_game.input.MenuLeft(0)) {
            g_widgetMgr.m_onScreenKeyboard.SelectNextLeft();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            g_widgetMgr.m_onScreenKeyboard.SelectNextRight();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            g_widgetMgr.m_onScreenKeyboard.SelectNextUp();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            g_widgetMgr.m_onScreenKeyboard.SelectNextDown();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            g_widgetMgr.m_onScreenKeyboard.PressKey(g_widgetMgr.m_onScreenKeyboard.m_selectedKey);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedLeftTrigger(0)) {
            g_widgetMgr.m_onScreenKeyboard.PressShift();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedRightTrigger(0)) {
            g_widgetMgr.m_onScreenKeyboard.PressCapsLock();
            g_sfx.PlayKbSelect();
            return;
        }
        {
            CPad *pads[kNumPads];
            g_game.input.GetPads(pads, 0);
            for (char i = 0; i < kNumPads; i++) {
                CPad *p = pads[i];
                bool pressed = false;
                if (p)
                    pressed = p->menu.rep[kMenuBlack].pressed != 0;
                if (pressed) {
                    g_widgetMgr.m_onScreenKeyboard.PressSymbols();
                    g_sfx.PlayKbSelect();
                    return;
                }
            }
        }
        {
            CPad *pads[kNumPads];
            g_game.input.GetPads(pads, 0);
            for (char i = 0; i < kNumPads; i++) {
                CPad *p = pads[i];
                bool pressed = false;
                if (p)
                    pressed = p->menu.rep[kMenuWhite].pressed != 0;
                if (pressed) {
                    g_sfx.PlayKbSelect();
                    g_widgetMgr.m_onScreenKeyboard.PressAccents();
                    return;
                }
            }
        }
        if (g_game.input.MenuBack(0)) {
            OnKeyboardCancel();
            g_sfx.PlayKbDelete();
            return;
        }
        return;
    case STATE_LIST:
        PollRosterList();
        return;
    case STATE_FRIEND_MENU:
        PollFriendMenu();
        return;
    case STATE_JOINING:
        PollJoinMessage();
        return;
    case STATE_TYPE_MAIL:
        PollMessageKeyboard();
        return;
    case STATE_SENDING_MAIL:
        PollMailSent();
        return;
    case STATE_TYPE_NAME:
    case STATE_SEARCHING:
        PollFriendSearch();
        return;
    case STATE_ASK_REMOVE:
        PollRemovePrompt();
        return;
    case STATE_ADDING_FRIEND:
        PollFriendRequestMessage();
        return;
    case STATE_ASK_BLOCK_MAIL:
        PollBlockMailPrompt();
        return;
    case STATE_ASK_UNBLOCK_MAIL:
        PollUnmutePrompt();
        return;
    case STATE_ASK_REVOKE:
        PollRevokePrompt();
        return;
    case STATE_ASK_ACCEPT:
        PollAcceptPrompt();
        return;
    case STATE_ASK_REJECT:
        PollRejectPrompt();
        return;
    case STATE_ASK_BLOCK:
        PollBlockPrompt();
        return;
    case STATE_INVITING:    // "You have invited your Friend to join you", or that it failed
        if (g_widgetMgr.m_messageBox.Poll(0, true))
            return;
        g_widgetMgr.m_messageBox.DoRelease();
        g_sfx.PlaySelect();
        EnterBrowse();
        return;
    case STATE_INSERT_DISC:
        PollInsertDisc();
        return;
    }
}

// FUNCTION: 0x00092b30 ?OnKeyboardDone@CB3OnlineBuddiesMenuPage@@
// The keyboard was confirmed: looks the typed name up, to add it as a friend, or sends the text as a message, or takes it as the
// password of the game to join.
// The `return` after the name and the `break` after the message must stay, and so must the equal stores of both arms of the
// name test.
void CB3OnlineBuddiesMenuPage::OnKeyboardDone()
{
    switch (m_state) {
    case STATE_TYPE_NAME: {
        const UTF16 *name = g_widgetMgr.m_onScreenKeyboard.m_text;
        if (WStrLen(name) > 0) {
            char *buddy = m_friendName;
            UnicodeToUtf8(name, buddy, 0x10);
            if (_stricmp(buddy, g_netSession.m_lobby.m_loginName) == 0) {
                m_state = STATE_SEARCHING;
                g_widgetMgr.m_buddyDisplay.m_inputEnabled = false;
                if (g_widgetMgr.m_buddyDisplay.m_cursorBar) {
                    g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_buddyDisplay.m_layer + 1, g_widgetMgr.m_buddyDisplay.m_cursorBar);
                    g_widgetMgr.m_buddyDisplay.m_cursorBar = 0;
                }
                g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_LOOKING_FOR_YOURSELF], ANSWER_OK, false);
            } else {
                m_state = STATE_SEARCHING;
                g_widgetMgr.m_buddyDisplay.m_inputEnabled = false;
                if (g_widgetMgr.m_buddyDisplay.m_cursorBar) {
                    g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_buddyDisplay.m_layer + 1, g_widgetMgr.m_buddyDisplay.m_cursorBar);
                    g_widgetMgr.m_buddyDisplay.m_cursorBar = 0;
                }
                g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
                m_nameFound = false;
                m_nameAnswered = false;
                if (g_buddyClient.FindUser(buddy, (BuddyDoneT)LobbyFindDone, this) == 0) {
                    if (g_widgetMgr.m_messageBox.m_active)
                        g_widgetMgr.m_messageBox.DoRelease();
                    FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_SEARCHING_FOR_FRIEND], ANSWER_NONE, false);
                } else
                    EnterBrowse();
            }
        } else
            OnKeyboardCancel();
        return;
    }
    case STATE_TYPE_MAIL: {
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        if (WStrLen(g_widgetMgr.m_onScreenKeyboard.m_text) > 0) {
            char text[200];
            m_state = STATE_SENDING_MAIL;
            UnicodeToUtf8(g_widgetMgr.m_onScreenKeyboard.m_text, text, 200);
            g_buddyClient.m_sendDone = SentMailCallback;
            g_buddyClient.m_sendUser = this;
            int error = BuddyTranslateError(
                BuddyApiSendText(g_buddyClient.m_ref, m_name, text, BuddySendCallback, &g_buddyClient));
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
        } else
            OnKeyboardCancel();
        break;
    }
    case STATE_TYPE_PASSWORD:
        UnicodeToUtf8(g_widgetMgr.m_onScreenKeyboard.m_text, m_joinPassword, 0xC8);
        m_state = STATE_JOIN;
        break;
    }
}

// FUNCTION: 0x00092e70 ?OnKeyboardCancel@CB3OnlineBuddiesMenuPage@@
// Closes the keyboard without using the text. STATE_TYPE_PASSWORD also calls it for back, but has no case
// here: that keyboard cannot be left without a password. Each case must have its own copy.
void CB3OnlineBuddiesMenuPage::OnKeyboardCancel()
{
    switch (m_state) {
    case STATE_TYPE_MAIL:
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        EnterBrowse();
        break;
    case STATE_TYPE_NAME:
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        EnterBrowse();
        break;
    }
}

// FUNCTION: 0x00092ea0 ?PollRosterList@CB3OnlineBuddiesMenuPage@@
// The friends list: moving in it refreshes the button help, accept opens the menu for the selected friend, back leaves,
// Y switches between online and appearing offline (BUDDYSTATE_HIDDEN), X opens the keyboard to search for a player by name.
void CB3OnlineBuddiesMenuPage::PollRosterList()
{
    // The two pad arrays must stay in scopes of their own.
    char name[16];
    if (g_widgetMgr.m_buddyDisplay.UpdateCursor()) {
        g_widgetMgr.m_buddyDisplay.GetSelectedName(name);
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, name);
        if (entry)
            BuddyRosterIsMuted(entry);
        unsigned __int64 flags = g_widgetMgr.m_prompts.m_prompts;
        flags |= HINT_SELECT;
        if (g_widgetMgr.m_prompts.m_active) {
            CFeWidget *widget = &g_widgetMgr.m_prompts;
            widget->Release();
        }
        g_widgetMgr.m_prompts.Prepare(flags, PADARROW_UP_DOWN);
        return;
    }
    if (g_game.input.MenuAccept(0) && BuddyApiRosterCount(g_buddyClient.m_ref) > 0) {
        g_sfx.PlaySelect();
        g_widgetMgr.m_buddyDisplay.GetSelectedName(m_name);
        m_state = STATE_FRIEND_MENU;
        BuildFriendMenu(0);
        g_widgetMgr.m_buddyDisplay.Release();
        g_widgetMgr.m_scrollBar.Release();
        return;
    }
    if (g_game.input.MenuBack(0)) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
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
        return;
    }
    {
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[kMenuYAgain].pressed != 0;     // "Appear Offline" / "Appear Online"
            if (pressed) {
                unsigned __int64 flags = g_widgetMgr.m_prompts.m_prompts;
                flags &= ~(HINT_APPEAR_OFFLINE | HINT_APPEAR_ONLINE);
                g_sfx.PlaySelect();
                if (g_buddyClient.m_state == BUDDYSTATE_HIDDEN) {
                    g_buddyClient.m_state = BUDDYSTATE_ONLINE;
                    BuddyApiPresenceDiff(g_buddyClient.m_ref, g_buddyClient.m_statusOtherGame, g_buddyClient.m_statusLanguage);
                    BuddyApiPresence(g_buddyClient.m_ref, BUDDYSTATE_ONLINE, g_buddyClient.m_hasHeadset, &g_buddyClient, 0);
                    flags |= HINT_APPEAR_OFFLINE;
                } else {
                    g_buddyClient.m_state = BUDDYSTATE_HIDDEN;
                    BuddyApiPresenceDiff(g_buddyClient.m_ref, g_buddyClient.m_statusOtherGame, g_buddyClient.m_statusLanguage);
                    BuddyApiPresence(g_buddyClient.m_ref, BUDDYSTATE_OFFLINE, g_buddyClient.m_hasHeadset, &g_buddyClient, 0);
                    flags |= HINT_APPEAR_ONLINE;
                }
                if (g_widgetMgr.m_prompts.m_active) {
                    CFeWidget *widget = &g_widgetMgr.m_prompts;
                    widget->Release();
                }
                g_widgetMgr.m_prompts.Prepare(flags, PADARROW_UP_DOWN);
                return;
            }
        }
    }
    {
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[kMenuXAgain2].pressed != 0;    // "Search"
            if (pressed) {
                m_state = STATE_TYPE_NAME;
                g_widgetMgr.m_onScreenKeyboard.Show(true, 0);
                g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(TEXT_LETTERS_NAME);
                g_widgetMgr.m_onScreenKeyboard.m_maxLength = 0x10;
                return;
            }
        }
    }
}

// FUNCTION: 0x000931b0 ?PollFriendMenu@CB3OnlineBuddiesMenuPage@@
// The menu for the selected friend: accept runs the entry, back returns to the list, up / down move.
void CB3OnlineBuddiesMenuPage::PollFriendMenu()
{
    if (g_game.input.MenuAccept(0) && !m_entries[m_pos].disabled) {
        g_sfx.PlaySelect();
        RunMenuEntry();
        return;
    }
    if (g_game.input.MenuBack(0)) {
        EnterBrowse();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuUp(0) && m_pos != 0) {
        m_pos--;
        return;
    }
    if (g_game.input.MenuDown(0) && (int)m_pos + 1 < (int)m_count)
        m_pos++;
}
bool LobbyGameInfoCb(bool ok, const char *name, int roomName, int roomId, int gameId, bool hasPassword, unsigned videoFormat, CB3OnlineBuddiesMenuPage *screen);
void LobbyInviteDone(bool ok, void *user);
void LobbyAskDone(bool ok, CB3OnlineBuddiesMenuPage *screen);

// The text must come in by value.
static __forceinline void FormatPresence(CUtf8Text presence, unsigned short *out, const unsigned short *format)
{
    FormatWithText(presence, out, format);
}

// FUNCTION: 0x000932b0 ?RunMenuEntry@CB3OnlineBuddiesMenuPage@@QAEXXZ
// Runs the selected entry of a friend's menu: starts the friends or lobby request that belongs to its value and opens
// its prompt. The values are given out in BuildFriendMenu.
void CB3OnlineBuddiesMenuPage::RunMenuEntry()
{
    bool sameGame;                  // the friend plays this game
    switch (m_values[m_pos]) {
    case ACTION_JOIN:           // asks the lobby where the friend is; LobbyGameInfoCb goes on
        m_state = STATE_JOINING;
        g_netSession.m_lobby.GetRoomUserIn(m_name, (int)LobbyGameInfoCb, (int)this);
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_JOINING_FRIEND], ANSWER_NONE, false);
        return;
    case ACTION_INVITE:
        m_state = STATE_INVITING;
        if (g_buddyClient.InviteToGame(m_name, LobbyInviteDone, this) == 0) {
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_FRIEND_INVITED], ANSWER_NONE, false);
            return;
        }
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_INVITE_FAILED], ANSWER_NONE, false);
        return;
    // Joins as with JOIN (the invitation itself is then answered with Decline), or, if the friend plays another game, asks for
    // its disc. When the library answers that he cannot be joined it asks all the same.
    case ACTION_ACCEPT_INVITE:
        g_buddyClient.PlaysSameGame(m_name, &sameGame);
        if (sameGame) {
            g_buddyClient.Decline(m_name, 0, 0);
            m_state = STATE_JOINING;
            g_netSession.m_lobby.GetRoomUserIn(m_name, (int)LobbyGameInfoCb, (int)this);
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_JOINING_FRIEND], ANSWER_NONE, false);
            return;
        } else {
            int error = g_buddyClient.Accept(m_name, 0, 0);
            if (error == ONLINEERROR_NONE || error == ONLINEERROR_CANNOT_JOIN) {
                CUtf8Text presence;
                g_buddyClient.GetPresence(m_name, &presence.text);
                FormatPresence(presence, m_messageBuffer, g_textBank->strings[TEXT_INSERT_DISC]);
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                g_widgetMgr.m_messageBox.SetPrompt(MSGBOX_CANCEL, m_messageBuffer, ANSWER_NONE, false);
                m_state = STATE_INSERT_DISC;
            }
        }
        return;
    case ACTION_DECLINE_INVITE:
        g_buddyClient.Decline(m_name, 0, 0);
        EnterBrowse();
        return;
    case ACTION_CANCEL_INVITE:
        g_buddyClient.CancelInvite(m_name, 0, 0);
        EnterBrowse();
        return;
    case ACTION_SEND_MAIL:
        m_state = STATE_TYPE_MAIL;
        g_widgetMgr.m_onScreenKeyboard.Show(true, 0);
        g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(TEXT_LETTERS_CHAT);
        return;
    case ACTION_READ_MAIL:      // a screen of its own
        g_frontEndShared.m_result = CFrontEndShared::RESULT_READ_MESSAGE;
        goto startSound;
    case ACTION_VIEW_PROFILE:   // the friend's statistics, also a screen of their own
        strncpy(m_friendName, m_name, 0x10);
        g_frontEndShared.m_result = CFrontEndShared::RESULT_PLAYER_STATS;
    startSound:
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        if (g_sfx.m_selectStarted)
            return;
        g_sfx.m_selectStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        return;
    // The next ones only ask "Are you sure ...?"; the state sends the request.
    case ACTION_BLOCK_MAIL:
        m_state = STATE_ASK_BLOCK_MAIL;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_ASK_BLOCK_MESSAGES], ANSWER_NO, false);
        return;
    case ACTION_UNBLOCK_MAIL:
        m_state = STATE_ASK_UNBLOCK_MAIL;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_ASK_UNBLOCK_MESSAGES], ANSWER_NO, false);
        return;
    case ACTION_ACCEPT_REQUEST:
        m_state = STATE_ASK_ACCEPT;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_ASK_ACCEPT_FRIEND], ANSWER_NO, false);
        return;
    case ACTION_REJECT_REQUEST:
        m_state = STATE_ASK_REJECT;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_ASK_REJECT_FRIEND], ANSWER_NO, false);
        return;
    case ACTION_BLOCK_REQUEST:
        m_state = STATE_ASK_BLOCK;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_ASK_BLOCK_REQUESTS], ANSWER_NO, false);
        return;
    case ACTION_ADD_FRIEND:
        m_removeStep = REMOVE_ASK;
        m_state = STATE_ADDING_FRIEND;
        if (g_buddyClient.AskFriend(m_name, (BuddyDoneT)LobbyAskDone, this)) {
            LobbyAskDone(false, this);
            return;
        }
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_ADDING_FRIEND], ANSWER_NONE, false);
        return;
    case ACTION_REMOVE:
    case ACTION_REMOVE_OTHER:
        m_removeStep = REMOVE_ASK;
        m_answer = false;
        m_state = STATE_ASK_REMOVE;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_ASK_REMOVE_FRIEND], ANSWER_NO, false);
        return;
    case ACTION_REVOKE_REQUEST:
        m_state = STATE_ASK_REVOKE;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        {   // FeSetPrompt written out; button2 must be declared first
            const unsigned short *text = g_textBank->strings[TEXT_ASK_REVOKE_REQUEST];
            const unsigned short *button2 = 0;
            const unsigned short *button1 = 0;
            if (g_promptButtons[MSGBOX_YES_NO].first <= 9)
                button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_YES_NO].first]];
            if (g_promptButtons[MSGBOX_YES_NO].second <= 9)
                button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_YES_NO].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_YES_NO, text, button1, button2, ANSWER_NO, false);
        }
        return;
    }
}

// FUNCTION: 0x00093890 ?PollJoinMessage@CB3OnlineBuddiesMenuPage@@
// STATE_JOINING: OK on a message about joining goes back to the list. While the friend is looked up the box has no OK.
void CB3OnlineBuddiesMenuPage::PollJoinMessage()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_OK) {
        g_widgetMgr.m_messageBox.DoRelease();
        EnterBrowse();
    }
}

// FUNCTION: 0x000938c0 ?PollMessageKeyboard@CB3OnlineBuddiesMenuPage@@
// STATE_TYPE_MAIL: the keyboard for a message; back closes it. Must be one if / else if chain without `return` in the arms.
void CB3OnlineBuddiesMenuPage::PollMessageKeyboard()
{
    CONV_STACK_THIS();
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_onScreenKeyboard;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    bool hit = false;
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[kMenuLeft].pressed) {
            hit = true;
            break;
        }
    }
    if (hit) {
        w.SelectNextLeft();
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuRight(0)) {
        w.SelectNextRight();
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuUp(0)) {
        w.SelectNextUp();
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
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
        if (g_game.input.MenuBack(0)) {
            OnKeyboardCancel();
            g_sfx.PlayKbDelete();
        }
    }
}

// FUNCTION: 0x00093af0 ?PollMailSent@CB3OnlineBuddiesMenuPage@@
// STATE_SENDING_MAIL: OK on "The mail has been sent to your friend", or on the message that it was not.
void CB3OnlineBuddiesMenuPage::PollMailSent()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_OK) {
        g_widgetMgr.m_messageBox.DoRelease();
        EnterBrowse();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x00093b60 ?PollFriendSearch@CB3OnlineBuddiesMenuPage@@
// STATE_SEARCHING: once the server has looked the typed name up, it is matched (ignoring case) against the users that the server
// found (BuddyApiNameAt; `foundName` is one of them, not one of the friends list) and a prompt says whether it is among them;
// then the menu for that player opens, or the list is shown again. STATE_TYPE_NAME: the keyboard for the name.
void CB3OnlineBuddiesMenuPage::PollFriendSearch()
{
    CONV_STACK_THIS();
    char foundName[0x10];
    CPad *pads[kNumPads];
    if (m_state == STATE_SEARCHING) {
        if (m_nameAnswered) {
            bool wasFound = m_nameFound;
            m_nameAnswered = false;
            if (wasFound) {
                m_nameFound = false;
                int index = 0;
                const char *name;
                bool finished = false;
                while (!finished) {
                    name = BuddyApiNameAt(g_buddyClient.m_ref, index);
                    if (!name) {
                        finished = true;
                    } else {
                        strncpy(foundName, name, 0x10);
                        index++;
                        if (_stricmp(foundName, m_friendName) == 0) {
                            m_nameFound = true;
                            strcpy(m_friendName, foundName);
                        }
                    }
                }
            }
            if (m_nameFound) {
                g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_FOUND], ANSWER_OK, false);
            } else {
                g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_FOUND], ANSWER_OK, false);
            }
        }
        if (g_widgetMgr.m_messageBox.Poll(0, true) != ANSWER_OK)
            return;
        if (m_nameFound) {
            m_nameFound = false;
            strcpy(m_name, &m_friendName[0]);
            m_state = STATE_FRIEND_MENU;
            g_widgetMgr.m_messageBox.DoRelease();
            if (g_widgetMgr.m_buddyDisplay.m_active) {
                g_widgetMgr.m_buddyDisplay.Release();
                g_widgetMgr.m_scrollBar.Release();
            }
            BuildFriendMenu(1);
        } else {
            g_widgetMgr.m_messageBox.DoRelease();
            EnterBrowse();
            g_sfx.PlaySelect();
        }
        return;
    }
    CB3OnScreenKeyboardComponent &keyboard = g_widgetMgr.m_onScreenKeyboard;
    if (g_game.input.MenuLeft(0)) {
        keyboard.SelectNextLeft();
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuRight(0)) {
        keyboard.SelectNextRight();
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuUp(0)) {
        keyboard.SelectNextUp();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuDown(0)) {
        keyboard.SelectNextDown();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuAccept(0)) {
        keyboard.PressKey(keyboard.m_selectedKey);
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressedLeftTrigger(0)) {
        keyboard.PressShift();
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressedRightTrigger(0)) {
        keyboard.PressCapsLock();
        g_sfx.PlayKbSelect();
    } else {
        g_game.input.GetPads(pads, 0);
        for (char padIndex = 0; padIndex < kNumPads; padIndex++) {
            CPad *pad = pads[padIndex];
            bool pressed = false;
            if (pad)
                pressed = pad->menu.rep[kMenuBlack].pressed != 0;
            if (pressed) {
                keyboard.PressSymbols();
                g_sfx.PlayKbSelect();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char padIndex = 0; padIndex < kNumPads; padIndex++) {
            CPad *pad = pads[padIndex];
            bool pressed = false;
            if (pad)
                pressed = pad->menu.rep[kMenuWhite].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                keyboard.PressAccents();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            OnKeyboardCancel();
            g_sfx.PlayKbDelete();
        }
    }
}

// FUNCTION: 0x00093f40 ?PollRemovePrompt@CB3OnlineBuddiesMenuPage@@
// Removing a friend, in steps (SubState): a yes to the prompt starts an unmute, remove or remove-friend request, each
// answer starts the next one that applies, the last step shows the result.
// Original bug kept: when no request is started, the first step tests `error` uninitialised.
void CB3OnlineBuddiesMenuPage::PollRemovePrompt()
{
    CONV_STACK_THIS();
    int result = g_widgetMgr.m_messageBox.Poll(0, true);
    int error;
    bool temporary;
    bool isFriend;
    switch (SubState()) {
    case REMOVE_ASK:
        if (result == ANSWER_YES) {
            bool muted;
            g_sfx.PlaySelect();
            m_answer = false;
            m_answered = false;
            g_buddyClient.IsMuted(m_name, &muted);
            g_buddyClient.IsTemp(m_name, &temporary);
            g_buddyClient.IsFriend(m_name, &isFriend);
            if (muted) {
                SubState() = REMOVE_UNBLOCK;
                error = g_buddyClient.Unmute(m_name, (BuddyDoneT)LobbyRemoveDone, this);
            } else if (temporary) {
                SubState() = REMOVE_TEMPORARY;
                error = g_buddyClient.RemoveBuddy(m_name, (BuddyDoneT)LobbyRemoveDone, this);
            } else if (isFriend) {
                SubState() = REMOVE_FRIEND;
                error = g_buddyClient.RemoveFriend(m_name, (BuddyDoneT)LobbyRemoveDone, this);
            }
            if (error == 0) {
                g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_REMOVING_FRIEND], ANSWER_NONE, false);
                return;
            }
            SubState() = REMOVE_SHOWN;
            g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_REMOVED], ANSWER_OK, false);
        } else if (result == ANSWER_NO) {
            g_sfx.PlayBack();
            g_widgetMgr.m_messageBox.DoRelease();
            EnterBrowse();
        }
        break;
    case REMOVE_UNBLOCK:
        if (!m_answered)
            return;
        if (m_answer) {
            m_answered = false;
            g_buddyClient.IsTemp(m_name, &temporary);
            g_buddyClient.IsFriend(m_name, &isFriend);
            if (temporary) {
                SubState() = REMOVE_TEMPORARY;
                error = g_buddyClient.RemoveBuddy(m_name, (BuddyDoneT)LobbyRemoveDone, this);
            } else if (isFriend) {
                SubState() = REMOVE_FRIEND;
                error = g_buddyClient.RemoveFriend(m_name, (BuddyDoneT)LobbyRemoveDone, this);
            } else {
                SubState() = REMOVE_SHOWN;
                g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_REMOVED], ANSWER_OK, false);
                return;
            }
            if (error == 0)
                return;
        }
        SubState() = REMOVE_SHOWN;
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_REMOVED], ANSWER_OK, false);
        break;
    case REMOVE_TEMPORARY:
        if (!m_answered)
            return;
        if (m_answer) {
            m_answered = false;
            g_buddyClient.IsFriend(m_name, &isFriend);
            if (isFriend) {
                SubState() = REMOVE_FRIEND;
                error = g_buddyClient.RemoveFriend(m_name, (BuddyDoneT)LobbyRemoveDone, this);
            } else {
                SubState() = REMOVE_SHOWN;
                g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_REMOVED], ANSWER_OK, false);
                return;
            }
            if (error == 0)
                return;
        }
        SubState() = REMOVE_SHOWN;
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_REMOVED], ANSWER_OK, false);
        break;
    case REMOVE_FRIEND:
        if (!m_answered)
            return;
        SubState() = REMOVE_SHOWN;
        if (m_answer) {
            g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_REMOVED], ANSWER_OK, false);
        } else {
            g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_REMOVED], ANSWER_OK, false);
        }
        break;
    case REMOVE_SHOWN:
        if (result == ANSWER_OK) {
            g_widgetMgr.m_messageBox.DoRelease();
            EnterBrowse();
            g_sfx.PlaySelect();
        }
        break;
    }
}

// FUNCTION: 0x000942b0 ?PollBlockMailPrompt@CB3OnlineBuddiesMenuPage@@
// "Block this player's mail?": yes sends the request, unless the mail is blocked already. OK on the result goes back to the list,
// no to the menu of the friend. The next five questions work the same way.
void CB3OnlineBuddiesMenuPage::PollBlockMailPrompt()
{
    int result = g_widgetMgr.m_messageBox.Poll(0, true);
    if (result == ANSWER_YES) {
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        bool muted;
        if (!entry)
            muted = false;
        else
            muted = BuddyRosterIsMuted(entry) == 1;
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        if (!muted) {
            g_buddyClient.m_muteDone = (BuddyDoneT)LobbyBlockMailDone;
            g_buddyClient.m_muteUser = this;
            if (BuddyTranslateError(BuddyApiMute(g_buddyClient.m_ref, m_name, BuddyMuteCallback, &g_buddyClient)) == 0) {
                entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
                if (entry)
                    BuddyRosterFreeMsgs(entry, 0);
                g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_BLOCKING_MESSAGES], ANSWER_NONE, false);
                return;
            }
            g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MESSAGES_NOT_BLOCKED], ANSWER_OK, false);
            return;
        }
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MESSAGES_NOT_BLOCKED], ANSWER_OK, false);
    } else {
        if (result == ANSWER_NO) {
            g_sfx.PlayBack();
            m_state = STATE_FRIEND_MENU;
            g_widgetMgr.m_messageBox.DoRelease();
        } else if (result == ANSWER_OK) {
            g_widgetMgr.m_messageBox.DoRelease();
            EnterBrowse();
            g_sfx.PlaySelect();
        }
    }
}

// FUNCTION: 0x000944b0 ?PollUnmutePrompt@CB3OnlineBuddiesMenuPage@@
// "Unblock this player's mail?": yes sends the request.
void CB3OnlineBuddiesMenuPage::PollUnmutePrompt()
{
    int result = g_widgetMgr.m_messageBox.Poll(0, true);
    if (result == ANSWER_YES) {
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        bool muted;
        if (!entry)
            muted = false;
        else
            muted = BuddyRosterIsMuted(entry) == 1;
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        if (muted) {
            g_buddyClient.m_unmuteDone = (BuddyDoneT)LobbyUnmuteDone;
            g_buddyClient.m_unmuteUser = (int)this;
            if (BuddyTranslateError(BuddyApiUnmute(g_buddyClient.m_ref, m_name, BuddyUnmuteCallback, &g_buddyClient)) == 0) {
                g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_UNBLOCKING_MESSAGES], ANSWER_NONE, false);
                return;
            }
            g_widgetMgr.m_messageBox.DoRelease();   // must have its own copy
            FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MESSAGES_NOT_UNBLOCKED], ANSWER_OK, false);
            return;
        }
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MESSAGES_NOT_UNBLOCKED], ANSWER_OK, false);
    } else {
        if (result == ANSWER_NO) {
            g_sfx.PlayBack();
            m_state = STATE_FRIEND_MENU;
            g_widgetMgr.m_messageBox.DoRelease();
        } else if (result == ANSWER_OK) {
            g_widgetMgr.m_messageBox.DoRelease();
            EnterBrowse();
            g_sfx.PlaySelect();
        }
    }
}

// FUNCTION: 0x00094690 ?PollRevokePrompt@CB3OnlineBuddiesMenuPage@@
// "Revoke the friend request?": yes takes our request back.
void CB3OnlineBuddiesMenuPage::PollRevokePrompt()
{
    int result = g_widgetMgr.m_messageBox.Poll(0, true);
    if (result == ANSWER_YES) {
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        int error = 1;
        bool asked = false;
        if (entry) {
            asked = BuddyRosterIsAsked(entry) == 1;
            if (asked) {
                g_buddyClient.m_askDone = (BuddyDoneT)FriendRevokedCallback;
                g_buddyClient.m_askUser = this;
                error = BuddyTranslateError(
                    BuddyApiAnswerFriend(g_buddyClient.m_ref, m_name, FRIENDANSWER_REVOKE, BuddyAskFriendCallback, &g_buddyClient));
                if (error == 0 && asked) {
                    g_widgetMgr.m_messageBox.DoRelease();
                    FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_REVOKING_REQUEST], ANSWER_NONE, false);
                    return;
                }
                g_widgetMgr.m_messageBox.DoRelease();   // must have its own copy
                FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_REQUEST_NOT_REVOKED], ANSWER_OK, false);
                return;
            }
        }
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_REQUEST_NOT_REVOKED], ANSWER_OK, false);
    } else {
        if (result == ANSWER_NO) {
            g_sfx.PlayBack();
            m_state = STATE_FRIEND_MENU;
        } else if (result == ANSWER_OK) {
            g_sfx.PlaySelect();
            EnterBrowse();
        } else
            return;
        g_widgetMgr.m_messageBox.DoRelease();
    }
}

// FUNCTION: 0x00094860 ?PollAcceptPrompt@CB3OnlineBuddiesMenuPage@@
// Three questions answer a player who asked us to be a friend: this one accepts, the next two reject and block.
void CB3OnlineBuddiesMenuPage::PollAcceptPrompt()
{
    int result = g_widgetMgr.m_messageBox.Poll(0, true);
    if (result == ANSWER_YES) {
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        int error = 1;
        bool askedUs = false;
        if (entry) {
            askedUs = BuddyRosterAskedUs(entry) == 1;
            if (askedUs) {
                g_buddyClient.m_askDone = (BuddyDoneT)LobbyAcceptDone;
                g_buddyClient.m_askUser = this;
                error = BuddyTranslateError(
                    BuddyApiAnswerFriend(g_buddyClient.m_ref, m_name, FRIENDANSWER_ACCEPT, BuddyAskFriendCallback, &g_buddyClient));
                if (error == 0 && askedUs) {
                    g_widgetMgr.m_messageBox.DoRelease();
                    FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_ACCEPTING_FRIEND], ANSWER_NONE, false);
                    return;
                }
                g_widgetMgr.m_messageBox.DoRelease();   // must have its own copy
                FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_ACCEPTED], ANSWER_OK, false);
                return;
            }
        }
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_ACCEPTED], ANSWER_OK, false);
    } else {
        if (result == ANSWER_NO) {
            g_sfx.PlayBack();
            m_state = STATE_FRIEND_MENU;
            g_widgetMgr.m_messageBox.DoRelease();
        } else if (result == ANSWER_OK) {
            g_widgetMgr.m_messageBox.DoRelease();
            EnterBrowse();
            g_sfx.PlaySelect();
        }
    }
}

// FUNCTION: 0x00094a30 ?PollRejectPrompt@CB3OnlineBuddiesMenuPage@@
void CB3OnlineBuddiesMenuPage::PollRejectPrompt()
{
    int result = g_widgetMgr.m_messageBox.Poll(0, true);
    if (result == ANSWER_YES) {
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        int error = 1;
        bool askedUs = false;
        if (entry) {
            askedUs = BuddyRosterAskedUs(entry) == 1;
            if (askedUs) {
                g_buddyClient.m_askDone = (BuddyDoneT)LobbyRejectDone;
                g_buddyClient.m_askUser = this;
                error = BuddyTranslateError(
                    BuddyApiAnswerFriend(g_buddyClient.m_ref, m_name, FRIENDANSWER_REJECT, BuddyAskFriendCallback, &g_buddyClient));
                if (error == 0 && askedUs) {
                    g_widgetMgr.m_messageBox.DoRelease();
                    FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_REJECTING_FRIEND], ANSWER_NONE, false);
                    return;
                }
                g_widgetMgr.m_messageBox.DoRelease();   // must have its own copy
                FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_REJECTED], ANSWER_OK, false);
                return;
            }
        }
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_REJECTED], ANSWER_OK, false);
    } else {
        if (result == ANSWER_NO) {
            g_sfx.PlayBack();
            m_state = STATE_FRIEND_MENU;
            g_widgetMgr.m_messageBox.DoRelease();
        } else if (result == ANSWER_OK) {
            g_widgetMgr.m_messageBox.DoRelease();
            g_sfx.PlaySelect();
            EnterBrowse();
        }
    }
}

// FUNCTION: 0x00094c00 ?PollBlockPrompt@CB3OnlineBuddiesMenuPage@@
void CB3OnlineBuddiesMenuPage::PollBlockPrompt()
{
    int result = g_widgetMgr.m_messageBox.Poll(0, true);
    if (result == ANSWER_YES) {
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        int error = 1;
        bool askedUs = false;
        if (entry) {
            askedUs = BuddyRosterAskedUs(entry) == 1;
            if (askedUs) {
                g_buddyClient.m_askDone = (BuddyDoneT)LobbyBlockDone;
                g_buddyClient.m_askUser = this;
                error = BuddyTranslateError(
                    BuddyApiAnswerFriend(g_buddyClient.m_ref, m_name, FRIENDANSWER_BLOCK, BuddyAskFriendCallback, &g_buddyClient));
                if (error == 0 && askedUs) {
                    g_widgetMgr.m_messageBox.DoRelease();
                    FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_BLOCKING_REQUESTS], ANSWER_NONE, false);
                    return;
                }
                g_widgetMgr.m_messageBox.DoRelease();   // must have its own copy
                FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_REQUESTS_NOT_BLOCKED], ANSWER_OK, false);
                return;
            }
        }
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_REQUESTS_NOT_BLOCKED], ANSWER_OK, false);
    } else {
        if (result == ANSWER_NO) {
            g_sfx.PlayBack();
            m_state = STATE_FRIEND_MENU;
            g_widgetMgr.m_messageBox.DoRelease();
        } else if (result == ANSWER_OK) {
            g_widgetMgr.m_messageBox.DoRelease();
            g_sfx.PlaySelect();
            EnterBrowse();
        }
    }
}

// FUNCTION: 0x00094dd0 ?LobbyFindDone@@YAX_NPAVCB3OnlineBuddiesMenuPage@@@Z
// FindUser's done callback (STATE_SEARCHING): keeps the answer for the next poll.
void LobbyFindDone(bool ok, CB3OnlineBuddiesMenuPage *screen)
{
    screen->m_nameFound = ok;
    screen->m_nameAnswered = true;
}

// FUNCTION: 0x00094df0 ?LobbyRemoveDone@@YAX_NPAVCB3OnlineBuddiesMenuPage@@@Z
// The callback of the requests of STATE_ASK_REMOVE: keeps the answer for the next step. The part for STATE_SEARCHING has no use:
// a search answers through LobbyFindDone.
void LobbyRemoveDone(bool ok, CB3OnlineBuddiesMenuPage *screen)
{
    screen->m_answer = ok;
    screen->m_answered = true;
    if (screen->m_state == CB3OnlineBuddiesMenuPage::STATE_SEARCHING) {
        if (ok) {
            g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_FOUND], ANSWER_OK, false);
        } else {
            g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_FOUND], ANSWER_OK, false);
        }
    }
}

// The callbacks of the requests: close the prompt that is shown meanwhile and say whether it worked.
// Each branch must make its own FeSetPrompt call.
// FUNCTION: 0x00094e90 ?LobbyBlockMailDone@@YAX_NPAX@Z
void LobbyBlockMailDone(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MESSAGES_BLOCKED], ANSWER_OK, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MESSAGES_NOT_BLOCKED], ANSWER_OK, false);
    }
}

// FUNCTION: 0x00094f10 ?LobbyUnmuteDone@@YAX_NPAX@Z
void LobbyUnmuteDone(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MESSAGES_UNBLOCKED], ANSWER_OK, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MESSAGES_NOT_UNBLOCKED], ANSWER_OK, false);
    }
}

// FUNCTION: 0x00094f90 ?LobbyAskDone@@YAX_NPAVCB3OnlineBuddiesMenuPage@@@Z
// STATE_ADDING_FRIEND: when it worked, straight back to the list.
void LobbyAskDone(bool ok, CB3OnlineBuddiesMenuPage *screen)
{
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    if (ok) {
        screen->EnterBrowse();
        return;
    }
    FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_ADDED], ANSWER_OK, false);
}

// FUNCTION: 0x00095010 ?LobbyAcceptDone@@YAX_NPAX@Z
void LobbyAcceptDone(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_ACCEPTED], ANSWER_OK, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_ACCEPTED], ANSWER_OK, false);
    }
}

// FUNCTION: 0x00095090 ?LobbyRejectDone@@YAX_NPAX@Z
void LobbyRejectDone(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_REJECTED], ANSWER_OK, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_REJECTED], ANSWER_OK, false);
    }
}

// FUNCTION: 0x00095110 ?LobbyBlockDone@@YAX_NPAX@Z
void LobbyBlockDone(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_REQUESTS_BLOCKED], ANSWER_OK, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_REQUESTS_NOT_BLOCKED], ANSWER_OK, false);
    }
}

// FUNCTION: 0x00095190 ?LobbyGameInfoCb@@YA_N_NPBDHHH0IPAVCB3OnlineBuddiesMenuPage@@@Z
// The lobby's answer to "where is this friend" (LobbyOnlineHookT; `name` is that of the game, `videoFormat` its GAMEFLAG_50HZ
// or _60HZ): shows an error prompt, or keeps the ids of the game and the room and joins the game, after asking for its password
// when it has one. A friend who is in no game, only in a room: goes to that lobby. ONLY-MATCHING: the gotos and the second test
// of `ok`.
bool LobbyGameInfoCb(bool ok, const char *name, int roomName, int roomId, int gameId, bool hasPassword,
                     unsigned videoFormat, CB3OnlineBuddiesMenuPage *screen)
{
    bool runs50Hz = (videoFormat >> 4) & 1;     // the friend's game; the two rates cannot play together
    if (!ok) {
        g_netSession.m_lobby.m_failed = false;
        g_netSession.m_lobby.m_busy = false;
        g_netSession.m_lobby.m_requestDone = true;
    }
    if (ok) {                                   // must not be an `else`
        if (gameId == 0)
            goto inRoom;
        if (runs50Hz) {
            if (g_graphicsManager.m_pal50)
                goto rateOk;
        } else if (!g_graphicsManager.m_pal50) {
            goto rateOk;
        }
        g_widgetMgr.m_messageBox.DoRelease();
        const unsigned short **strings = g_textBank->strings;
        if (runs50Hz)
            FeSetPrompt(MSGBOX_OK, strings[TEXT_HOST_RUNS_50HZ], ANSWER_OK, false);
        else
            FeSetPrompt(MSGBOX_OK, strings[TEXT_HOST_RUNS_60HZ], ANSWER_OK, false);
        return true;
    rateOk:
        if (gameId > 0) {
            strncpy(screen->m_gameName, name, 0x20);
            screen->m_gameId = gameId;
            screen->m_roomId = roomId;
            if (g_inLobbyGame) {
                if (g_netSession.m_lobby.m_gameId == gameId) {
                    g_widgetMgr.m_messageBox.DoRelease();
                    screen->EnterBrowse();
                    return true;
                }
                g_netSession.ClearAllPlayers();
                g_netSession.m_lobby.LeaveCurrentGame();
            }
            if (!hasPassword) {
                screen->m_joinPassword[0] = 0;
                screen->m_state = CB3OnlineBuddiesMenuPage::STATE_JOIN;
                return true;
            }
            screen->m_state = CB3OnlineBuddiesMenuPage::STATE_TYPE_PASSWORD;
            g_widgetMgr.m_messageBox.DoRelease();
            CB3OnScreenKeyboardComponent &panel = g_widgetMgr.m_onScreenKeyboard;
            panel.Show(true, 0);
            panel.m_allowedTextId = TEXT_LETTERS_PASSWORD;
            panel.SetupKeys(panel.m_shift ^ panel.m_capsLock, panel.m_symbols, panel.m_accents);
            panel.m_maxLength = 0x11;
            panel.SetText(g_textBank->strings[TEXT_ENTER_GAME_PASSWORD], true);
            return true;
        }
    inRoom:
        if (roomId > 0) {
            strncpy(screen->m_gameName, "", 0x20);
            float timer = g_feFadeDuration;
            screen->m_roomId = roomId;
            screen->m_joinPassword[0] = 0;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_LOBBY;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = timer;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            if (!g_sfx.m_selectStarted) {
                g_sfx.m_selectStarted = true;
                if (g_sfx.m_inGame) {
                    g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
                    return true;
                }
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
            }
            return true;
        }
    }
    g_widgetMgr.m_messageBox.DoRelease();
    FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_JOINING_FRIEND_FAILED], ANSWER_OK, false);
    return true;
}

// FUNCTION: 0x00095430 ?EnterBrowse@CB3OnlineBuddiesMenuPage@@
// Shows the friends list (STATE_LIST), with its widgets and hints, and closes the menu of a friend.
void CB3OnlineBuddiesMenuPage::EnterBrowse()
{
    m_state = STATE_LIST;
    if (!g_widgetMgr.m_buddyDisplay.m_active)
        g_widgetMgr.m_buddyDisplay.Prepare((int)m_listText);
    g_widgetMgr.m_buddyDisplay.m_inputEnabled = true;
    if (g_widgetMgr.m_buddyDisplay.m_cursorBar == 0)
        g_widgetMgr.m_buddyDisplay.m_cursorBar = g_frontEndShared.m_spritePool.Alloc((int)g_widgetMgr.m_buddyDisplay.m_root, g_widgetMgr.m_buddyDisplay.m_layer + 1);
    g_widgetMgr.m_buddyDisplay.PlaceCursorBar();
    if (g_widgetMgr.m_scrollVSelect.m_active)
        g_widgetMgr.m_scrollVSelect.DoRelease();
    if (!g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Init(&kScrollBarAnchor, &kScrollBarPivot, &m_view, krBrowseScrollSpanY);
    // The same prompts as in Activate.
    unsigned __int64 flags = HINT_BACK | HINT_SELECT | HINT_CHANGE | HINT_SEARCH | HINT_APPEAR_ONLINE;
    if (g_buddyClient.m_state != BUDDYSTATE_HIDDEN)
        flags = HINT_BACK | HINT_SELECT | HINT_CHANGE | HINT_SEARCH | HINT_APPEAR_OFFLINE;
    CFeWidget *prompt = &g_widgetMgr.m_prompts;  // must be released through a pointer (a virtual call)
    if (g_widgetMgr.m_prompts.m_active)
        prompt->Release();
    g_widgetMgr.m_prompts.Prepare(flags, PADARROW_UP_DOWN);
}

extern const float krOnlineDownArrowAnchorX;  // 0x00571968
extern const float krLobbyLabelPivotX;  // 0x00571920
extern const float krScrollLobbyAnchorY;  // 0x005718A4
extern const float krRowPitch;  // 0x005718AC the row pitch
extern const float krVSelectScrollArrowOffset;  // 0x0057190C
extern const float krScrollBarClearance;  // 0x00571950
extern const float krScrollListMenuExtentX;     // 0x005718C8 (scrollvselect.cpp's copy of the screen width)

// AddEntry written out: the menu below must use it at some places and call AddEntry at others.
static __forceinline void AddEntryHere(CB3OnlineBuddiesMenuPage *s, int textId, int value)
{
    CB3OnlineBuddiesMenuPage::SEntry *entry = &s->m_entries[s->m_numEntries];
    entry->text = g_textBank->strings[textId];
    entry->disabled = false;
    s->m_values[s->m_numEntries] = value;
    s->m_numEntries++;
}

// The same without the count bump (BuildFriendMenu's last entry of each path shares one increment).
static __forceinline void StoreEntryHere(CB3OnlineBuddiesMenuPage *s, int textId, int value)
{
    CB3OnlineBuddiesMenuPage::SEntry *entry = &s->m_entries[s->m_numEntries];
    entry->text = g_textBank->strings[textId];
    entry->disabled = false;
    s->m_values[s->m_numEntries] = value;
}

// CFeSprite::SetImage with the Draw2DImage callback, expanded in place.
static __forceinline void SetImageHere(CFeSprite *spr, const CVec2 &pos, const CVec2 &pivot, const CVec2 &size,
                                       const CVec4 *colour, CTexture *texture, const CVec2 *uv0, const CVec2 *uv1, int flags)
{
    CFeImageCtx *ctx = (CFeImageCtx *)spr->context;
    ctx->texture = texture;
    ctx->palette = flags;
    ctx->uv0 = *uv0;
    ctx->uv1 = *uv1;
    CVec2 off = size * pivot;
    spr->pos = pos - off;
    spr->size = size;
    spr->colour = *colour;
    spr->draw = (PFN_FeSpriteFn)Draw2DImage;
}

// CB3ScrollVSelectComponent::MoveBar expanded in place (the same body as src/frontend/widgets/scrollvselect.cpp).
static __forceinline void SlideBarHere(CB3ScrollVSelectComponent *w, float t)
{
    int idx = w->m_centreRow;
    CFeSpriteDef *row = w->m_labels[idx];
    float rowTop = row->size.x;
    float top = krScrollBarClearance + rowTop;
    CFeSpriteSetup *bar = (CFeSpriteSetup *)w->m_bar;
    float base = krScrollListMenuExtentX;
    t = (top - base) * t + base;
    float diff = t - top;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(diff * -0.5f, (float)idx * krRowPitch + w->m_top);
    float a = w->m_x - w->m_pivotX * rowTop;
    bar->SetupBar(&anchor, &pivot, diff + 640.0f, a, t, &g_frontEndShared.m_white);
}

// FUNCTION: 0x00095510 ?BuildFriendMenu@CB3OnlineBuddiesMenuPage@@QAEX_N@Z
// Builds the menu for the friend named m_name: which actions apply (messages, invite, join, mute, remove, answer a
// request, ...) become entries, then the list widget (g_widgetMgr+0xC8C) is set up over them. `justFound`: the player was
// found by name just now. The mix of AddEntry, AddEntryHere and StoreEntryHere and the order in the set-up must stay.
// muted = the player's mail is blocked, askedUs = the player asked us to be a friend, asked = we asked and have no answer yet,
// temporary = only in the list for now.
// Original bug kept: for a player who is not in the list, one just found, `state` and `sameGame` are tested uninitialised (JOIN).
void CB3OnlineBuddiesMenuPage::BuildFriendMenu(bool justFound)
{
    if (g_widgetMgr.m_prompts.m_active) {
        CFeWidget *prompt = &g_widgetMgr.m_prompts;
        prompt->Release();
    }
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);

    // How the player and we stand to each other.
    bool muted, askedUs, asked, temporary, isFriend;
    BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry == 0)
        muted = false;
    else
        muted = BuddyRosterIsMuted(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry == 0)
        askedUs = false;
    else
        askedUs = BuddyRosterAskedUs(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry == 0)
        asked = false;
    else
        asked = BuddyRosterIsAsked(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry == 0)
        temporary = false;
    else
        temporary = BuddyRosterIsTemp(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry == 0)
        isFriend = false;
    else
        isFriend = BuddyRosterIsFriend(entry) == 1;
    int state;
    g_buddyClient.GetBuddyState(m_name, &state);

    bool invitedUs = false;             // to a game
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry) {
        unsigned flags = BuddyRosterGetFlags(entry);
        if ((flags & 0x400000) && !(flags & 8))     // BUDDY_GAME_RECEIVED, _ACCEPTED (eaonline/buddyapi.h)
            invitedUs = true;
    }
    bool invited = false;               // we have invited the player
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry) {
        unsigned flags = BuddyRosterGetFlags(entry);
        if ((flags & 0x20000) && !(flags & 8))      // BUDDY_GAME_SENT, _ACCEPTED
            invited = true;
    }
    bool sameGame;                      // the player plays this game
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry)
        sameGame = BuddyRosterIsSameProduct(entry) != 0;
    bool noReply;                       // the entry is not a player who can be answered
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry == 0)
        noReply = false;
    else
        noReply = BuddyRosterIsNoReply(entry) == 1;

    // The entries that fit.
    m_numEntries = 0;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry) {
        if (BuddyRosterMsgCount(entry) > 0)
            AddEntryHere(this, TEXT_READ_MAIL, ACTION_READ_MAIL);
    }
    if (noReply) {
        StoreEntryHere(this, TEXT_REMOVE, ACTION_REMOVE_OTHER);
    } else {
        if (askedUs) {
            AddEntryHere(this, TEXT_ACCEPT_FRIEND_REQUEST, ACTION_ACCEPT_REQUEST);
            AddEntryHere(this, TEXT_REJECT_FRIEND_REQUEST, ACTION_REJECT_REQUEST);
            AddEntryHere(this, TEXT_BLOCK_FRIEND_REQUEST, ACTION_BLOCK_REQUEST);
        } else if (asked) {
            AddEntryHere(this, TEXT_REVOKE_FRIEND_REQUEST, ACTION_REVOKE_REQUEST);
        } else if (temporary) {
            AddEntry(TEXT_ADD_AS_FRIEND, ACTION_ADD_FRIEND, false);
            AddEntry(TEXT_REMOVE, ACTION_REMOVE_OTHER, false);
        } else if (!isFriend && justFound) {
            AddEntry(TEXT_ADD_AS_FRIEND, ACTION_ADD_FRIEND, false);
        } else {
            AddEntry(TEXT_REMOVE, ACTION_REMOVE, false);
            if (invitedUs) {
                AddEntry(TEXT_ACCEPT_GAME_INVITE, ACTION_ACCEPT_INVITE, false);
                AddEntry(TEXT_DECLINE_GAME_INVITE, ACTION_DECLINE_INVITE, false);
            }
            if (invited) {
                AddEntry(TEXT_CANCEL_GAME_INVITE, ACTION_CANCEL_INVITE, false);
            } else if (state == BUDDYSTATE_ONLINE && g_netSession.m_lobby.GetFreeSlots() > 0) {
                AddEntry(TEXT_INVITE_FRIEND, ACTION_INVITE, false);
            }
            AddEntry(TEXT_SEND_MAIL, ACTION_SEND_MAIL, false);
        }
        if (state == BUDDYSTATE_ONLINE && sameGame)
            AddEntryHere(this, TEXT_JOIN, ACTION_JOIN);
        AddEntryHere(this, TEXT_VIEW_PROFILE, ACTION_VIEW_PROFILE);
        if (!muted)
            StoreEntryHere(this, TEXT_BLOCK_MAIL, ACTION_BLOCK_MAIL);
        else
            StoreEntryHere(this, TEXT_UNBLOCK, ACTION_UNBLOCK_MAIL);
    }
    int total = m_numEntries + 1;
    m_numEntries = total;

    // The menu's widget: five rows of labels, the selected entry in the middle one, an arrow above and below.
    CFeListPos *list = (CFeListPos *)&m_pos;
    list->pos = 0;
    list->count = (unsigned short)total;

    CB3ScrollVSelectComponent *w = &g_widgetMgr.m_scrollVSelect;
    if (w->m_active)
        w->DoRelease();
    int tex = g_frontEndShared.m_spritePool.m_rootNode;
    w->m_active = true;
    float width = krMenuPageRightEdge - 30.0f - 64.0f;
    w->m_0B = false;
    int layer = w->m_layer;
    int rowLayer = layer + 1;
    w->m_maxTextWidth = width;
    w->m_arrowX = krOnlineDownArrowAnchorX;
    w->m_x = krLobbyLabelPivotX;
    w->m_pivotX = 0.5f;
    w->m_rows = 5;
    w->m_items = (CMenuItem *)m_entries;
    w->m_list = list;
    w->m_showGreyed = false;
    w->m_centreRow = 2;
    w->m_shown = -1;
    w->m_top = krScrollLobbyAnchorY - krRowPitch * 2.0f;
    w->m_pulseTime = -1.0f;
    CFeSpriteDef **rowSprites = w->m_labels;
    for (int i = 0; i < w->m_rows; i++) {
        rowSprites[i] = g_frontEndShared.m_spritePool.Alloc(tex, rowLayer);
        w->LayoutLabel(i);
    }
    w->m_upArrow = g_frontEndShared.m_spritePool.Alloc(tex, layer);
    w->m_downArrow = g_frontEndShared.m_spritePool.Alloc(tex, layer);
    CVec4 colour;
    float y = (float)(w->m_rows - 1) * krRowPitch * 0.0f + w->m_top - krVSelectScrollArrowOffset;
    colour = g_frontEndShared.colour;
    if (w->m_list->pos == 0)
        colour = g_frontEndShared.m_dimmed;
    SetImageHere((CFeSprite *)w->m_upArrow, CVec2(w->m_arrowX, y), CVec2(0.5f, 0.5f),
                 CVec2(17.0f, 9.0f), &colour, g_feSharedIconTextures[0], &g_iconRects[13].uv0, &g_iconRects[13].uv1, 0);
    CVec4 colour2;
    colour2 = g_frontEndShared.colour;
    // The down arrow sits below the last row: no `* 0.0f` as for the up arrow.
    float y2 = (float)(w->m_rows - 1) * krRowPitch + w->m_top;
    y2 += krVSelectScrollArrowOffset;
    if (w->m_list->pos == w->m_list->count - 1)
        colour2 = g_frontEndShared.m_dimmed;
    SetImageHere((CFeSprite *)w->m_downArrow, CVec2(w->m_arrowX, y2), CVec2(0.5f, 0.5f),
                 CVec2(17.0f, 9.0f), &colour2, g_feSharedIconTextures[0], &g_iconRects[14].uv0, &g_iconRects[14].uv1, 0);
    w->m_bar = g_frontEndShared.m_spritePool.Alloc(tex, layer);
    SlideBarHere(w, 0.0f);
}

// FUNCTION: 0x00095e60 ?LobbyInviteDone@@YAX_NPAX@Z
// STATE_INVITING: the server's answer to the invitation.
void LobbyInviteDone(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_INVITED], ANSWER_OK, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_INVITE_FAILED], ANSWER_OK, false);
    }
}

// FUNCTION: 0x00095ee0 ?PollInsertDisc@CB3OnlineBuddiesMenuPage@@
// CANCEL on "Insert %1 disc".
void CB3OnlineBuddiesMenuPage::PollInsertDisc()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_CANCEL) {
        g_widgetMgr.m_messageBox.DoRelease();
        EnterBrowse();
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====

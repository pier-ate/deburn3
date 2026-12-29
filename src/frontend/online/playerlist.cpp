// The online screen with a list of up to ten other players (CB3OnlinePlayersMenuPage) and a menu of what can be done with one:
// ask to be a friend, send a message, block their messages, statistics, feedback.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

// The size of the headset icon.
const float krHeadsetIconWidth  = 21.0f;
const float krHeadsetIconHeight = 14.0f;
const float krTableTextHeight = 24.0f;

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
#include "core/inobject.h"
#include "audio/sfxplayer.h"
#include "frontend/online/playerlist.h"
#include "frontend/online/lobbyroom.h"              // ClosePlayerList
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "net/netsession.h"
#include "core/textbank.h"
#include "frontend/online/boardinput.h"                // g_frontEndShared.m_strings.m_next
#include "cg1/unicode.h"
#include "cg1/buddyclient.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/messagereply.h"              // SentMailCallback
#include "frontend/online/lobbypage.h"                 // OnlineIsController
#include "frontend/online/friendslist.h"               // LobbyBlockMailDone
#include "frontend/barsprites.h"
#include "frontend/feheap.h"
#include "game/b3game.h"
#include "game/input.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krMenuTextHeight    = 26.0f;
const float krMenuRowHeight     = 34.0f;
const float krColumnGap         = 1.0f;
const float krHeadingTextHeight = 24.0f;

extern const CVec2 kTablePanelAnchor(48.0f, 112.0f);                    // 0x00405AA0
extern const CVec2 kTablePanelSize(544.0f, 288.0f);                     // 0x00405AA8
const float krActionsXInPixels = krMenuPageCentreX;                     // 0x0056F1AC 320
const float krRoomActionMenuMiddleY = krTilePixels * 16.0f;             // 0x0056F140 256
const CVec2 kPanelAnchor(48.0f, 112.0f);                                // 0x00405AB0
const CVec2 kPanelSize(544.0f, 288.0f);                                 // 0x00405AB8

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants266(float r) { return r * krColumnGap + r * krHeadingTextHeight + r * krPopupWidth; }

// The list record's position and count, as ints (the inline setter of the other online screens).
static __forceinline void SetListPos(CFeListPos *list, int pos, int count)
{
    list->pos = pos;
    list->count = count;
}
#include "core/vec2init.h"
#define g_sentFriendRequestTexture IN_OBJECT(g_carSlots, 0x600, CTexture **)  // 0x00464618 (g_carSlots+0x600)
#include "frontend/fetextures.h"        // g_lobbyIconsTexture
#include "net/recentplayers.h"
#define g_recentPlayers IN_OBJECT(g_netSession, 0x9970, CRecentPlayers *)  // 0x0057C2F0 the players met online last

#include <stddef.h>

// FUNCTION: 0x000ab850?OnlinePlayersActivate@@YA_NPAX@Z
// Makes PLAYERS the current screen (not the friends list): text buffers for the players met last, the title widgets and the
// first state.
bool OnlinePlayersActivate(void *screen)
{
    CB3OnlinePlayersMenuPage *page = (CB3OnlinePlayersMenuPage *)screen;
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = screen;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    int row = 0;
    do {
        UTF16 *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x10;
        page->m_names[row] = text;
        text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x10;
        page->m_extra[row] = text;
        row++;
    } while (row < 10);
    UTF16 *text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x10;
    page->m_workText = text;
    text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x20;
    page->m_unusedText = text;
    for (int i = 0; i < g_numRecentPlayers; i++)
        Utf8ToUnicode(g_recentPlayers.names[(unsigned char)i], page->m_names[i], 0x10);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
    page->LayoutTable();
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    SetListPos(&page->m_nameList, 0, g_numRecentPlayers);
    page->m_state = CB3OnlinePlayersMenuPage::STATE_PLAYERS;
    page->ShowPlayers();                // also closes the widgets that are open
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_OPTION_PLAYERS]);
    return true;
}

// FUNCTION: 0x000ab9c0 ?Update@CB3OnlinePlayersMenuPage@@UAEXXZ
// The per-frame state machine; only runs while the screen is fully shown.
void CB3OnlinePlayersMenuPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    if (m_state == STATE_LEAVE) {
        if (g_widgetMgr.m_messageBox.Poll(0, g_netSession.IsGameOwner() ? false : true) == ANSWER_OK) {
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            PlayFeBackSound();
        }
        return;
    }
    switch (m_state) {
    case STATE_PLAYERS:
        UpdatePlayerList();
        break;
    case STATE_MENU:
        UpdatePlayerMenu();
        break;
    case STATE_ADDING_FRIEND:
        PollAddingFriend();
        break;
    case STATE_TYPING_MAIL:
        UpdateKeyboard();
        break;
    case STATE_BLOCK_QUESTION:
        PollBlockMailPrompt();
        break;
    case STATE_REVOKE_QUESTION:
        PollRevokeQuestion();
        break;
    case STATE_MAIL_SENT:
        PollMailSent();
        break;
    }
}

// FUNCTION: 0x000abb20 ?PollMailSent@CB3OnlinePlayersMenuPage@@
// A prompt says what became of the message: accepting it rebuilds the menu.
void CB3OnlinePlayersMenuPage::PollMailSent()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_OK) {
        g_widgetMgr.m_messageBox.DoRelease();
        BuildMenu();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000abb90 ?UpdateKeyboard@CB3OnlinePlayersMenuPage@@QAEXXZ
// The keyboard for a message: back returns to the menu, the d-pad moves its cursor,
// accept presses the key, the triggers are shift and caps lock, Black shows the symbols and White the accents.
// White is read from other pads than the rest: see there.
// Must be one if / else if chain without returns in the arms.
void CB3OnlinePlayersMenuPage::UpdateKeyboard()
{
    CPad *in = &g_pads[g_padOfPlayer1];
    if (in->menu.rep[kMenuBack].pressed) {
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBDEL, 0.3f, 1.0f, false, 0.0f);
        if (m_state == STATE_TYPING_MAIL) {
            m_state = STATE_MENU;
            g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
        }
    } else if (in->menu.rep[kMenuLeft].pressed) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextLeft();
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
    } else if (in->menu.rep[kMenuRight].pressed) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextRight();
        g_sfx.Play(g_sfx.m_frontEndBank, SOUND_KBMOVE, 0.3f, 1.0f, false, 0.0f);
    } else if (in->menu.rep[kMenuUp].pressed) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextUp();
        g_sfx.PlayKbMove();
    } else if (in->menu.rep[kMenuDown].pressed) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextDown();
        g_sfx.PlayKbMove();
    } else if (in->menu.rep[kMenuAccept].pressed) {
        CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_onScreenKeyboard;
        w.PressKey(w.m_selectedKey);
        g_sfx.PlayKbSelect();
    } else if (in->menu.rep[kMenuLeftTrigger].pressed) {
        g_widgetMgr.m_onScreenKeyboard.PressShift();
        g_sfx.PlayKbSelect();
    } else if (in->menu.rep[kMenuRightTrigger].pressed) {
        g_widgetMgr.m_onScreenKeyboard.PressCapsLock();
        g_sfx.PlayKbSelect();
    } else {
        // Black counts on the active player's pad only. White is looked for as MenuAccept(0) looks for A: on the pad of player
        // 0, or on every free pad while that player has none. No reason for the difference is known. (`in` is never 0.)
        bool symbols = false;
        if (in)
            symbols = in->menu.rep[kMenuBlack].pressed != 0;
        if (symbols) {
            g_widgetMgr.m_onScreenKeyboard.PressSymbols();
            g_sfx.PlayKbSelect();
        } else {
            CPad *pads[kNumPads];
            g_game.input.GetPads(pads, 0);
            for (char i = 0; i < kNumPads; i++) {
                CPad *p = pads[i];
                bool hit = false;
                if (p)
                    hit = p->menu.rep[kMenuWhite].pressed != 0;
                if (hit) {
                    g_sfx.PlayKbSelect();
                    g_widgetMgr.m_onScreenKeyboard.PressAccents();
                    return;
                }
            }
        }
    }
}

// FUNCTION: 0x000abd70 ?ShowPlayers@CB3OnlinePlayersMenuPage@@
// Back to the list: closes the widgets and shows the list of players again.
void CB3OnlinePlayersMenuPage::ShowPlayers()
{
    m_state = STATE_PLAYERS;
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.Release();
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_tableSelect.m_active) {
        g_widgetMgr.m_tableSelect.m_active = false;
        if (g_widgetMgr.m_tableSelect.m_bar) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.m_bar);
            g_widgetMgr.m_tableSelect.m_bar = 0;
        }
    }
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    g_widgetMgr.m_table.PrepareSplitBackground(&kTablePanelAnchor, &g_playerTablePivot, &kTablePanelSize, &m_table);
    g_widgetMgr.m_table.FitToText();
}

extern CVec2 g_playerMenuPanelPivot;               // 0x004A3088 panel pivot

// One flag of the player in the friends library.
template <int (*Test)(BuddyRosterT *)>
static __forceinline bool RosterFlag(const char *name)
{
    BuddyRosterT *e = BuddyApiFind(g_buddyClient.m_ref, name);
    if (!e)
        return false;
    return Test(e) == 1;
}

// CB3OnlinePlayersMenuPage::AddItem written out: only the first entry must be a call of it.
static __forceinline void AddItemInline(CB3OnlinePlayersMenuPage *s, int value, bool disabled, int textId)
{
    CMenuItem *item = &s->m_items[s->m_numItems];
    item->text = g_textBank->strings[textId];
    item->disabled = disabled;
    item->isNew = false;
    s->m_values[s->m_numItems] = value;
    s->m_numItems++;
}

// The same for an entry whose flag is the negated argument. The negation must stay in here, not at the call.
static __forceinline void AddItemWhenOffline(CB3OnlinePlayersMenuPage *s, int value, bool online, int textId)
{
    CMenuItem *item = &s->m_items[s->m_numItems];
    item->text = g_textBank->strings[textId];
    item->disabled = !online;
    item->isNew = false;
    s->m_values[s->m_numItems] = value;
    s->m_numItems++;
}

// The menu widget's backing panel, made if it is not there. The layer must be an argument.
static __forceinline CFeSpriteSetup *MenuBackPanel(int layer)
{
    if (!g_widgetMgr.m_vSelect.m_panel)
        g_widgetMgr.m_vSelect.m_panel = g_frontEndShared.m_spritePool.Alloc((int)g_widgetMgr.m_vSelect.m_root, layer);
    return (CFeSpriteSetup *)g_widgetMgr.m_vSelect.m_panel;
}

// FUNCTION: 0x000abe10 ?BuildMenu@CB3OnlinePlayersMenuPage@@
// Closes the widgets and builds the menu for the player from what the friends library says, then lays it out with the
// vertical menu widget and a backing panel.
void CB3OnlinePlayersMenuPage::BuildMenu()
{
    m_state = STATE_MENU;
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.Release();
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_tableSelect.m_active) {
        g_widgetMgr.m_tableSelect.m_active = false;
        if (g_widgetMgr.m_tableSelect.m_bar) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.m_bar);
            g_widgetMgr.m_tableSelect.m_bar = 0;
        }
    }
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    // The entries that fit this player. AddItem, AddItemInline and AddItemWhenOffline all append one entry; which of them stands
    // where is for the bytes only.
    bool isFriend = RosterFlag<BuddyRosterIsFriend>(m_name);
    bool muted = RosterFlag<BuddyRosterIsMuted>(m_name);
    bool askedUs = RosterFlag<BuddyRosterAskedUs>(m_name);
    bool asked = RosterFlag<BuddyRosterIsAsked>(m_name);
    m_numItems = 0;
    if (!askedUs && !asked) {
        if (!isFriend && g_buddyClient.m_connected)
            AddItem(ACTION_ADD_FRIEND, false, TEXT_ADD_AS_FRIEND);
    } else if (asked && g_buddyClient.m_connected) {
        AddItemInline(this, ACTION_REVOKE_REQUEST, false, TEXT_REVOKE_FRIEND_REQUEST);
    }
    if (g_buddyClient.m_connected && isFriend)
        AddItemWhenOffline(this, ACTION_WRITE_MAIL, g_buddyClient.m_connected, TEXT_SEND_MAIL);   // connected, so never greyed out
    AddItemInline(this, ACTION_STATS, false, TEXT_VIEW_PROFILE);
    if (!muted && g_buddyClient.m_connected)
        AddItemInline(this, ACTION_BLOCK_MESSAGES, false, TEXT_BLOCK_MAIL);
    AddItemInline(this, ACTION_FEEDBACK, false, TEXT_FEEDBACK);
    // Shows them.
    CFeListPos *list = &m_menuList;
    list->count = m_numItems;
    list->pos = 0;
    g_widgetMgr.m_vSelect.Setup(krActionsXInPixels, krRoomActionMenuMiddleY, krMenuTextHeight, krMenuRowHeight, &m_menuList, m_items, true,
                              krMenuTotalWidth, false);
    MenuBackPanel(g_widgetMgr.m_vSelect.m_layer)->SetupPanelEx(&kPanelAnchor, &g_playerMenuPanelPivot, &kPanelSize, 0x1f, 0);
}

// FUNCTION: 0x000ac170 ?UpdatePlayerList@CB3OnlinePlayersMenuPage@@
// The list of players. Up/down move the cursor, accept copies the player's name and builds the menu,
// back leaves the screen, Y opens the friends list. When the friends library has reported something, the table is laid out again.
void CB3OnlinePlayersMenuPage::UpdatePlayerList()
{
    CPad *nav = &g_pads[g_padOfPlayer1];
    CB3TableSelectComponent &bar = g_widgetMgr.m_tableSelect;
    if (!bar.m_active) {
        bar.m_active = true;
        bar.m_0B = false;
        bar.m_list = &m_nameList;
        bar.m_shown = -1;
        bar.m_firstLine = 1;
        bar.m_table = g_widgetMgr.m_table.m_text;
    }
    bool changed = g_buddyClient.m_changed;          // set by the library's event callback
    g_buddyClient.m_changed = false;
    if (changed)
        LayoutTable();
    if (nav->menu.rep[kMenuUp].pressed && m_nameList.pos) {
        m_nameList.pos--;
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_VERTICAL, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_VERTICAL, 0.6f, 1.0f, false, 0.0f);
        }
    }
    if (nav->menu.rep[kMenuDown].pressed && m_nameList.pos + 1 < m_nameList.count) {
        m_nameList.pos++;
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_VERTICAL, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_VERTICAL, 0.6f, 1.0f, false, 0.0f);
        }
    } else if (nav->menu.rep[kMenuAccept].pressed) {
        PlayFeStartSound();
        strncpy(m_name, g_recentPlayers.names[(unsigned char)m_nameList.pos], 0x10);
        BuildMenu();
    }
    if (nav->menu.rep[kMenuBack].pressed)
        OnlineScreenBack(CFrontEndShared::RESULT_BACK);
    else if (nav->menu.rep[kMenuY].pressed) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_LIST;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000ac440 ?UpdatePlayerMenu@CB3OnlinePlayersMenuPage@@
// The menu of the chosen player. Up/down move the cursor; accept runs the entry's action; back (or a player
// without a name) returns to the list of players; Y opens the friends list.
void CB3OnlinePlayersMenuPage::UpdatePlayerMenu()
{
    CPad *nav = &g_pads[g_padOfPlayer1];
    if (!m_name[0]) {
        ShowPlayers();
        return;
    }
    if (nav->menu.rep[kMenuUp].pressed && m_menuList.pos) {
        m_menuList.pos--;
        return;
    }
    if (nav->menu.rep[kMenuDown].pressed && m_menuList.pos + 1 < m_menuList.count) {
        m_menuList.pos++;
        return;
    }
    if (nav->menu.rep[kMenuAccept].pressed && !m_items[m_menuList.pos].disabled) {
        g_sfx.PlaySelect();
        switch (m_values[m_menuList.pos]) {
        case ACTION_ADD_FRIEND:
            m_state = STATE_ADDING_FRIEND;
            if (g_buddyClient.AskFriend(m_name, (BuddyDoneT)FriendAddedCallback, this) == 0)
                FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_ADDING_FRIEND], ANSWER_NONE, false);
            else
                FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_ADDED], ANSWER_OK, false);
            return;
        case ACTION_REVOKE_REQUEST:
            m_state = STATE_REVOKE_QUESTION;
            FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_ASK_REVOKE_REQUEST], ANSWER_NO, false);
            return;
        case ACTION_WRITE_MAIL:
            m_state = STATE_TYPING_MAIL;
            g_widgetMgr.m_onScreenKeyboard.Show(true, 1);
            g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(TEXT_LETTERS_CHAT);
            return;
        case ACTION_STATS:
            g_frontEndShared.m_result = CFrontEndShared::RESULT_PLAYER_STATS;
            break;
        case ACTION_BLOCK_MESSAGES:
            m_state = STATE_BLOCK_QUESTION;
            FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_ASK_BLOCK_MESSAGES], ANSWER_NO, false);
            return;
        case ACTION_FEEDBACK:
            g_frontEndShared.m_result = CFrontEndShared::RESULT_REPORT_PLAYER;
            break;
        default:
            return;
        }
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
    } else if (nav->menu.rep[kMenuBack].pressed) {
        ShowPlayers();
    } else if (nav->menu.rep[kMenuY].pressed) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_LIST;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000ac720 ?PollAddingFriend@CB3OnlinePlayersMenuPage@@
// "Adding friend" gives way to a message about the result: accept returns to the menu.
void CB3OnlinePlayersMenuPage::PollAddingFriend()
{
    if (PromptState() == MSGBOX_OK) {
        if (g_game.input.MenuAccept(0)) {
            BuildMenu();
            g_sfx.PlaySelect();
        }
    }
}
void FriendRevokedCallback(char ok, void *user);

// FUNCTION: 0x000ac760 ?PollRevokeQuestion@CB3OnlinePlayersMenuPage@@
// "Revoke the friend request?": yes takes our request back; no, and OK on the message about the
// result, return to the menu. The repeated prompts must stay written out.
void CB3OnlinePlayersMenuPage::PollRevokeQuestion()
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
        // Taken back only if the library still knows the request; every other way ends in "not revoked", which is written
        // out twice below.
        if (entry) {
            asked =BuddyRosterIsAsked(entry) == 1;
            if (asked) {
                g_buddyClient.m_askDone = (BuddyDoneT)FriendRevokedCallback;
                g_buddyClient.m_askUser = this;
                error = BuddyTranslateError(
                    BuddyApiAnswerFriend(g_buddyClient.m_ref, m_name, FRIENDANSWER_REVOKE, BuddyAskFriendCallback, &g_buddyClient));
                if (error == ONLINEERROR_NONE && asked) {
                    g_widgetMgr.m_messageBox.DoRelease();
                    const unsigned short *const *strings = g_textBank->strings;
                    const unsigned short *text = strings[TEXT_REVOKING_REQUEST];
                    const unsigned short *button1 = 0;
                    const unsigned short *button2 = 0;
                    if (g_promptButtons[MSGBOX_TEXT].first <= 9)
                        button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].first]];
                    if (g_promptButtons[MSGBOX_TEXT].second <= 9)
                        button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].second]];
                    g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_TEXT, text, button1, button2, ANSWER_NONE, false);
                    return;
                }
                g_widgetMgr.m_messageBox.DoRelease();
                const unsigned short *const *strings = g_textBank->strings;
                const unsigned short *text = strings[TEXT_REQUEST_NOT_REVOKED];
                const unsigned short *button1 = 0;
                const unsigned short *button2 = 0;
                if (g_promptButtons[MSGBOX_OK].first <= 9)
                    button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].first]];
                if (g_promptButtons[MSGBOX_OK].second <= 9)
                    button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].second]];
                g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK, text, button1, button2, ANSWER_OK, false);
                return;
            }
        }
        g_widgetMgr.m_messageBox.DoRelease();
        const unsigned short *const *strings = g_textBank->strings;
        const unsigned short *text = strings[TEXT_REQUEST_NOT_REVOKED];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[MSGBOX_OK].first <= 9)
            button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].first]];
        if (g_promptButtons[MSGBOX_OK].second <= 9)
            button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].second]];
        g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK, text, button1, button2, ANSWER_OK, false);
    } else {
        if (result == ANSWER_NO)
            g_sfx.PlayBack();
        else if (result == ANSWER_OK)
            g_sfx.PlaySelect();
        else
            return;
        m_state = STATE_MENU;
        BuildMenu();
    }
}

// FUNCTION: 0x000ac920 ?FriendRevokedCallback@@YAXDPAX@Z
// The answer to taking a friend request back: shows its result as a prompt.
void FriendRevokedCallback(char ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_REQUEST_REVOKED], ANSWER_OK, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_REQUEST_NOT_REVOKED], ANSWER_OK, false);
    }
}

// FUNCTION: 0x000ac9a0 ?PollBlockMailPrompt@CB3OnlinePlayersMenuPage@@
// "Block messages from this person?": yes sends the request (its callback shows the result); no, and OK on that
// message, return to the menu.
void CB3OnlinePlayersMenuPage::PollBlockMailPrompt()
{
    int result = g_widgetMgr.m_messageBox.Poll(0, !OnlineIsController());
    if (result == ANSWER_YES) {
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        g_buddyClient.m_muteDone = (BuddyDoneT)LobbyBlockMailDone;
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
        }
    } else if (result == ANSWER_OK) {
        g_sfx.PlaySelect();
        BuildMenu();
    } else if (result == ANSWER_NO) {
        BuildMenu();
        g_sfx.PlayBack();
    }
}

// The cell callbacks DrawFeCellFitB (0x001C3750) and FeGetCellTextSize (0x001C4750): cg1/fenode.h.
// 0x211460: the number that the player's console sends along with its state; this game sends 1 when a headset is plugged in, else 0.
extern "C" int BuddyRosterPresence(BuddyRosterT *entry);
struct CFont;

// Whether the named player was asked to be a friend. Returns 0, or ONLINEERROR_NOT_FOUND when the library does not know the player
// (as CBuddyClient::IsMuted, 0x1BDD50).
static __forceinline int WasAskedAsFriend(const char *name, bool *out)
{
    BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, name);
    if (entry == 0) {
        *out = false;
        return ONLINEERROR_NOT_FOUND;
    }
    *out = BuddyRosterIsAsked(entry) == 1;
    return 0;
}
// FUNCTION: 0x000acb90 ?LayoutTable@CB3OnlinePlayersMenuPage@@QAEXXZ
// Lays the 11 x 4 table out: the sizes of the rows and columns, the captions, two texts and an icon for each player, the
// headset icon, and what each cell draws: the first icon only for a player we asked to be a friend, the second only when the
// player has a headset.
// ONLY-MATCHING: the order of the statements and the form of the tests must stay.
void CB3OnlinePlayersMenuPage::LayoutTable()
{
    CB3OnlinePlayersMenuPage *t = this;
    t->m_table.rows = t->m_tableRows;
    t->m_table.cols = t->m_tableCols;
    t->m_table.cells = &t->m_cells[0][0];
    t->m_table.workText = t->m_workText;
    t->m_table.numRows = ROWS;
    t->m_table.numCols = COLS;
    t->m_table.maxSize = CVec2(-1.0f, -1.0f);
    // The widths of the columns and the heights of the rows.
    t->m_tableCols[COL_REQUEST].size = krTableTextHeight;
    t->m_tableCols[COL_REQUEST].gap = 7.0f;
    t->m_tableCols[COL_REQUEST].flexible = false;
    t->m_tableCols[COL_HEADSET].size = krHeadsetIconWidth;
    t->m_tableCols[COL_HEADSET].gap = 10.0f;
    t->m_tableCols[COL_HEADSET].flexible = false;
    t->m_tableCols[COL_NAME].flexible = false;
    t->m_tableCols[COL_NAME].gap = 10.0f;
    t->m_tableCols[COL_NAME].size = 464.0f;
    t->m_tableCols[COL_EXTRA].gap = 0.0f;
    t->m_tableCols[COL_EXTRA].size = 0.0f;
    t->m_tableCols[COL_EXTRA].flexible = false;
    t->m_tableRows[0].size = krTableTextHeight;
    t->m_tableRows[0].gap = 0.0f;
    t->m_tableRows[0].flexible = false;
    // must be written out, no loop or setter
    t->m_tableRows[1].gap = 1.0f;
    t->m_tableRows[1].size = krTableTextHeight;
    t->m_tableRows[1].flexible = false;
    t->m_tableRows[2].gap = 1.0f;
    t->m_tableRows[2].size = krTableTextHeight;
    t->m_tableRows[2].flexible = false;
    t->m_tableRows[3].gap = 1.0f;
    t->m_tableRows[3].size = krTableTextHeight;
    t->m_tableRows[3].flexible = false;
    t->m_tableRows[4].gap = 1.0f;
    t->m_tableRows[4].size = krTableTextHeight;
    t->m_tableRows[4].flexible = false;
    t->m_tableRows[5].gap = 1.0f;
    t->m_tableRows[5].size = krTableTextHeight;
    t->m_tableRows[5].flexible = false;
    t->m_tableRows[6].gap = 1.0f;
    t->m_tableRows[6].size = krTableTextHeight;
    t->m_tableRows[6].flexible = false;
    t->m_tableRows[7].gap = 1.0f;
    t->m_tableRows[7].size = krTableTextHeight;
    t->m_tableRows[7].flexible = false;
    t->m_tableRows[8].gap = 1.0f;
    t->m_tableRows[8].size = krTableTextHeight;
    t->m_tableRows[8].flexible = false;
    t->m_tableRows[9].gap = 1.0f;
    t->m_tableRows[9].size = krTableTextHeight;
    t->m_tableRows[9].flexible = false;
    t->m_tableRows[10].gap = 1.0f;
    t->m_tableRows[10].size = krTableTextHeight;
    t->m_tableRows[10].flexible = false;

    // The captions of the names and of the second text (that one is not drawn).
    t->m_nameCaption.colour = g_frontEndShared.colour;
    t->m_nameCaption.pivot = CVec2(0.0f, 0.0f);
    t->m_nameCaption.height = krTableTextHeight;
    t->m_nameCaption.font = g_graphicsManager.m_fontSmall;
    t->m_nameCaption.style = 0;
    t->m_nameCaption.text = g_textBank->strings[TEXT_PLAYER_LIST_NAME];
    t->m_nameCaption.pivot = CVec2(0.0f, 0.0f);
    t->m_extraCaption.colour = g_frontEndShared.colour;
    t->m_extraCaption.height = krTableTextHeight;
    t->m_extraCaption.pivot = CVec2(0.0f, 0.0f);
    t->m_extraCaption.font = g_graphicsManager.m_fontSmall;
    t->m_extraCaption.style = 0;
    t->m_extraCaption.text = g_textBank->strings[TEXT_RANK];
    t->m_extraCaption.pivot = CVec2(1.0f, 0.0f);

    // Ten rows: two labels and an icon each.
    for (int i = 0; i < 10; i++) {
        t->m_nameTexts[i].colour = g_frontEndShared.colour;
        t->m_nameTexts[i].height = krTableTextHeight;
        t->m_nameTexts[i].font = g_graphicsManager.m_fontSmall;
        t->m_nameTexts[i].style = 0;
        t->m_nameTexts[i].text = t->m_names[i];
        t->m_nameTexts[i].pivot = CVec2(0.0f, 0.0f);
        t->m_extraTexts[i].colour = g_frontEndShared.colour;
        t->m_extraTexts[i].height = krTableTextHeight;
        t->m_extraTexts[i].font = g_graphicsManager.m_fontSmall;
        t->m_extraTexts[i].style = 0;
        t->m_extraTexts[i].text = t->m_extra[i];
        t->m_extraTexts[i].pivot = CVec2(1.0f, 0.0f);
        t->m_requestIcons[i].size = CVec2(20.0f, 22.0f);
        t->m_requestIcons[i].colour = g_frontEndShared.colour;
        t->m_requestIcons[i].texture = g_sentFriendRequestTexture;
        t->m_requestIcons[i].uv0 = g_iconRects[0].uv0;
        t->m_requestIcons[i].uv1 = g_iconRects[0].uv1;
        t->m_requestIcons[i].pivot = CVec2(0.5f, 0.5f);
    }
    // The headset icon: white, with its pivot on the left edge.
    t->m_headsetIcon.size = CVec2(krHeadsetIconWidth, krHeadsetIconHeight);
    {
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = 1.0f;
        t->m_headsetIcon.colour = white;
    }
    t->m_headsetIcon.texture = g_lobbyIconsTexture;
    t->m_headsetIcon.uv0 = g_iconRects[4].uv0;
    t->m_headsetIcon.uv1 = g_iconRects[4].uv1;
    t->m_headsetIcon.pivot = CVec2(0.0f, 0.5f);

    // The grid of cell callbacks.
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            if (row == ROW_CAPTIONS && col == COL_NAME) {
                t->m_cells[row][col].draw = (PTableCellCb)DrawFeCellFitB;
                t->m_cells[row][col].measure = (PTableCellCb)FeGetCellTextSize;
                t->m_cells[row][col].record = &t->m_nameCaption;
            } else if (row == ROW_CAPTIONS && col == COL_REQUEST) {
                t->m_cells[row][col].draw = 0;
                t->m_cells[row][col].measure = 0;
            } else if (row == ROW_CAPTIONS && col == COL_HEADSET) {
                t->m_cells[row][col].draw = 0;
                t->m_cells[row][col].measure = 0;
            } else if (row == ROW_CAPTIONS && col == COL_EXTRA) {
                t->m_cells[row][col].draw = 0;
                t->m_cells[row][col].measure = 0;
                t->m_cells[row][col].record = &t->m_extraCaption;
            } else if (col == COL_REQUEST) {
                bool asked = false;
                if (g_buddyClient.m_connected && row - 1 < g_numRecentPlayers)
                    WasAskedAsFriend(g_recentPlayers.names[(unsigned char)(row - 1)], &asked);
                if (!asked) {
                    t->m_cells[row][col].draw = 0;
                    t->m_cells[row][col].measure = 0;
                } else {
                    t->m_cells[row][col].draw = (PTableCellCb)DrawFeIcon;
                    t->m_cells[row][col].measure = (PTableCellCb)FeGetIconSize;
                }
                t->m_cells[row][col].record = &t->m_requestIcons[row - 1];
            } else if (col == COL_HEADSET) {
                int headset = 0;
                if (g_buddyClient.m_connected && row - 1 < g_numRecentPlayers) {
                    BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, g_recentPlayers.names[(unsigned char)(row - 1)]);
                    if (entry)
                        headset = BuddyRosterPresence(entry);
                }
                if (headset == 0) {
                    t->m_cells[row][col].draw = 0;
                    t->m_cells[row][col].measure = 0;
                } else {
                    t->m_cells[row][col].draw = (PTableCellCb)DrawFeIcon;
                    t->m_cells[row][col].measure = (PTableCellCb)FeGetIconSize;
                }
                t->m_cells[row][col].record = &t->m_headsetIcon;
            } else if (col == COL_NAME) {
                t->m_cells[row][col].draw = (PTableCellCb)DrawFeCellFitB;
                t->m_cells[row][col].measure = (PTableCellCb)FeGetCellTextSize;
                t->m_cells[row][col].record = &t->m_nameTexts[row - 1];
            } else if (col == COL_EXTRA) {
                t->m_cells[row][col].draw = 0;
                t->m_cells[row][col].measure = 0;
                t->m_cells[row][col].record = &t->m_extraTexts[row - 1];
            }
        }
    }
}

// FUNCTION: 0x000add60 ?OnKeyboardDone@CB3OnlinePlayersMenuPage@@
// The text of the message was confirmed: sends it to the chosen player and waits on the
// result prompt; an empty text rebuilds the menu.
void CB3OnlinePlayersMenuPage::OnKeyboardDone()
{
    if (m_state == STATE_TYPING_MAIL) {
        g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
        const UTF16 *typed = g_widgetMgr.m_onScreenKeyboard.m_text;
        if (WStrLen(typed) > 0) {
            char text[200];
            UnicodeToUtf8(typed, text, 200);
            m_state = STATE_MAIL_SENT;
            g_buddyClient.m_sendDone = SentMailCallback;
            g_buddyClient.m_sendUser = this;
            int error = BuddyTranslateError(BuddyApiSendText(g_buddyClient.m_ref, m_name, text,
                                                             BuddySendCallback, &g_buddyClient));
            if (error == 0) {
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_TEXT, g_textBank->strings[TEXT_SENDING_MAIL], ANSWER_NONE, false);
            } else {
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_MAIL_NOT_DELIVERED], ANSWER_OK, false);
            }
        } else {
            BuildMenu();
        }
    }
}

// FUNCTION: 0x000adee0 ?OnKeyboardCancel@CB3OnlinePlayersMenuPage@@
// Goes back to the menu and closes the keyboard.
void CB3OnlinePlayersMenuPage::OnKeyboardCancel()
{
    if (m_state == STATE_TYPING_MAIL) {
        m_state = STATE_MENU;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
    }
}

// FUNCTION: 0x000adf10 ?FriendAddedCallback@@YAXDPAX@Z
// The answer to a friend request: shows its result as a prompt. Each branch must make its own FeSetPrompt call.
void FriendAddedCallback(char ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_ADDED], ANSWER_OK, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FRIEND_NOT_ADDED], ANSWER_OK, false);
    }
}

// FUNCTION: 0x000adf90 ?AddItem@CB3OnlinePlayersMenuPage@@
// Appends an entry to the menu.
void CB3OnlinePlayersMenuPage::AddItem(int value, bool disabled, int textId)
{
    CMenuItem *item = &m_items[m_numItems];
    item->text = g_textBank->strings[textId];
    item->disabled = disabled;
    item->isNew = false;
    m_values[m_numItems] = value;
    m_numItems++;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
CVec2 g_playerTablePivot(0.0f, 0.0f);                       // 0x004A3080 the pivot of the table
CVec2 g_playerMenuPanelPivot(0.0f, 0.0f);                           // 0x004A3088
// ==== end of data ====

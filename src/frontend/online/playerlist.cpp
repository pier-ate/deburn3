// The online screen with a list of up to ten other players (CB3OnlinePlayersMenuPage) and a menu of what can be done with one:
// ask to be a friend, send a message, mute, statistics, feedback.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

const float krArrowIconWidth  = 21.0f;
const float krArrowIconHeight = 14.0f;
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
#include "frontend/online/lobbyroom.h"              // CloseEntryWidgets
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "net/netsession_min.h"
#include "core/textbank.h"
#include "frontend/online/boardinput.h"                // g_feFade.m_strings.m_next
#include "cg1/unicode.h"
#include "cg1/buddyclient.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/messagereply.h"              // SentMailCallback
#include "frontend/online/lobbypage.h"                 // OnlineIsController
#include "frontend/online/friendslist.h"               // LobbyMuteDone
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

extern const CVec2 kClosePanelAnchor(48.0f, 112.0f);                    // 0x00405AA0
extern const CVec2 kClosePanelSize(544.0f, 288.0f);                     // 0x00405AA8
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

// FUNCTION: 0x000ab850?OnlineFriendsActivate@@YA_NPAX@Z
// Makes this the current screen: text buffers for the list of players, the title widgets and the first state.
bool OnlineFriendsActivate(void *screen)
{
    CB3OnlinePlayersMenuPage *self = (CB3OnlinePlayersMenuPage *)screen;
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = CFeFade::PHASE_FADE_IN;
    int n = 0;
    do {
        UTF16 *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        self->m_names[n] = text;
        text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        self->m_extra[n] = text;
        n++;
    } while (n < 10);
    UTF16 *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x10;
    self->m_workText = text;
    text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    self->m_unusedText = text;
    for (int i = 0; i < g_numFriends; i++)
        Utf8ToUnicode(g_recentPlayers.names[(unsigned char)i], self->m_names[i], 0x10);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_prompts.Prepare(0x145, 3);
    self->LayoutTable();
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    SetListPos(&self->m_nameList, 0, g_numFriends);
    self->m_state = CB3OnlinePlayersMenuPage::STATE_PLAYERS;
    self->CloseWidgets();
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_OPTION_PLAYERS]);
    return true;
}

// FUNCTION: 0x000ab9c0 ?Update@CB3OnlinePlayersMenuPage@@UAEXXZ
// The per-frame state machine; only runs while the front end is in phase 5.
void CB3OnlinePlayersMenuPage::Update()
{
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;
    if (m_state == STATE_LEAVE) {
        if (g_widgetMgr.m_messageBox.Poll(0, g_netSession.IsGameOwner() ? false : true) == 0) {
            g_feFade.m_startFlag = false;
            g_feFade.m_result = 3;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_BACK;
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
        PollFriendPrompt();
        break;
    case STATE_TYPING_MAIL:
        UpdateKeyboard();
        break;
    case STATE_BLOCK_QUESTION:
        PollMutePrompt();
        break;
    case STATE_REVOKE_QUESTION:
        PollFriendRequestPrompt();
        break;
    case STATE_MAIL_SENT:
        PollMailSent();
        break;
    }
}

// FUNCTION: 0x000abb20 ?PollMailSent@CB3OnlinePlayersMenuPage@@
// State 4 (a prompt is up): accepting it rebuilds the menu.
void CB3OnlinePlayersMenuPage::PollMailSent()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == 0) {
        g_widgetMgr.m_messageBox.DoRelease();
        BuildMenu();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000abb90 ?UpdateKeyboard@CB3OnlinePlayersMenuPage@@QAEXXZ
// State 3, the keyboard for a message: back returns to the menu (state 1), the d-pad moves its cursor,
// accept presses the key, the triggers are shift and caps lock, Black shows the symbols and White (of any pad) the accents.
// Must be one if / else if chain without returns in the arms.
void CB3OnlinePlayersMenuPage::UpdateKeyboard()
{
    CPad *in = &g_onlinePlayers[g_onlineActivePlayer];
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
        w.PressKey(w.m_page);
        g_sfx.PlayKbSelect();
    } else if (in->menu.rep[kMenuLeftTrigger].pressed) {
        g_widgetMgr.m_onScreenKeyboard.SelectShift();
        g_sfx.PlayKbSelect();
    } else if (in->menu.rep[kMenuRightTrigger].pressed) {
        g_widgetMgr.m_onScreenKeyboard.SelectCapsLock();
        g_sfx.PlayKbSelect();
    } else {
        bool symbols = false;
        if (in)
            symbols = in->menu.rep[kMenuBlack].pressed != 0;
        if (symbols) {
            g_widgetMgr.m_onScreenKeyboard.SelectSymbols();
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
                    g_widgetMgr.m_onScreenKeyboard.SelectAccents();
                    return;
                }
            }
        }
    }
}

// FUNCTION: 0x000abd70 ?CloseWidgets@CB3OnlinePlayersMenuPage@@
// Back to state 0: closes the widgets and shows the list of players again.
void CB3OnlinePlayersMenuPage::CloseWidgets()
{
    m_state = STATE_PLAYERS;
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.Release();
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_tableSelect.m_active) {
        g_widgetMgr.m_tableSelect.m_active = false;
        if (g_widgetMgr.m_tableSelect.m_bar) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.m_bar);
            g_widgetMgr.m_tableSelect.m_bar = 0;
        }
    }
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    g_widgetMgr.m_table.PrepareSplitBackground(&kClosePanelAnchor, &g_feTextBoxSize, &kClosePanelSize, &m_table);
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

// The menu widget's backing panel, made on first use. The layer must be an argument.
static __forceinline CFeSpriteSetup *MenuBackPanel(int layer)
{
    if (!g_widgetMgr.m_vSelect.m_panel)
        g_widgetMgr.m_vSelect.m_panel = g_feFade.m_texDict.Alloc((int)g_widgetMgr.m_vSelect.m_root, layer);
    return (CFeSpriteSetup *)g_widgetMgr.m_vSelect.m_panel;
}

// FUNCTION: 0x000abe10 ?BuildMenu@CB3OnlinePlayersMenuPage@@
// Closes the widgets and builds the menu for the player from what the friends library says (pending = is a friend,
// flagged = is muted, invited = asked us, blocked = was asked), then lays it out with the vertical menu widget and a
// backing panel.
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
            g_feFade.m_texDict.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.m_bar);
            g_widgetMgr.m_tableSelect.m_bar = 0;
        }
    }
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    bool pending = RosterFlag<BuddyRosterIsFriend>(m_name);
    bool flagged = RosterFlag<BuddyRosterIsMuted>(m_name);
    bool invited = RosterFlag<BuddyRosterAskedUs>(m_name);
    bool blocked = RosterFlag<BuddyRosterIsAsked>(m_name);
    m_numItems = 0;
    if (!invited && !blocked) {
        if (!pending && g_buddyClient.m_connected)
            AddItem(0, false, 0x4e);
    } else if (blocked && g_buddyClient.m_connected) {
        AddItemInline(this, 1, false, TEXT_REVOKE_FRIEND_REQUEST);
    }
    if (g_buddyClient.m_connected && pending)
        AddItemWhenOffline(this, 2, g_buddyClient.m_connected, 0x1c);   // connected, so never greyed out
    AddItemInline(this, 3, false, TEXT_VIEW_PROFILE);
    if (!flagged && g_buddyClient.m_connected)
        AddItemInline(this, 4, false, TEXT_BLOCK_MAIL);
    AddItemInline(this, 5, false, TEXT_FEEDBACK);
    CFeListPos *list = &m_menuList;
    list->count = m_numItems;
    list->pos = 0;
    g_widgetMgr.m_vSelect.Setup(krActionsXInPixels, krRoomActionMenuMiddleY, krMenuTextHeight, krMenuRowHeight, &m_menuList, m_items, true,
                              krMenuTotalWidth, false);
    MenuBackPanel(g_widgetMgr.m_vSelect.m_layer)->SetupPanelEx(&kPanelAnchor, &g_playerMenuPanelPivot, &kPanelSize, 0x1f, 0);
}

// FUNCTION: 0x000ac170 ?UpdatePlayerList@CB3OnlinePlayersMenuPage@@
// State 0: the list of players. Up/down move the cursor, accept copies the player's name and builds the menu,
// back leaves the screen, Y opens the friends list.
void CB3OnlinePlayersMenuPage::UpdatePlayerList()
{
    CPad *nav = &g_onlinePlayers[g_onlineActivePlayer];
    CB3TableSelectComponent &bar = g_widgetMgr.m_tableSelect;
    if (!bar.m_active) {
        bar.m_active = true;
        bar.m_0B = false;
        bar.m_list = &m_nameList;
        bar.m_shown = -1;
        bar.m_firstCell = 1;
        bar.m_table = g_widgetMgr.m_table.m_text;
    }
    bool kicked = g_buddyClient.m_kicked;
    g_buddyClient.m_kicked = false;
    if (kicked)
        LayoutTable();
    if (nav->menu.rep[kMenuUp].pressed && m_nameList.pos) {
        m_nameList.pos--;
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_VERTICAL, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_VERTICAL, 0.6f, 1.0f, false, 0.0f);
        }
    }
    if (nav->menu.rep[kMenuDown].pressed && m_nameList.pos + 1 < m_nameList.count) {
        m_nameList.pos++;
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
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
        OnlineScreenBack(3);
    else if (nav->menu.rep[kMenuY].pressed) {
        g_feFade.m_result = 0x24;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = CFeFade::PHASE_FORWARD;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000ac440 ?UpdatePlayerMenu@CB3OnlinePlayersMenuPage@@
// State 1: the menu of the chosen player. Up/down move the cursor; accept runs the entry's action (0 ask to be a friend, 1 take
// that request back, 2 write a message, 3 statistics, 4 block messages, 5 feedback); back returns to the list of players.
void CB3OnlinePlayersMenuPage::UpdatePlayerMenu()
{
    CPad *nav = &g_onlinePlayers[g_onlineActivePlayer];
    if (!m_name[0]) {
        CloseWidgets();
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
        case 0:
            m_state = STATE_ADDING_FRIEND;
            if (g_buddyClient.AskFriend(m_name, (BuddyDoneT)FriendAddedCallback, this) == 0)
                FeSetPrompt(0, g_textBank->strings[TEXT_ADDING_FRIEND], 0xF, false);
            else
                FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_NOT_ADDED], 0, false);
            return;
        case 1:
            m_state = STATE_REVOKE_QUESTION;
            FeSetPrompt(7, g_textBank->strings[TEXT_ASK_REVOKE_REQUEST], 5, false);
            return;
        case 2:
            m_state = STATE_TYPING_MAIL;
            g_widgetMgr.m_onScreenKeyboard.Show(true, 1);
            g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(TEXT_LETTERS_CHAT);
            return;
        case 3:
            g_feFade.m_result = 0x2C;
            break;
        case 4:
            m_state = STATE_BLOCK_QUESTION;
            FeSetPrompt(7, g_textBank->strings[TEXT_ASK_BLOCK_MESSAGES], 5, false);
            return;
        case 5:
            g_feFade.m_result = 0x2A;
            break;
        default:
            return;
        }
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = CFeFade::PHASE_FORWARD;
        PlayFeStartSound();
    } else if (nav->menu.rep[kMenuBack].pressed) {
        CloseWidgets();
    } else if (nav->menu.rep[kMenuY].pressed) {
        g_feFade.m_result = 0x24;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = CFeFade::PHASE_FORWARD;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000ac720 ?PollFriendPrompt@CB3OnlinePlayersMenuPage@@
void CB3OnlinePlayersMenuPage::PollFriendPrompt()
{
    if (PromptState() == 2) {
        if (g_game.input.MenuAccept(0)) {
            BuildMenu();
            g_sfx.PlaySelect();
        }
    }
}
void FriendRevokedCallback(char flag, void *user);

// FUNCTION: 0x000ac760 ?PollFriendRequestPrompt@CB3OnlinePlayersMenuPage@@
// State 7, "revoke the friend request?": yes sends answer 2, which takes our request back; no, and OK on the message about the
// result, return to the menu. The repeated prompts must stay written out.
void CB3OnlinePlayersMenuPage::PollFriendRequestPrompt()
{
    int result = g_widgetMgr.m_messageBox.Poll(0, true);
    if (result == 4) {
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        int error = 1;
        bool blocked = false;
        if (entry) {
            blocked = BuddyRosterIsAsked(entry) == 1;
            if (blocked) {
                g_buddyClient.m_askDone = (BuddyDoneT)FriendRevokedCallback;
                g_buddyClient.m_askUser = this;
                error = BuddyTranslateError(
                    BuddyApiAnswerFriend(g_buddyClient.m_ref, m_name, 2, BuddyAskFriendCallback, &g_buddyClient));
                if (error == 0 && blocked) {
                    g_widgetMgr.m_messageBox.DoRelease();
                    const unsigned short *const *strings = g_textBank->strings;
                    const unsigned short *text = strings[TEXT_REVOKING_REQUEST];
                    const unsigned short *button1 = 0;
                    const unsigned short *button2 = 0;
                    if (g_promptButtons[0].first <= 9)
                        button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
                    if (g_promptButtons[0].second <= 9)
                        button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
                    g_widgetMgr.m_messageBox.SetPromptTexts(0, text, button1, button2, 0xF, false);
                    return;
                }
                g_widgetMgr.m_messageBox.DoRelease();
                const unsigned short *const *strings = g_textBank->strings;
                const unsigned short *text = strings[TEXT_REQUEST_NOT_REVOKED];
                const unsigned short *button1 = 0;
                const unsigned short *button2 = 0;
                if (g_promptButtons[2].first <= 9)
                    button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
                if (g_promptButtons[2].second <= 9)
                    button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
                g_widgetMgr.m_messageBox.SetPromptTexts(2, text, button1, button2, 0, false);
                return;
            }
        }
        g_widgetMgr.m_messageBox.DoRelease();
        const unsigned short *const *strings = g_textBank->strings;
        const unsigned short *text = strings[TEXT_REQUEST_NOT_REVOKED];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[2].first <= 9)
            button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
        if (g_promptButtons[2].second <= 9)
            button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
        g_widgetMgr.m_messageBox.SetPromptTexts(2, text, button1, button2, 0, false);
    } else {
        if (result == 5)
            g_sfx.PlayBack();
        else if (result == 0)
            g_sfx.PlaySelect();
        else
            return;
        m_state = STATE_MENU;
        BuildMenu();
    }
}

// FUNCTION: 0x000ac920 ?FriendRevokedCallback@@YAXDPAX@Z
void FriendRevokedCallback(char flag, void *user)
{
    if (flag) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_REQUEST_REVOKED], 0, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_REQUEST_NOT_REVOKED], 0, false);
    }
}

// FUNCTION: 0x000ac9a0 ?PollMutePrompt@CB3OnlinePlayersMenuPage@@
// State 5, "block messages from this person?": yes sends the request (its callback shows the result); no, and OK on that
// message, return to the menu.
void CB3OnlinePlayersMenuPage::PollMutePrompt()
{
    int result = g_widgetMgr.m_messageBox.Poll(0, !OnlineIsController());
    if (result == 4) {
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        g_buddyClient.m_muteDone = (BuddyDoneT)LobbyMuteDone;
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
            if (g_promptButtons[0].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
            if (g_promptButtons[0].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(0, text, button1, button2, 0xF, false);
        } else {
            g_widgetMgr.m_messageBox.DoRelease();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[TEXT_MESSAGES_NOT_BLOCKED];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[2].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
            if (g_promptButtons[2].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(2, text, button1, button2, 0, false);
        }
    } else if (result == 0) {
        g_sfx.PlaySelect();
        BuildMenu();
    } else if (result == 5) {
        BuildMenu();
        g_sfx.PlayBack();
    }
}

// The cell callbacks DrawFeCellFitB (0x001C3750) and FeGetCellTextSize (0x001C4750): cg1/fenode.h.
extern "C" int BuddyRosterPresence(BuddyRosterT *entry);     // 0x211460 (its name is a guess)
struct CFont;

// Whether the named player was asked to be a friend. Returns 0, or 5 when the library does not know the player (as
// CBuddyClient::IsMuted, 0x1BDD50).
static __forceinline int WasAskedAsFriend(const char *name, bool *out)
{
    BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, name);
    if (entry == 0) {
        *out = false;
        return 5;
    }
    *out = BuddyRosterIsAsked(entry) == 1;
    return 0;
}
// FUNCTION: 0x000acb90 ?LayoutTable@CB3OnlinePlayersMenuPage@@QAEXXZ
// Lays the 11 x 4 table out: the sizes of the rows and columns, the captions, two texts and an icon for each player, the
// message icon, and what each cell draws: the first icon only for a player we asked to be a friend, the second only when there
// is a message from them.
// ONLY-MATCHING: the order of the statements and the form of the tests must stay.
void CB3OnlinePlayersMenuPage::LayoutTable()
{
    CB3OnlinePlayersMenuPage *t = this;
    t->m_table.rows = t->m_tableRows;
    t->m_table.cols = t->m_tableCols;
    t->m_table.cells = &t->m_cells[0][0];
    t->m_table.workText = t->m_workText;
    t->m_table.numRows = 11;
    t->m_table.numCols = 4;
    t->m_table.maxSize = CVec2(-1.0f, -1.0f);
    t->m_tableCols[0].size = krTableTextHeight;
    t->m_tableCols[0].gap = 7.0f;
    t->m_tableCols[0].flexible = false;
    t->m_tableCols[1].size = krArrowIconWidth;
    t->m_tableCols[1].gap = 10.0f;
    t->m_tableCols[1].flexible = false;
    t->m_tableCols[2].flexible = false;
    t->m_tableCols[2].gap = 10.0f;
    t->m_tableCols[2].size = 464.0f;
    t->m_tableCols[3].gap = 0.0f;
    t->m_tableCols[3].size = 0.0f;
    t->m_tableCols[3].flexible = false;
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
    t->m_nameCaption.colour = g_feFade.colour;
    t->m_nameCaption.pivot = CVec2(0.0f, 0.0f);
    t->m_nameCaption.height = krTableTextHeight;
    t->m_nameCaption.font = g_graphicsManager.m_fontSmall;
    t->m_nameCaption.style = 0;
    t->m_nameCaption.text = g_textBank->strings[TEXT_PLAYER_LIST_NAME];
    t->m_nameCaption.pivot = CVec2(0.0f, 0.0f);
    t->m_extraCaption.colour = g_feFade.colour;
    t->m_extraCaption.height = krTableTextHeight;
    t->m_extraCaption.pivot = CVec2(0.0f, 0.0f);
    t->m_extraCaption.font = g_graphicsManager.m_fontSmall;
    t->m_extraCaption.style = 0;
    t->m_extraCaption.text = g_textBank->strings[TEXT_RANK];
    t->m_extraCaption.pivot = CVec2(1.0f, 0.0f);

    // Ten rows: two labels and an icon each.
    for (int i = 0; i < 10; i++) {
        t->m_nameTexts[i].colour = g_feFade.colour;
        t->m_nameTexts[i].height = krTableTextHeight;
        t->m_nameTexts[i].font = g_graphicsManager.m_fontSmall;
        t->m_nameTexts[i].style = 0;
        t->m_nameTexts[i].text = t->m_names[i];
        t->m_nameTexts[i].pivot = CVec2(0.0f, 0.0f);
        t->m_extraTexts[i].colour = g_feFade.colour;
        t->m_extraTexts[i].height = krTableTextHeight;
        t->m_extraTexts[i].font = g_graphicsManager.m_fontSmall;
        t->m_extraTexts[i].style = 0;
        t->m_extraTexts[i].text = t->m_extra[i];
        t->m_extraTexts[i].pivot = CVec2(1.0f, 0.0f);
        t->m_requestIcons[i].size = CVec2(20.0f, 22.0f);
        t->m_requestIcons[i].colour = g_feFade.colour;
        t->m_requestIcons[i].texture = g_sentFriendRequestTexture;
        t->m_requestIcons[i].uv0 = g_iconRects[0].uv0;
        t->m_requestIcons[i].uv1 = g_iconRects[0].uv1;
        t->m_requestIcons[i].pivot = CVec2(0.5f, 0.5f);
    }
    // The message icon: white, with its pivot on the left edge.
    t->m_messageIcon.size = CVec2(krArrowIconWidth, krArrowIconHeight);
    {
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = 1.0f;
        t->m_messageIcon.colour = white;
    }
    t->m_messageIcon.texture = g_lobbyIconsTexture;
    t->m_messageIcon.uv0 = g_iconRects[4].uv0;
    t->m_messageIcon.uv1 = g_iconRects[4].uv1;
    t->m_messageIcon.pivot = CVec2(0.0f, 0.5f);

    // The grid of cell callbacks.
    for (int row = 0; row < 11; row++) {
        for (int col = 0; col < 4; col++) {
            if (row == 0 && col == 2) {
                t->m_cells[row][col].draw = (PTableCellCb)DrawFeCellFitB;
                t->m_cells[row][col].measure = (PTableCellCb)FeGetCellTextSize;
                t->m_cells[row][col].record = &t->m_nameCaption;
            } else if (row == 0 && col == 0) {
                t->m_cells[row][col].draw = 0;
                t->m_cells[row][col].measure = 0;
            } else if (row == 0 && col == 1) {
                t->m_cells[row][col].draw = 0;
                t->m_cells[row][col].measure = 0;
            } else if (row == 0 && col == 3) {
                t->m_cells[row][col].draw = 0;
                t->m_cells[row][col].measure = 0;
                t->m_cells[row][col].record = &t->m_extraCaption;
            } else if (col == 0) {
                bool blocked = false;
                if (g_buddyClient.m_connected && row - 1 < g_numFriends)
                    WasAskedAsFriend(g_recentPlayers.names[(unsigned char)(row - 1)], &blocked);
                if (!blocked) {
                    t->m_cells[row][col].draw = 0;
                    t->m_cells[row][col].measure = 0;
                } else {
                    t->m_cells[row][col].draw = (PTableCellCb)DrawFeIcon;
                    t->m_cells[row][col].measure = (PTableCellCb)FeGetIconSize;
                }
                t->m_cells[row][col].record = &t->m_requestIcons[row - 1];
            } else if (col == 1) {
                int message = 0;
                if (g_buddyClient.m_connected && row - 1 < g_numFriends) {
                    BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, g_recentPlayers.names[(unsigned char)(row - 1)]);
                    if (entry)
                        message = BuddyRosterPresence(entry);
                }
                if (message == 0) {
                    t->m_cells[row][col].draw = 0;
                    t->m_cells[row][col].measure = 0;
                } else {
                    t->m_cells[row][col].draw = (PTableCellCb)DrawFeIcon;
                    t->m_cells[row][col].measure = (PTableCellCb)FeGetIconSize;
                }
                t->m_cells[row][col].record = &t->m_messageIcon;
            } else if (col == 2) {
                t->m_cells[row][col].draw = (PTableCellCb)DrawFeCellFitB;
                t->m_cells[row][col].measure = (PTableCellCb)FeGetCellTextSize;
                t->m_cells[row][col].record = &t->m_nameTexts[row - 1];
            } else if (col == 3) {
                t->m_cells[row][col].draw = 0;
                t->m_cells[row][col].measure = 0;
                t->m_cells[row][col].record = &t->m_extraTexts[row - 1];
            }
        }
    }
}

// FUNCTION: 0x000add60 ?OnKeyboardDone@CB3OnlinePlayersMenuPage@@
// The text typed in state 3 was confirmed: sends it to the chosen player and waits on the
// result prompt (state 4); an empty text rebuilds the menu.
void CB3OnlinePlayersMenuPage::OnKeyboardDone()
{
    if (m_state == STATE_TYPING_MAIL) {
        g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
        const UTF16 *name = g_widgetMgr.m_onScreenKeyboard.m_text;
        if (WStrLen(name) > 0) {
            char text[200];
            UnicodeToUtf8(name, text, 200);
            m_state = STATE_MAIL_SENT;
            g_buddyClient.m_sendDone = SentMailCallback;
            g_buddyClient.m_sendUser = this;
            int error = BuddyTranslateError(BuddyApiSendText(g_buddyClient.m_ref, m_name, text,
                                                             BuddySendCallback, &g_buddyClient));
            if (error == 0) {
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(0, g_textBank->strings[TEXT_SENDING_MAIL], 0xF, false);
            } else {
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(2, g_textBank->strings[TEXT_MAIL_NOT_DELIVERED], 0, false);
            }
        } else {
            BuildMenu();
        }
    }
}

// FUNCTION: 0x000adee0 ?OnKeyboardCancel@CB3OnlinePlayersMenuPage@@
// State 3 goes back to the menu and closes the keyboard (g_widgetMgr+0xF40).
void CB3OnlinePlayersMenuPage::OnKeyboardCancel()
{
    if (m_state == STATE_TYPING_MAIL) {
        m_state = STATE_MENU;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
    }
}

// FUNCTION: 0x000adf10 ?FriendAddedCallback@@YAXDPAX@Z
// The answer to a friend request: shows its result as a prompt. Each branch must make its own FeSetPrompt call.
void FriendAddedCallback(char flag, void *user)
{
    if (flag) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_ADDED], 0, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_NOT_ADDED], 0, false);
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
CVec2 g_feTextBoxSize(0.0f, 0.0f);                       // 0x004A3080
CVec2 g_playerMenuPanelPivot(0.0f, 0.0f);                           // 0x004A3088
// ==== end of data ====

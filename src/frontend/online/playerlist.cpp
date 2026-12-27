// The online screen with a list of up to ten other players (CB3OnlinePlayersMenuPageStorage) and a menu of what can be done with one:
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
#include "frontend/online/friendslist.h"               // LobbyPromptCb0
#include "net/fesprites.h"
#include "frontend/feheap.h"
#include "game/raceobj.h"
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

// The fields OnlineFriendsActivate fills (CB3OnlinePlayersMenuPage keeps them as padding).
struct CFriendsScreenView
{
    char     m_pad00[0xcf4];
    UTF16   *m_names[10];               // +0xCF4 the persona names, 0x10 characters each
    UTF16   *m_extra[10];               // +0xD1C
    UTF16   *m_workText;                     // +0xD44 0x10 characters
    UTF16   *m_d48;                     // +0xD48 0x20 characters
};
// The list record's position and count, as ints (the inline setter of the other online screens).
static __forceinline void SetListPos(CFeListPos *list, int pos, int count)
{
    list->pos = pos;
    list->count = count;
}
#include "core/vec2init.h"
#define g_sentFriendRequestTexture IN_OBJECT(g_carSlots, 0x600, int *)  // 0x00464618 (g_carSlots+0x600)
#include "frontend/fetextures.h"        // g_lobbyIconsTexture

#include <stddef.h>

// FUNCTION: 0x000ab850?OnlineFriendsActivate@@YA_NPAX@Z
// Makes this the current screen: text buffers for the list of players, the title widgets and the first state.
bool OnlineFriendsActivate(void *screen)
{
    CB3OnlinePlayersMenuPage *self = (CB3OnlinePlayersMenuPage *)screen;
    CFriendsScreenView *view = (CFriendsScreenView *)screen;
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    int n = 0;
    do {
        UTF16 *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        view->m_names[n] = text;
        text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        view->m_extra[n] = text;
        n++;
    } while (n < 10);
    UTF16 *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x10;
    view->m_workText = text;
    text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    view->m_d48 = text;
    for (int i = 0; i < g_numFriends; i++)
        Utf8ToUnicode((const char *)&g_netSession + 0x9970 + (unsigned char)i * 16, view->m_names[i], 0x10);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_prompts.Prepare(0x145, 3);
    self->LayoutTable();
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    SetListPos(&self->m_nameList, 0, g_numFriends);
    self->m_state = CB3OnlinePlayersMenuPage::STATE_PLAYERS;
    self->CloseWidgets();
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x2AF]);
    return true;
}

// FUNCTION: 0x000ab9c0 ?Update@CB3OnlinePlayersMenuPage@@UAEXXZ
// The per-frame state machine; only runs while the front end is in phase 5.
void CB3OnlinePlayersMenuPage::Update()
{
    if (g_feFade.m_phase != 5)
        return;
    if (m_state == STATE_LEAVE) {
        if (g_widgetMgr.m_messageBox.Poll(0, g_netSession.IsGameOwner() ? false : true) == 0) {
            g_feFade.m_startFlag = false;
            g_feFade.m_result = 3;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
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

// The button flags of a player's input record that the page menu reads (shorts; placeholders).
struct COnlineMenuKeys
{
    char  m_pad00[0x10];
    short m_left;                         // +0x10 left
    char  m_pad12[0x1C - 0x12];
    short m_right;                         // +0x1C right
    char  m_pad1E[0x28 - 0x1E];
    short m_up;                         // +0x28 up
    char  m_pad2A[0x34 - 0x2A];
    short m_down;                         // +0x34 down
    char  m_pad36[0x40 - 0x36];
    short m_accept;                         // +0x40 accept
    char  m_pad42[0x58 - 0x42];
    short m_back;                         // +0x58 back
    char  m_pad5A[0xA0 - 0x5A];
    short m_shiftPage;                         // +0xA0 page 1
    char  m_padA2[0xAC - 0xA2];
    short m_capsLock;                         // +0xAC page 2
    char  m_padAE[0xB8 - 0xAE];
    short m_symbols;                         // +0xB8 page 3
};

// FUNCTION: 0x000abb90 ?UpdateKeyboard@CB3OnlinePlayersMenuPage@@QAEXXZ
// State 3, the keyboard for a message: back returns to the menu (state 1), the d-pad moves its cursor,
// accept presses the key, and the page buttons of the active player (or of any pad, page 4) switch pages.
// Must be one if / else if chain without returns in the arms.
void CB3OnlinePlayersMenuPage::UpdateKeyboard()
{
    COnlineMenuKeys *in = (COnlineMenuKeys *)&g_onlinePlayers[g_onlineActivePlayer];
    if (in->m_back) {
        g_sfx.Play(g_sfx.m_frontEndBank, 0x87F985B778000000ui64, 0.3f, 1.0f, false, 0.0f);
        if (m_state == STATE_TYPING_MAIL) {
            m_state = STATE_MENU;
            g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
        }
    } else if (in->m_left) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextLeft();
        g_sfx.Play(g_sfx.m_frontEndBank, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (in->m_right) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextRight();
        g_sfx.Play(g_sfx.m_frontEndBank, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (in->m_up) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextUp();
        g_sfx.PlayKbMove();
    } else if (in->m_down) {
        g_widgetMgr.m_onScreenKeyboard.SelectNextDown();
        g_sfx.PlayKbMove();
    } else if (in->m_accept) {
        CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_onScreenKeyboard;
        w.PressKey(w.m_page);
        g_sfx.PlayKbSelect();
    } else if (in->m_shiftPage) {
        g_widgetMgr.m_onScreenKeyboard.SelectShift();
        g_sfx.PlayKbSelect();
    } else if (in->m_capsLock) {
        g_widgetMgr.m_onScreenKeyboard.SelectCapsLock();
        g_sfx.PlayKbSelect();
    } else {
        bool page3 = false;
        if (in)
            page3 = in->m_symbols != 0;
        if (page3) {
            g_widgetMgr.m_onScreenKeyboard.SelectSymbols();
            g_sfx.PlayKbSelect();
        } else {
            CPad *pads[kNumPads];
            g_game.input.GetPads(pads, 0);
            for (char i = 0; i < kNumPads; i++) {
                CPad *p = pads[i];
                bool hit = false;
                if (p)
                    hit = p->menu.rep[15].pressed != 0;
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
// Back to state 0: closes the widgets and shows the persona list again.
void CB3OnlinePlayersMenuPage::CloseWidgets()
{
    m_state = STATE_PLAYERS;
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.Release();
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_tableSelect.m_active) {
        g_widgetMgr.m_tableSelect.m_active = false;
        if (g_widgetMgr.m_tableSelect.Raw<void *>(0x14)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.Raw<void *>(0x14));
            g_widgetMgr.m_tableSelect.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    g_widgetMgr.m_table.PrepareSplitBackground(&kClosePanelAnchor, &g_feTextBoxSize,&kClosePanelSize, m_18);
    g_widgetMgr.m_table.FitToText();
}

// The online player's navigation flags (g_onlinePlayers[g_onlineActivePlayer], stride 0x188):
// only the ones the persona list reads.
struct COnlineNavView
{
    char  m_pad00[0x28];
    short m_up;                         // +0x28
    char  m_pad2a[0x34 - 0x2a];
    short m_down;                       // +0x34
    char  m_pad36[0x40 - 0x36];
    short m_accept;                     // +0x40
    char  m_pad42[0x58 - 0x42];
    short m_back;                       // +0x58
    char  m_pad5a[0x88 - 0x5a];
    short m_home;                       // +0x88
};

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
static __forceinline void AddItemInline(CB3OnlinePlayersMenuPage *s, int value, bool enabled, int textId)
{
    CMenuItem *item = &s->m_items[s->m_numItems];
    item->text = g_textBank->strings[textId];
    item->disabled = enabled;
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
    if (!g_widgetMgr.m_vSelect.Raw<CFeSpriteSetup *>(0x60))
        g_widgetMgr.m_vSelect.Raw<CFeSpriteSetup *>(0x60) = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(g_widgetMgr.m_vSelect.Raw<int>(0xa8), layer);
    return g_widgetMgr.m_vSelect.Raw<CFeSpriteSetup *>(0x60);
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
        if (g_widgetMgr.m_tableSelect.Raw<void *>(0x14)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.Raw<void *>(0x14));
            g_widgetMgr.m_tableSelect.Raw<void *>(0x14) = 0;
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
        AddItemInline(this, 1, false, 0x25);
    }
    if (g_buddyClient.m_connected && pending)
        AddItemWhenOffline(this, 2, g_buddyClient.m_connected, 0x1c);   // connected, so never greyed out
    AddItemInline(this, 3, false, 0x4f);
    if (!flagged && g_buddyClient.m_connected)
        AddItemInline(this, 4, false, 0x1f);
    AddItemInline(this, 5, false, 0x42b);
    CFeListPos *list = &m_menuList;
    list->count = m_numItems;
    list->pos = 0;
    g_widgetMgr.m_vSelect.Setup(krActionsXInPixels, krRoomActionMenuMiddleY, krMenuTextHeight, krMenuRowHeight, &m_menuList, m_items, true,
                              krMenuTotalWidth, false);
    MenuBackPanel(g_widgetMgr.m_vSelect.m_layer)->SetupPanelEx(&kPanelAnchor, &g_playerMenuPanelPivot, &kPanelSize, 0x1f, 0);
}

// FUNCTION: 0x000ac170 ?UpdatePlayerList@CB3OnlinePlayersMenuPage@@
// State 0: the list of players. Up/down move the cursor, accept copies the player's name and builds the menu,
// back/home leave the screen.
void CB3OnlinePlayersMenuPage::UpdatePlayerList()
{
    COnlineNavView *nav = (COnlineNavView *)&g_onlinePlayers[g_onlineActivePlayer];
    CB3TableSelectComponent &bar = g_widgetMgr.m_tableSelect;
    if (!bar.m_active) {
        bar.m_active = true;
        bar.m_0B = false;
        bar.Raw<CFeListPos *>(0x0C) = &m_nameList;
        bar.Raw<int>(0x18) = -1;
        bar.Raw<int>(0x1C) = 1;
        bar.Raw<void *>(0x10) = g_widgetMgr.m_table.m_text;
    }
    bool kicked = g_buddyClient.m_kicked;
    g_buddyClient.m_kicked = false;
    if (kicked)
        LayoutTable();
    if (nav->m_up && m_nameList.pos) {
        m_nameList.pos--;
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_gameBank, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
    }
    if (nav->m_down && m_nameList.pos + 1 < m_nameList.count) {
        m_nameList.pos++;
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_gameBank, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
    } else if (nav->m_accept) {
        PlayFeStartSound();
        strncpy(m_name, (const char *)&g_netSession + 0x9970 + (unsigned char)m_nameList.pos * 16, 0x10);
        BuildMenu();
    }
    if (nav->m_back)
        OnlineScreenBack(3);
    else if (nav->m_home) {
        g_feFade.m_result = 0x24;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000ac440 ?UpdatePlayerMenu@CB3OnlinePlayersMenuPage@@
// State 1: the persona's menu. Up/down move the cursor; accept runs the entry's action (block /
// text / report prompts, or leaves with a result code); back returns to the persona list.
void CB3OnlinePlayersMenuPage::UpdatePlayerMenu()
{
    COnlineNavView *nav = (COnlineNavView *)&g_onlinePlayers[g_onlineActivePlayer];
    if (!m_name[0]) {
        CloseWidgets();
        return;
    }
    if (nav->m_up && m_menuList.pos) {
        m_menuList.pos--;
        return;
    }
    if (nav->m_down && m_menuList.pos + 1 < m_menuList.count) {
        m_menuList.pos++;
        return;
    }
    if (nav->m_accept && !m_items[m_menuList.pos].disabled) {
        g_sfx.PlaySelect();
        switch (m_values[m_menuList.pos]) {
        case 0:
            m_state = STATE_ADDING_FRIEND;
            if (g_buddyClient.AskFriend(m_name, (BuddyDoneT)FriendAddedCallback, this) == 0)
                FeSetPrompt(0, g_textBank->strings[0x51], 0xF, false);
            else
                FeSetPrompt(2, g_textBank->strings[0x53], 0, false);
            return;
        case 1:
            m_state = STATE_REVOKE_QUESTION;
            FeSetPrompt(7, g_textBank->strings[0x43], 5, false);
            return;
        case 2:
            m_state = STATE_TYPING_MAIL;
            g_widgetMgr.m_onScreenKeyboard.Show(true, 1);
            g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(0x27E);
            return;
        case 3:
            g_feFade.m_result = 0x2C;
            break;
        case 4:
            m_state = STATE_BLOCK_QUESTION;
            FeSetPrompt(7, g_textBank->strings[0x47], 5, false);
            return;
        case 5:
            g_feFade.m_result = 0x2A;
            break;
        default:
            return;
        }
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    } else if (nav->m_back) {
        CloseWidgets();
    } else if (nav->m_home) {
        g_feFade.m_result = 0x24;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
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
// State 7, the prompt about a player we asked to be a friend: yes sends answer 2 (probably takes the request back),
// back/other keys return to the menu. The repeated prompts must stay written out.
void CB3OnlinePlayersMenuPage::PollFriendRequestPrompt()
{
    int result = g_widgetMgr.m_messageBox.Poll(0, true);
    if (result == 4) {
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        int error = 1;
        bool blocked = false;
        if (entry) {
            blocked = BuddyRosterIsAsked(entry) == 1;
            if (blocked) {
                g_buddyClient.m_blockDone = (BuddyDoneT)FriendRevokedCallback;
                g_buddyClient.m_blockUser = this;
                error = BuddyTranslateError(
                    BuddyApiAnswerFriend(g_buddyClient.m_ref, m_name, 2, BuddyBlockCallback, &g_buddyClient));
                if (error == 0 && blocked) {
                    g_widgetMgr.m_messageBox.DoRelease();
                    const unsigned short *const *strings = g_textBank->strings;
                    const unsigned short *text = strings[0x44];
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
                const unsigned short *text = strings[0x46];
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
        const unsigned short *text = strings[0x46];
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
        FeSetPrompt(2, g_textBank->strings[0x45], 0, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[0x46], 0, false);
    }
}

// FUNCTION: 0x000ac9a0 ?PollMutePrompt@CB3OnlinePlayersMenuPage@@
// State 5, "mute this player?": yes sends the request (its callback shows the result), back/other keys return to the
// menu.
void CB3OnlinePlayersMenuPage::PollMutePrompt()
{
    int result = g_widgetMgr.m_messageBox.Poll(0, !OnlineIsController());
    if (result == 4) {
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        g_buddyClient.m_muteDone = (BuddyDoneT)LobbyPromptCb0;
        g_buddyClient.m_muteUser = this;
        int error = BuddyTranslateError(
            BuddyApiMute(g_buddyClient.m_ref, m_name, BuddyMuteCallback, &g_buddyClient));
        if (error == 0) {
            BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
            if (entry)
                BuddyRosterSetMark(entry, error);
            g_widgetMgr.m_messageBox.DoRelease();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[0x48];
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
            const unsigned short *text = strings[0x4A];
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

// The cell callbacks DrawFeCellFitB (0x001C3750) and FeDrawCellText (0x001C4750): cg1/fenode.h.
extern "C" int BuddyRosterHasMessage(BuddyRosterT *entry);     // 0x211460 (its name is a guess)
struct CFont;
#define g_friendNames IN_OBJECT(g_netSession, 0x9970, char (*)[])  // 0x0057C2F0 the friends' names, 16 bytes each (g_buddyClient+0x124)

// One axis entry of the table (a row or a column): the two extents and a flag (0xC bytes).
struct SOnlineAxis3AC0F0
{
    float a, b;
    bool  flag;
};
// One cell: the two draw callbacks and their context (0xC bytes; a row is four of them).
struct SOnlineCell3AC0F0
{
    void (*draw)();
    void (*drawText)();
    void *data;
};
// The table's records, laid over the screen (CB3OnlinePlayersMenuPage keeps them as padding in m_18).
struct SOnlineCellRow3AC0F0             // a row of the grid: four cells (0x30 bytes)
{
    SOnlineCell3AC0F0 m_col[4];
    SOnlineCell3AC0F0 &operator[](int i) { return m_col[i]; }
};
struct SOnlineTextRec3AC0F0             // 0x50 bytes: the label's sprite record
{
    char        m_00[0x20];
    CVec4       colour;                 // +0x20
    CVec2       pivot;                  // +0x30
    char        m_38[8];
    float       height;                 // +0x40
    CFont      *font;                   // +0x44
    const UTF16 *text;                  // +0x48
    int         m_style;                   // +0x4C
};
struct SOnlineIconRec3AC0F0             // 0x40 bytes: an icon's sprite record
{
    CVec4       colour;                 // +0x00
    CVec2       size;                   // +0x10
    CVec2       pivot;                  // +0x18
    CFeUVRect   uv;                     // +0x20
    int         texture;                // +0x30
    char        m_34[0xC];
};
struct SOnlineTable3AC0F0               // the screen up to +0xD48 (16-aligned for the CVec4 colours)
{
    char        m_00[0x18];
    CVec2       m_extent;               // +0x18
    int         m_rowCount;             // +0x20
    int         m_colCount;             // +0x24
    SOnlineAxis3AC0F0 *m_rowAxis;       // +0x28
    SOnlineAxis3AC0F0 *m_colAxis;       // +0x2C
    SOnlineCell3AC0F0 *m_cellTable;     // +0x30
    UTF16      *m_textBuffer;           // +0x34 (the 0xD44 buffer)
    SOnlineAxis3AC0F0 m_rows[11];       // +0x38
    SOnlineAxis3AC0F0 m_cols[4];        // +0xBC
    SOnlineCellRow3AC0F0 m_cells[11];   // +0xEC
    SOnlineTextRec3AC0F0 m_labelA[10];  // +0x300 the persona names
    SOnlineTextRec3AC0F0 m_title;       // +0x620
    SOnlineTextRec3AC0F0 m_labelB[10];  // +0x670 the second column of text
    SOnlineTextRec3AC0F0 m_caption;     // +0x990
    SOnlineIconRec3AC0F0 m_icons[10];   // +0x9E0
    SOnlineIconRec3AC0F0 m_arrow;       // +0xC60
    char        m_ca0[0xCF4 - 0xCA0];
    UTF16      *m_names[10];            // +0xCF4
    UTF16      *m_extra[10];            // +0xD1C
    UTF16      *m_workText;                  // +0xD44
};
typedef char CheckOffset_SOnlineTable3AC0F0_cells[offsetof(SOnlineTable3AC0F0, m_cells) == 0xEC ? 1 : -1];
typedef char CheckOffset_SOnlineTable3AC0F0_labelA[offsetof(SOnlineTable3AC0F0, m_labelA) == 0x300 ? 1 : -1];
typedef char CheckOffset_SOnlineTable3AC0F0_names[offsetof(SOnlineTable3AC0F0, m_names) == 0xCF4 ? 1 : -1];
typedef char CheckOffset_SOnlineTable3AC0F0_d44[offsetof(SOnlineTable3AC0F0, m_workText) == 0xD44 ? 1 : -1];
// Whether the named player was asked to be a friend. Returns 0, or 5 when the library does not know the player (as
// CBuddyClient::IsMuted, 0x1BDD50).
static __forceinline int FriendIsBlocked3AC0F0(const char *name, bool *out)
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
// Lays the 11 x 4 table out: the row and column extents, the title and caption labels, ten rows of
// two labels and an icon, the arrow icon, and the 11 x 4 grid of cell callbacks (row 0 is the header;
// rows 1.. show the player's icons when the friends library knows the name).
// ONLY-MATCHING: the order of the statements and the form of the tests must stay.
void CB3OnlinePlayersMenuPage::LayoutTable()
{
    SOnlineTable3AC0F0 *t = (SOnlineTable3AC0F0 *)this;
    t->m_rowAxis = t->m_rows;
    t->m_colAxis = t->m_cols;
    t->m_cellTable = &t->m_cells[0][0];
    t->m_textBuffer = t->m_workText;
    t->m_rowCount = 11;
    t->m_colCount = 4;
    t->m_extent = CVec2(-1.0f, -1.0f);
    t->m_cols[0].b = krTableTextHeight;
    t->m_cols[0].a = 7.0f;
    t->m_cols[0].flag = false;
    t->m_cols[1].b = krArrowIconWidth;
    t->m_cols[1].a = 10.0f;
    t->m_cols[1].flag = false;
    t->m_cols[2].flag = false;
    t->m_cols[2].a = 10.0f;
    t->m_cols[2].b = 464.0f;
    t->m_cols[3].a = 0.0f;
    t->m_cols[3].b = 0.0f;
    t->m_cols[3].flag = false;
    t->m_rows[0].b = krTableTextHeight;
    t->m_rows[0].a = 0.0f;
    t->m_rows[0].flag = false;
    // must be written out, no loop or setter
    t->m_rows[1].a = 1.0f;
    t->m_rows[1].b = krTableTextHeight;
    t->m_rows[1].flag = false;
    t->m_rows[2].a = 1.0f;
    t->m_rows[2].b = krTableTextHeight;
    t->m_rows[2].flag = false;
    t->m_rows[3].a = 1.0f;
    t->m_rows[3].b = krTableTextHeight;
    t->m_rows[3].flag = false;
    t->m_rows[4].a = 1.0f;
    t->m_rows[4].b = krTableTextHeight;
    t->m_rows[4].flag = false;
    t->m_rows[5].a = 1.0f;
    t->m_rows[5].b = krTableTextHeight;
    t->m_rows[5].flag = false;
    t->m_rows[6].a = 1.0f;
    t->m_rows[6].b = krTableTextHeight;
    t->m_rows[6].flag = false;
    t->m_rows[7].a = 1.0f;
    t->m_rows[7].b = krTableTextHeight;
    t->m_rows[7].flag = false;
    t->m_rows[8].a = 1.0f;
    t->m_rows[8].b = krTableTextHeight;
    t->m_rows[8].flag = false;
    t->m_rows[9].a = 1.0f;
    t->m_rows[9].b = krTableTextHeight;
    t->m_rows[9].flag = false;
    t->m_rows[10].a = 1.0f;
    t->m_rows[10].b = krTableTextHeight;
    t->m_rows[10].flag = false;

    // The title and the caption.
    t->m_title.colour = g_feFade.colour;
    t->m_title.pivot = CVec2(0.0f, 0.0f);
    t->m_title.height = krTableTextHeight;
    t->m_title.font = g_graphicsManager.m_fontSmall;
    t->m_title.m_style = 0;
    t->m_title.text = g_textBank->strings[0x394];
    t->m_title.pivot = CVec2(0.0f, 0.0f);
    t->m_caption.colour = g_feFade.colour;
    t->m_caption.height = krTableTextHeight;
    t->m_caption.pivot = CVec2(0.0f, 0.0f);
    t->m_caption.font = g_graphicsManager.m_fontSmall;
    t->m_caption.m_style = 0;
    t->m_caption.text = g_textBank->strings[0x2FBC / 4];
    t->m_caption.pivot = CVec2(1.0f, 0.0f);

    // Ten rows: two labels and an icon each.
    for (int i = 0; i < 10; i++) {
        t->m_labelA[i].colour = g_feFade.colour;
        t->m_labelA[i].height = krTableTextHeight;
        t->m_labelA[i].font = g_graphicsManager.m_fontSmall;
        t->m_labelA[i].m_style = 0;
        t->m_labelA[i].text = t->m_names[i];
        t->m_labelA[i].pivot = CVec2(0.0f, 0.0f);
        t->m_labelB[i].colour = g_feFade.colour;
        t->m_labelB[i].height = krTableTextHeight;
        t->m_labelB[i].font = g_graphicsManager.m_fontSmall;
        t->m_labelB[i].m_style = 0;
        t->m_labelB[i].text = t->m_extra[i];
        t->m_labelB[i].pivot = CVec2(1.0f, 0.0f);
        t->m_icons[i].size = CVec2(20.0f, 22.0f);
        t->m_icons[i].colour = g_feFade.colour;
        t->m_icons[i].texture = g_sentFriendRequestTexture;
        t->m_icons[i].uv.uv0 = g_iconRects[0].uv0;
        t->m_icons[i].uv.uv1 = g_iconRects[0].uv1;
        t->m_icons[i].pivot = CVec2(0.5f, 0.5f);
    }
    // The arrow icon: white, with its pivot on the left edge.
    t->m_arrow.size = CVec2(krArrowIconWidth, krArrowIconHeight);
    {
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = 1.0f;
        t->m_arrow.colour = white;
    }
    t->m_arrow.texture = (int)g_lobbyIconsTexture;
    t->m_arrow.uv.uv0 = g_iconRects[4].uv0;
    t->m_arrow.uv.uv1 = g_iconRects[4].uv1;
    t->m_arrow.pivot = CVec2(0.0f, 0.5f);

    // The grid of cell callbacks.
    for (int row = 0; row < 11; row++) {
        for (int col = 0; col < 4; col++) {
            if (row == 0 && col == 2) {
                t->m_cells[row].m_col[col].draw = (void (*)())DrawFeCellFitB;
                t->m_cells[row].m_col[col].drawText = (void (*)())FeDrawCellText;
                t->m_cells[row].m_col[col].data = &t->m_title;
            } else if (row == 0 && col == 0) {
                t->m_cells[row].m_col[col].draw = 0;
                t->m_cells[row].m_col[col].drawText = 0;
            } else if (row == 0 && col == 1) {
                t->m_cells[row].m_col[col].draw = 0;
                t->m_cells[row].m_col[col].drawText = 0;
            } else if (row == 0 && col == 3) {
                t->m_cells[row].m_col[col].draw = 0;
                t->m_cells[row].m_col[col].drawText = 0;
                t->m_cells[row].m_col[col].data = &t->m_caption;
            } else if (col == 0) {
                bool blocked = false;
                if (g_buddyClient.m_connected && row - 1 < g_numFriends)
                    FriendIsBlocked3AC0F0(g_friendNames + (unsigned char)(row - 1) * 16, &blocked);
                if (!blocked) {
                    t->m_cells[row].m_col[col].draw = 0;
                    t->m_cells[row].m_col[col].drawText = 0;
                } else {
                    t->m_cells[row].m_col[col].draw = (void (*)())DrawFeIcon;
                    t->m_cells[row].m_col[col].drawText = (void (*)())FeDrawIconTextAt;
                }
                t->m_cells[row].m_col[col].data = &t->m_icons[row - 1];
            } else if (col == 1) {
                int message = 0;
                if (g_buddyClient.m_connected && row - 1 < g_numFriends) {
                    BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, g_friendNames + (unsigned char)(row - 1) * 16);
                    if (entry)
                        message = BuddyRosterHasMessage(entry);
                }
                if (message == 0) {
                    t->m_cells[row].m_col[col].draw = 0;
                    t->m_cells[row].m_col[col].drawText = 0;
                } else {
                    t->m_cells[row].m_col[col].draw = (void (*)())DrawFeIcon;
                    t->m_cells[row].m_col[col].drawText = (void (*)())FeDrawIconTextAt;
                }
                t->m_cells[row].m_col[col].data = &t->m_arrow;
            } else if (col == 2) {
                t->m_cells[row].m_col[col].draw = (void (*)())DrawFeCellFitB;
                t->m_cells[row].m_col[col].drawText = (void (*)())FeDrawCellText;
                t->m_cells[row].m_col[col].data = &t->m_labelA[row - 1];
            } else if (col == 3) {
                t->m_cells[row].m_col[col].draw = 0;
                t->m_cells[row].m_col[col].drawText = 0;
                t->m_cells[row].m_col[col].data = &t->m_labelB[row - 1];
            }
        }
    }
}

// FUNCTION: 0x000add60 ?OnKeyboardDone@CB3OnlinePlayersMenuPage@@
// State 3 resume with the entered text: sends it to the buddy being looked at and waits on the
// result prompt (state 4); an empty text rebuilds the menu.
void CB3OnlinePlayersMenuPage::OnKeyboardDone()
{
    if (m_state == STATE_TYPING_MAIL) {
        g_widgetMgr.m_onScreenKeyboard.Show(false, 1);
        const UTF16 *name = g_widgetMgr.m_onScreenKeyboard.Raw<const UTF16 *>(0x30D4);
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
                FeSetPrompt(0, g_textBank->strings[0x2C], 0xF, false);
            } else {
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(2, g_textBank->strings[0xBA], 0, false);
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
        FeSetPrompt(2, g_textBank->strings[0x52], 0, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[0x53], 0, false);
    }
}

// FUNCTION: 0x000adf90 ?AddItem@CB3OnlinePlayersMenuPage@@
// Appends an entry to the menu.
void CB3OnlinePlayersMenuPage::AddItem(int value, bool enabled, int textId)
{
    CMenuItem *item = &m_items[m_numItems];
    item->text = g_textBank->strings[textId];
    item->disabled = enabled;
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

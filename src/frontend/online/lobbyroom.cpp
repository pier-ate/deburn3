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
#include "frontend/screenmgr.h"          // g_feFade
#include "frontend/feicons.h"            // CFeSpriteDef::SetupAnchoredRect
#include "net/fesprites.h"               // CFeSpriteSetup::SetupPanelEx
#include "frontend/scrollbar.h"
#include "frontend/online/messagereply.h"            // OnlineShowPrompt
#include "frontend/online/boardinput.h"              // g_feFade.m_strings.m_next
#include "frontend/online/lobbypage.h"               // OnPlayerName
#include "frontend/online/onlinefe.h"                // g_buddyClient, g_onlineLocales
#include "frontend/chatdisplay.h"
#include "cg1/wstring.h"
#include "cg1/buddyclient.h"
#include "net/netsession_min.h"
#include "core/textbank.h"
#include "game/raceobj.h"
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


// Sets the lobby's name callback. ONLY-MATCHING: must be a helper of its own, or OnPlayerName 0x9F790 changes.
static __forceinline void SetNameCallback(void *screen)
{
    g_netSession.m_lobby.m_chatCb[0] = (int)OnPlayerName;
    g_netSession.m_lobby.m_chatCb[1] = (int)screen;
}
#include "core/vec2init.h"

// FUNCTION: 0x000a6ee0 ?Open@CB3OnlineOpenLobbyPage@@QAE_NXZ
// Becomes the current screen: reserves the row texts, shows the lobby's name and the page widgets,
// resets the menu and (unless the buddy client is in state 6) logs the player in to the buddy service
// under the lobby name.
bool CB3OnlineOpenLobbyPage::Open()
{
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    unsigned short **row = m_rows;
    int n = 9;
    do {
        unsigned short *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        *row = text;
        row++;
        n--;
    } while (n != 0);
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    m_rowText = text;
    text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    m_titleText = text;
    Utf8ToUnicode(g_netSession.m_lobby.m_room + 0x1C, m_titleText, 0x20);
    g_widgetMgr.m_heading.SetText(14, m_titleText);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x145, 3);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_chatDisplay.Prepare(1);
    SetNameCallback(this);
    g_widgetMgr.m_onScreenKeyboard.Func_CD7F0();
    ResetMenu();
    LayoutPlayerTable();

    const unsigned short *format = g_textBank->strings[0xBF1];
    struct { unsigned short text[30]; const unsigned short *override; } lobbyName;
    lobbyName.override = 0;
    Utf8ToUnicode(g_netSession.m_lobby.m_room + 0x1C, lobbyName.text, 30);
    const unsigned short *name = lobbyName.override;
    if (name == 0)
        name = lobbyName.text;
    unsigned short wide[100];
    WStrFormat(wide, format, name, 0, 0, 0);
    char user[104];
    char password[104];
    UnicodeToUtf8(wide, user, 100);
    UnicodeToUtf8(g_textBank->strings[0xBF3], password, 100);
    const char *locale = g_onlineLocales[g_language];
    strncpy(g_buddyClient.m_user, user, 100);
    strncpy(g_buddyClient.m_password, password, 100);
    strncpy(g_buddyClient.m_locale, locale, 3);
    if (g_buddyClient.m_state != BUDDYSTATE_6) {
        g_buddyClient.m_state = BUDDYSTATE_ONLINE;
        BuddyApiLogin(g_buddyClient.m_ref, g_buddyClient.m_password, g_buddyClient.m_locale);
        BuddyApiPresence(g_buddyClient.m_ref, 1, g_buddyClient.m_presence, &g_buddyClient, 0);
    }
    return true;
}

// FUNCTION: 0x000a7130 ?Update@CB3OnlineOpenLobbyPage@@
// The per-frame update: dispatches on the menu state once the screen is fully faded in.
void CB3OnlineOpenLobbyPage::Update()
{
    if (g_feFade.m_phase != 5)
        return;
    switch ((unsigned char)m_state) {
    case STATE_MENU:
    case STATE_WAITING:
        UpdateMenu();
        return;
    case STATE_1:
        UpdateChat();
        return;
    case STATE_PLAYERLIST:
        UpdateViewPlayers();
        return;
    case STATE_3:
        UpdatePlayerSelected();
        return;
    case STATE_4:
        PollLeavePrompt();
        return;
    case STATE_5:
        UpdateSendingMail();
        return;
    case STATE_6:
        PollMailSentPrompt();
        return;
    case STATE_7:
        PollMutePrompt();
        return;
    case STATE_LEAVEPROMPT:
        PollLobbyRequest();
        break;
    }
}

// FUNCTION: 0x000a71e0 ?UpdateMenu@CB3OnlineOpenLobbyPage@@
// States 0 and 9: the main menu. Accept runs the selected entry, back leaves the lobby.
// Cases 0 and 1 must each carry the whole tail.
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
        case 0:
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            PlayFeStartSound();
            return;
        case 1:
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            PlayFeStartSound();
            return;
        case 2:
            CloseMenuWidget();
            OpenChatKeyboard();
            g_sfx.PlaySelect();
            return;
        case 3:
            CloseMenuWidget();
            ShowPlayerList();
            g_sfx.PlaySelect();
            return;
        }
    } else if (g_game.input.MenuBack(0)) {
        m_state = STATE_LEAVEPROMPT;
        FeSetPrompt(0, g_textBank->strings[0xC3E], 0xf, false);
        g_netSession.m_lobby.MoveToLobby();
    } else if (g_game.input.MenuUp(0) && m_list.pos != 0) {
        m_list.pos--;
    } else if (g_game.input.MenuDown(0) && m_list.Next()) {
    } else if (g_game.input.MenuPressed10(0)) {
        g_feFade.m_result = 0x24;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000a7410 ?UpdateChat@CB3OnlineOpenLobbyPage@@QAEXXZ
// State 1, typing a chat line: moves over the on-screen keyboard and presses its keys; back (any pad's sixth repeat)
// restores the saved state, MenuPressed10 leaves the screen.
void CB3OnlineOpenLobbyPage::UpdateChat()
{
    CONV_STACK_THIS();
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_onScreenKeyboard;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[6].pressed) {
            RestoreState();
            return;
        }
    }
    if (g_game.input.MenuLeft(0)) {
        w.SelectNextLeft();
    playBack:
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
        return;
    }
    if (g_game.input.MenuRight(0)) {
        w.SelectNextRight();
        goto playBack;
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
        w.PressKey(w.m_page);
        g_sfx.PlayKbSelect();
        return;
    }
    if (g_game.input.MenuPressed12(0)) {
        w.SelectShift();
        g_sfx.PlayKbSelect();
        return;
    }
    if (g_game.input.MenuPressed13(0)) {
        w.SelectCapsLock();
        g_sfx.PlayKbSelect();
        return;
    }
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        bool pressed = false;
        if (p)
            pressed = p->menu.rep[14].pressed != 0;
        if (pressed) {
            w.SelectSymbols();
            g_sfx.PlayKbSelect();
            return;
        }
    }
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        bool pressed = false;
        if (p)
            pressed = p->menu.rep[15].pressed != 0;
        if (pressed) {
            g_sfx.PlayKbSelect();
            w.SelectAccents();
            return;
        }
    }
    if (g_game.input.MenuPressed10(0)) {
        bool started = g_sfx.m_started;
        float timer = g_feFadeDuration;
        g_feFade.m_result = 0x24;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = timer;
        g_feFade.m_phase = 3;
        if (!started) {                     // PlayFeStartSound
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
    }
}
bool OnlineMenuNameCallback(const char *name, int a1, int a2, int a3, int a4, int a5, int a6, int a7, CB3OnlineOpenLobbyPage *menu);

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

// UpdateViewPlayers must play its sound through this helper: called directly, functions further down (FindSound 0x1C9E50) take
// their parameters in other registers.
static __forceinline void LobbyBackSound(bool loud)
{
    g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, loud, 0.0f);
}

// FUNCTION: 0x000a76d0 ?UpdateViewPlayers@CB3OnlineOpenLobbyPage@@QAEXXZ
// State 2 (the list of players): refreshes the nine rows from the lobby list, then handles the pads: up/down
// move the cursor (scrolling at the ends), accept asks for the picked name, back returns to the menu.
void CB3OnlineOpenLobbyPage::UpdateViewPlayers()
{
    CPad *pads[kNumPads];
    LobbyListUpdate(g_netSession.m_lobby.m_playerList);
    int total = LobbyListCount(g_netSession.m_lobby.m_playerList);
    if (m_scroll >= total)
        m_scroll = total - 1;
    m_numListed = 0;
    m_ownRow = -1;
    g_netSession.m_lobby.ForAllPlayersInLobby(m_scroll, m_scroll + 8, (LobbyPlayerListCb)OnlineMenuRowCallback, this);
    for (int i = m_numListed; i < 9; i++)
        *m_rows[i] = 0;
    int shown = total - m_scroll;
    if (shown >= 9)
        shown = 9;
    unsigned short cur = ListSetCountInline(&m_gameList, shown);
    CFeListPos *view = (CFeListPos *)&m_viewPos;     // m_viewPos/m_26 = the scrolled view (pos, count)
    unsigned short top = (unsigned short)(m_gameList.pos + m_scroll);
    view->count = (unsigned short)total;
    view->pos = top;
    CB3PromptsComponent *pr = &g_widgetMgr.m_prompts;
    // ONLY-MATCHING: all arms are equal, the tests mean nothing.
    unsigned __int64 flags = cur > (unsigned short)shown
        ? (cur ? pr->Raw<unsigned __int64>(0x10) | 4 : pr->Raw<unsigned __int64>(0x10) | 4)
        : (cur ? pr->Raw<unsigned __int64>(0x10) | 4 : pr->Raw<unsigned __int64>(0x10) | 4);
    Style(m_gameList.pos) = g_feFade.colour;
    if (pr->m_active) {
        CFeWidget *w = pr;
        w->Release();
    }
    pr->Prepare(flags, 3);
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[kMenuUp].pressed) {
            if (m_gameList.pos) {
                m_gameList.pos--;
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
            if (ListNextInline(&m_gameList))
                return;
            if (m_gameList.pos < total - m_scroll - 1) {
                m_scroll++;
                return;
            }
            goto done;
        }
    }
    if (g_game.input.MenuAccept(0)) {
        m_name[0] = 0;
        g_netSession.m_lobby.GetPlayerInLobby(m_gameList.pos + m_scroll, (PlayerListCb)OnlineMenuNameCallback, this);
        if (m_name[0]) {
            CloseEntryWidgets();
            ShowPlayerMenu();
        }
    } else if (g_game.input.MenuBack(0)) {
        CloseEntryWidgets();
        ResetMenu();
    } else if (g_game.input.MenuPressed10(0)) {
        bool started = g_sfx.m_started;
        float timer = g_feFadeDuration;
        g_feFade.m_result = 0x24;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = timer;
        g_feFade.m_phase = 3;
        if (!started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                LobbyBackSound(true);
            else
                LobbyBackSound(false);
        }
        return;
    }
done:
    Style(m_gameList.pos) = g_feFade.m_selected;
}

// FUNCTION: 0x000a7a00 ?UpdatePlayerSelected@CB3OnlineOpenLobbyPage@@QAEXXZ
// State 3 (the menu of the picked player): greys the accept hint for a disabled item, and on accept runs it (ask as a
// friend, write a message, mute, ...; the player's own row has another first item); back returns to the list of players.
void CB3OnlineOpenLobbyPage::UpdatePlayerSelected()
{
    unsigned __int64 hintFlags = g_widgetMgr.m_prompts.Raw<unsigned __int64>(0x10);
    if (m_items[m_list.pos].enabled)
        hintFlags &= ~4ULL;
    else
        hintFlags |= 4;
    g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(hintFlags, 3);
    if (g_game.input.MenuAccept(0) && !m_items[m_list.pos].enabled) {
        switch (m_list.pos) {
        case 0:
            if (m_ownRow == m_gameList.pos) {
                g_feFade.m_result = 0x2C;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                PlayFeStartSound();
                return;
            }
            m_state = STATE_4;
            if (g_buddyClient.AskFriend(m_name, (BuddyDoneT)OnlinePromptCallbackA, this) == 0) {
                FeSetPrompt(0, g_textBank->strings[0x51], 0xF, false);
                g_widgetMgr.m_prompts.Release();
            } else {
                FeSetPrompt(2, g_textBank->strings[0x53], 0, false);
                g_widgetMgr.m_prompts.Release();
                g_widgetMgr.m_prompts.Prepare(4, 3);
            }
            return;
        case 1:
            m_state = STATE_5;
            g_widgetMgr.m_onScreenKeyboard.Show(true, 0);
            g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(0x27E);
            g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(0x105, 0xF);
            return;
        case 2:
            g_feFade.m_result = 0x2C;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            return;
        case 3:
            m_state = STATE_7;
            FeSetPrompt(7, g_textBank->strings[0x47], 5, false);
            g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(0x104, 0xC);
            return;
        case 4:
            g_feFade.m_result = 0x2A;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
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
    } else if (g_game.input.MenuPressed10(0)) {
        g_feFade.m_result = 0x24;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000a7d50 ?OnKeyboardDone@CB3OnlineOpenLobbyPage@@
// The text entry was confirmed. State 1: the typed line goes out as a lobby chat message (an empty
// line restores the previous state). State 5: it is sent as a buddy message to the picked name and
// the result prompt is shown; an empty line returns to the menu.
void CB3OnlineOpenLobbyPage::OnKeyboardDone()
{
    char chat[0x80];
    char text[200];
    if (m_state == STATE_1) {
        const UTF16 *name = g_widgetMgr.m_onScreenKeyboard.Raw<const UTF16 *>(0x30D4);
        if (WStrLen(name) > 0) {
            UnicodeToUtf8(name, chat, 0x80);
            g_netSession.m_lobby.SendChat(chat);
        } else {
            RestoreState();
        }
    } else if (m_state == STATE_5) {
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        const UTF16 *name = g_widgetMgr.m_onScreenKeyboard.Raw<const UTF16 *>(0x30D4);
        if (WStrLen(name) > 0) {
            UnicodeToUtf8(name, text, 200);
            m_state = STATE_6;
            g_buddyClient.m_110Done = OnlineShowPrompt;
            g_buddyClient.m_110User = this;
            int error = BuddyTranslateError(BuddyApiSendText(g_buddyClient.m_ref, m_name, text,
                                                             BuddyErrorCallback, &g_buddyClient));
            if (error == 0) {
                g_widgetMgr.m_buddyDisplay.GetSelectedName(text);
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(0, g_textBank->strings[0x2C], 0xF, false);
            } else {
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(2, g_textBank->strings[0xBA], 0, false);
            }
        } else {
            ResetMenu();
        }
    }
}

// FUNCTION: 0x000a7f50 ?RestoreState@CB3OnlineOpenLobbyPage@@
// Leaves a pop-up state (1 or 5) for the state saved in m_returnState and sets that state up again.
void CB3OnlineOpenLobbyPage::RestoreState()
{
    if (m_state == STATE_1 || m_state == STATE_5) {
        m_state = m_returnState;
        ::CloseChatKeyboard();
        if (m_state == STATE_MENU)
            ResetMenu();
        else if (m_state == STATE_PLAYERLIST)
            ShowPlayerList();
        else if (m_state == STATE_3)
            ShowPlayerMenu();
    }
}

// FUNCTION: 0x000a7fa0 ?LeaveState@CB3OnlineOpenLobbyPage@@
// Closes what the current state shows and opens the chat keyboard (OpenChatKeyboard).
void CB3OnlineOpenLobbyPage::LeaveState()
{
    char s = m_state;
    if (s == STATE_1)
        return;
    if (s != STATE_MENU) {
        if (s == STATE_PLAYERLIST) {
            CloseEntryWidgets();
            OpenChatKeyboard();
            return;
        }
        if (s != STATE_3)
            goto done;
    }
    CloseMenuWidget();
done:
    OpenChatKeyboard();
}

static __forceinline void SetMenuItem(CMenuItem *item, const unsigned short *text, bool enabled)
{
    item->text = text;
    item->enabled = enabled;
    item->highlight = false;
}

// FUNCTION: 0x000a7ff0 ?ResetMenu@CB3OnlineOpenLobbyPage@@
// Back to the four-entry main menu; leaves any lobby game still open.
void CB3OnlineOpenLobbyPage::ResetMenu()
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    m_state = STATE_MENU;
    SetMenuItem(&m_items[0], g_textBank->strings[0x417], false);
    SetMenuItem(&m_items[1], g_textBank->strings[0x416], false);
    SetMenuItem(&m_items[2], g_textBank->strings[0x399], false);
    SetMenuItem(&m_items[3], g_textBank->strings[0x418], false);
    CFeListPos *menuList = &m_list;
    menuList->pos = 0;
    menuList->count = 4;
    CloseMenuWidget();
    g_widgetMgr.m_vSelect.Setup(krMenuIndent, 240.0f, krMenuGapX, krMenuGapY, menuList, m_items, false, krItemExtentX, false);
    g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(0x145, 3);
    if (g_inLobbyGame) {
        m_state = STATE_WAITING;
        g_netSession.ClearAllPlayers();
        g_netSession.m_lobby.LeaveGame();
    }
}

extern const CVec2 kHelpBoxPosition;  // 0x00406C60 where the chat box stands while the keyboard is open
extern const CVec2 kHelpBoxPivot;  // 0x00406C68
extern const CVec2 kHelpBoxSize;  // 0x00406C70
extern const CVec2 kHelpTextSize;  // 0x00406C78

// FUNCTION: 0x000a80f0 ?OpenChatKeyboard@CB3OnlineOpenLobbyPage@@QAEXXZ
// Enters state 1, typing a chat line (the old state is kept in m_returnState): closes the menu, opens the keyboard and moves
// the chat box to its place above it. CloseChatKeyboard undoes this.
void CB3OnlineOpenLobbyPage::OpenChatKeyboard()
{
    m_returnState = m_state;
    m_state = STATE_1;
    CloseMenuWidget();
    g_widgetMgr.m_onScreenKeyboard.Show(true, 0);
    g_widgetMgr.m_onScreenKeyboard.m_allowedTextId = 0x27E;
    g_widgetMgr.m_onScreenKeyboard.SetupKeys(g_widgetMgr.m_onScreenKeyboard.m_capsLock ^ g_widgetMgr.m_onScreenKeyboard.m_shift,    // m_capsLock must stand first
                                    g_widgetMgr.m_onScreenKeyboard.m_symbols, g_widgetMgr.m_onScreenKeyboard.m_accents);
    g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(0x40000144, 0xF);
    CB3ChatDisplayComponent &w = g_widgetMgr.m_chatDisplay;
    w.Raw<CVec2>(0x840) = kHelpBoxPosition;
    w.Raw<CVec2>(0x848) = kHelpBoxPivot;
    w.Raw<CVec2>(0x850) = kHelpBoxSize;
    w.Raw<CVec2>(0x858) = kHelpTextSize;
    w.Raw<CVec2>(0x10) = kHelpTextSize;
    w.Raw<float>(0xA8) = 16.0f;
    {
        CVec2 anchor(w.Raw<float>(0x840), w.Raw<float>(0x844) - 1.0f);
        w.m_tableSprite->SetupAnchoredRect(&w.Raw<CVec2>(0x10), &anchor, &g_feFade.m_black, &w.Raw<CVec2>(0x848), &w.Raw<CVec2>(0x858));
    }
    CVec2 off = w.Raw<CVec2>(0x840) - w.Raw<CVec2>(0x850) * w.Raw<CVec2>(0x848);
    off.y += 2.0f;
    w.m_root->pos = off;
    w.m_root->size = CVec2(w.Raw<float>(0x850), w.Raw<float>(0x854));
    ((CFeSpriteSetup *)w.m_panel)->SetupPanelEx(&w.Raw<CVec2>(0x840), &w.Raw<CVec2>(0x848),
                                              &w.Raw<CVec2>(0x850), 0x1D, 0);
    w.CheckTextLengths(9);
}

// FUNCTION: 0x000a8330 ?ShowPlayerList@CB3OnlineOpenLobbyPage@@QAEXXZ
// Opens the list of players (state 2): a framed table with a background panel, the scroll bar and
// the button hints, and sets the nine row styles to the normal colour. The layout is at 0x405870..0x405880.
void CB3OnlineOpenLobbyPage::ShowPlayerList()
{
    CVec2 zero(0.0f, 0.0f);
    m_state = STATE_PLAYERLIST;
    m_scroll = 0;
    CB3TableComponent &box = g_widgetMgr.m_table;
    int root = g_feFade.m_texDict.m_textureId;
    box.m_active = true;
    box.m_0B = false;
    box.m_flags = 1;
    box.Raw<int>(0x1C) = 0;
    CFeSpriteDef *text = g_feFade.m_texDict.Alloc(root, box.m_layer + 1);
    box.m_text = text;
    text->SetupAnchoredRect(m_pad58, &kListAnchor, &g_feFade.m_black, &zero, &kListSize);
    if (box.m_flags & 1) {
        CFeSpriteSetup *back = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, box.m_layer);
        box.m_panel = (int)back;
        if (box.m_flags & 2)
            back->SetupPanelEx(&kListAnchor, &zero, &((CFeSpriteDef *)box.m_text)->size, 0x1F, 0);
        else
            back->SetupPanelEx(&kListAnchor, &zero, &kListSize, 0x1F, 0);
    }
    m_gameList.pos = 0;
    CFeListPos *gameList = &m_gameList;
    gameList->count = 9;
    CB3TableSelectComponent &bar = g_widgetMgr.m_tableSelect;
    bar.Raw<CFeListPos *>(0x0C) = gameList;
    bar.m_active = true;
    bar.m_0B = false;
    bar.Raw<int>(0x18) = -1;
    bar.Raw<int>(0x1C) = 0;
    bar.Raw<void *>(0x10) = box.m_text;
    CFeListPos *scrollList = (CFeListPos *)&m_viewPos;
    scrollList->pos = 0;
    scrollList->count = 9;
    g_widgetMgr.m_scrollBar.Init(&kScrollBarAnchorValue, &kListPivot, scrollList, krScrollBoxHeight);
    g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(0x145, 3);
    CVec4 *style = &Style(0);
    int n = 9;
    do {
        *style = *(CVec4 *)&g_feFade;
        style = (CVec4 *)((char *)style + 0x50);
    } while (--n);
}

// FUNCTION: 0x000a84a0 ?ShowPlayerMenu@CB3OnlineOpenLobbyPage@@QAEXXZ
// State 3: builds the menu for the picked player. The buddy list tells which of the five rows are greyed out
// (`pending` = is a friend, `online` = is muted, `invited` = asked us, `blocked` = was asked by us).
void CB3OnlineOpenLobbyPage::ShowPlayerMenu()
{
    CONV_ALIGN_NEED();
    BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    bool pending;
    if (!entry)
        pending = false;
    else
        pending = BuddyRosterIsFriend(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    bool online;
    if (!entry)
        online = false;
    else
        online = BuddyRosterIsMuted(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    bool invited;
    if (!entry)
        invited = false;
    else
        invited = BuddyRosterAskedUs(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    bool blocked;
    if (!entry)
        blocked = false;
    else
        blocked = BuddyRosterIsAsked(entry) == 1;
    bool plain = !pending && !invited && !blocked;
    CFeListPos *menuList;
    if (m_ownRow == m_gameList.pos) {
        menuList = &m_list;
        SetMenuItem(&m_items[0], g_textBank->strings[0x4f], false);
        menuList->count = 1;
    } else {
        SetMenuItem(&m_items[0], g_textBank->strings[0x4e], !(plain && g_buddyClient.m_connected));
        SetMenuItem(&m_items[1], g_textBank->strings[0x1c], !(pending && g_buddyClient.m_connected));
        SetMenuItem(&m_items[2], g_textBank->strings[0x4f], false);
        SetMenuItem(&m_items[3], g_textBank->strings[0x1f], online || !g_buddyClient.m_connected);
        SetMenuItem(&m_items[4], g_textBank->strings[0x42b], false);
        menuList = &m_list;
        menuList->count = 5;
    }
    menuList->pos = 0;
    CloseMenuWidget();
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, menuList, m_items, false, krItemExtentX, false);
    m_state = STATE_3;
    g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(0x145, 3);
}

// The menu's row table: 9 cell styles of 0x50 bytes from +0x160 (colour at +0x20), a table of 9
// {fit, text, style} callbacks at +0xF0 and two column tables ({a, b, flag}) at +0x78 and +0xE4.
struct CFeStyledCell;
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const struct CFeIconXform *xf, CFeStyledCell *cell);  // 0x001C3750 (sprites.cpp)
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                                                                      // 0x001C4750
struct SMenuCol { float a, b; bool flag; };                 // 0xC
struct SMenuCellFns { void *fit; void *text; void *style; };   // 0xC
struct SMenuStyle                                           // 0x50
{
    char            m_00[0x20];
    CVec4           colour;                                 // +0x20
    CVec2           pos;                                    // +0x30
    char            m_38[8];
    float           size;                                   // +0x40
    CFont          *font;                                   // +0x44
    unsigned short *text;                                   // +0x48
    int             style;
};

// FUNCTION: 0x000a86d0 ?LayoutPlayerTable@CB3OnlineOpenLobbyPage@@QAEXXZ
// Sets up the table of the player list: every row gets the normal colour, the small font and its text slot; the
// rows are 26 high, the one column is 216 wide.
// Every table must be addressed from `this`, no pointer locals.
void CB3OnlineOpenLobbyPage::LayoutPlayerTable()
{
    RawAt<SMenuCol *>(this, 0x68) = &RawAt<SMenuCol>(this, 0x78);
    RawAt<int>(this, 0x60) = 9;
    RawAt<SMenuCol *>(this, 0x6C) = &RawAt<SMenuCol>(this, 0xE4);
    RawAt<unsigned short *>(this, 0x74) = m_rowText;
    RawAt<CVec2>(this, 0x58) = CVec2(-1.0f, -1.0f);
    RawAt<int>(this, 0x64) = 1;
    RawAt<SMenuCellFns *>(this, 0x70) = &RawAt<SMenuCellFns>(this, 0xF0);
    RawAt<SMenuCol>(this, 0xE4).a = krListIndent;
    RawAt<SMenuCol>(this, 0xE4).b = 216.0f;
    RawAt<SMenuCol>(this, 0xE4).flag = false;
    RawAt<SMenuCol>(this, 0x78).a = krListIndent;
    RawAt<SMenuCol>(this, 0x78).b = 26.0f;
    RawAt<SMenuCol>(this, 0x78).flag = false;
    int i;
    for (i = 1; i < 9; i++) {
        (&RawAt<SMenuCol>(this, 0x78))[i].a = 0.0f;
        (&RawAt<SMenuCol>(this, 0x78))[i].b = 26.0f;
        (&RawAt<SMenuCol>(this, 0x78))[i].flag = false;
    }
    for (i = 0; i < 9; i++) {
        (&RawAt<SMenuStyle>(this, 0x160))[i].colour = g_feFade.colour;
        (&RawAt<SMenuStyle>(this, 0x160))[i].size = 26.0f;
        (&RawAt<SMenuStyle>(this, 0x160))[i].font = g_graphicsManager.m_fontSmall;
        (&RawAt<SMenuStyle>(this, 0x160))[i].style = 0;
        (&RawAt<SMenuStyle>(this, 0x160))[i].text = m_rows[i];
        (&RawAt<SMenuStyle>(this, 0x160))[i].pos = CVec2(0.0f, 0.5f);
        (&RawAt<SMenuCellFns>(this, 0xF0))[i].fit = (void *)DrawFeCellFitB;
        (&RawAt<SMenuCellFns>(this, 0xF0))[i].text = (void *)(void (*)(CVec2 *, int, CFeStyledCell *))FeDrawCellText;
        (&RawAt<SMenuCellFns>(this, 0xF0))[i].style = &(&RawAt<SMenuStyle>(this, 0x160))[i];
    }
}

// FUNCTION: 0x000a8b80 ?CloseMenuWidget@@YAXXZ
// Closes the menu widget (g_widgetMgr+0xAC4) if it is open. Inlined in most callers; this is the
// out-of-line copy (a tail jump to the widget's Release).
inline void CloseMenuWidget()
{
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.Release();
}

// Where the chat box stands without the keyboard (0x406C80, 0x406C88, 0x4A3270).
extern const CVec2 kPromptBoxPosition;
extern const CVec2 kPromptBoxSize;
extern const CVec2 kPromptBoxPivot;

// FUNCTION: 0x000a8ba0
// Closes the keyboard and puts the chat box back in its normal place, with its frame (called from RestoreState).
void CloseChatKeyboard()
{
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
    CB3ChatDisplayComponent &w = g_widgetMgr.m_chatDisplay;
    w.Raw<CVec2>(0x840) = kPromptBoxPosition;
    w.Raw<CVec2>(0x848) = kPromptBoxPivot;
    w.Raw<CVec2>(0x858) = w.Raw<CVec2>(0x850) = kPromptBoxSize;
    w.Raw<CVec2>(0x10) = kPromptBoxSize;
    w.Raw<float>(0xA8) = 9.0f;
    {
        CVec2 anchor(w.Raw<float>(0x840), w.Raw<float>(0x844) - 1.0f);
        w.m_tableSprite->SetupAnchoredRect(&w.Raw<CVec2>(0x10), &anchor, &g_feFade.m_black, &w.Raw<CVec2>(0x848), &w.Raw<CVec2>(0x858));
    }
    CVec2 spritePos = w.Raw<CVec2>(0x840) - w.Raw<CVec2>(0x850) * w.Raw<CVec2>(0x848);
    spritePos.y += 2.0f;
    CFeSpriteDef *root = w.m_root;
    root->pos = spritePos;
    w.m_root->size = CVec2(w.Raw<float>(0x850), w.Raw<float>(0x854));
    ((CFeSpriteSetup *)w.m_panel)->SetupPanelEx(&w.Raw<CVec2>(0x840), &w.Raw<CVec2>(0x848), &w.Raw<CVec2>(0x850), 0x1E, 0);
    w.CheckTextLengths(9);
}

// FUNCTION: 0x000a8d70 ?CloseEntryWidgets@@YAXXZ
void CloseEntryWidgets()
{
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.Release();
    if (g_widgetMgr.m_tableSelect.m_active) {
        g_widgetMgr.m_tableSelect.m_active = false;
        if (g_widgetMgr.m_tableSelect.Raw<void *>(0x14)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.Raw<void *>(0x14));
            g_widgetMgr.m_tableSelect.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Release();
}

// FUNCTION: 0x000a8dd0 ?OnlineMenuRowCallback@@
bool OnlineMenuRowCallback(const char *name, int a1, bool first, int a3, int a4, int a5, int a6,
                           int a7, CB3OnlineOpenLobbyPage *menu)
{
    Utf8ToUnicode(name, menu->m_rows[menu->m_numListed], 0x20);
    if (first)
        menu->m_ownRow = menu->m_numListed;
    menu->Style(menu->m_numListed) = g_feFade.colour;
    menu->m_numListed++;
    return true;
}

// FUNCTION: 0x000a8e40
// Enumeration callback (0x1BB4B0, user = the menu): keeps the name of the entry.
bool OnlineMenuNameCallback(const char *name, int a1, int a2, int a3, int a4, int a5, int a6,
                            int a7, CB3OnlineOpenLobbyPage *menu)
{
    strncpy(menu->m_name, name, sizeof(menu->m_name));
    return true;
}

// FUNCTION: 0x000a8e60 ?PollLeavePrompt@CB3OnlineOpenLobbyPage@@
void CB3OnlineOpenLobbyPage::PollLeavePrompt()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == 0) {
        g_widgetMgr.m_messageBox.DoRelease();
        CloseMenuWidget();
        ResetMenu();
    }
}

// FUNCTION: 0x000a8ea0 ?PollLobbyRequest@CB3OnlineOpenLobbyPage@@
// State 8 (waiting for the lobby while leaving): any answer backs out of the screen.
// The equal ends must be written in each case.
void CB3OnlineOpenLobbyPage::PollLobbyRequest()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (lobby->GetLobbyStatus()) {
    case LOBBYREQ_DONE:
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        if (g_sfx.m_backStarted)
            return;
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        return;
    case LOBBYREQ_FAILED:
        lobby->m_failed = false;
        lobby->m_busy = false;
        lobby->m_aborted = true;
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        if (g_sfx.m_backStarted)
            return;
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        return;
    default:
        return;
    }
}
void OnlinePromptCallbackB(char flag, void *user);

// FUNCTION: 0x000a8f80 ?PollMutePrompt@CB3OnlineOpenLobbyPage@@QAEXXZ
// State 7: the "mute this player?" prompt. Accept (4) sends the request for the picked name
// and shows the matching result prompt; 5 goes back to state 3; 0 (cancel) leaves for the main menu.
void CB3OnlineOpenLobbyPage::PollMutePrompt()
{
    int answer = g_widgetMgr.m_messageBox.Poll(0, true);
    if (answer == 4) {
        g_buddyClient.m_F0Done = (BuddyDoneT)OnlinePromptCallbackB;
        g_buddyClient.m_F0User = this;
        int error = BuddyTranslateError(
            BuddyApiMute(g_buddyClient.m_ref, m_name, BuddyF0Callback, &g_buddyClient));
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
            g_widgetMgr.m_prompts.Release();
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
            g_widgetMgr.m_prompts.Release();
            g_widgetMgr.m_prompts.Prepare(4, 3);
        }
    } else if (answer == 5) {
        g_widgetMgr.m_messageBox.DoRelease();
        m_state = STATE_3;
    } else if (answer == 0) {
        g_widgetMgr.m_messageBox.DoRelease();
        CloseMenuWidget();
        ResetMenu();
    }
}

// FUNCTION: 0x000a9120 ?UpdateSendingMail@CB3OnlineOpenLobbyPage@@QAEXXZ
// State 5, typing a message to the picked player: moves over the on-screen keyboard and presses its keys;
// back (any pad's sixth repeat) returns to the player's menu.
void CB3OnlineOpenLobbyPage::UpdateSendingMail()
{
    CONV_STACK_THIS();
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_onScreenKeyboard;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[6].pressed) {
            g_sfx.Play(g_sfx.m_channelB, 0x87F985B778000000ui64, 0.3f, 1.0f, false, 0.0f);
            w.Show(false, 0);
            CloseMenuWidget();
            ShowPlayerMenu();
            return;
        }
    }
    if (g_game.input.MenuLeft(0)) {
        w.SelectNextLeft();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuRight(0)) {
        w.SelectNextRight();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuUp(0)) {
        w.SelectNextUp();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuDown(0)) {
        w.SelectNextDown();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuAccept(0)) {
        w.PressKey(w.m_page);
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressed12(0)) {
        w.SelectShift();
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressed13(0)) {
        w.SelectCapsLock();
        g_sfx.PlayKbSelect();
    } else {
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[14].pressed != 0;
            if (pressed) {
                w.SelectSymbols();
                g_sfx.PlayKbSelect();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[15].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.SelectAccents();
                return;
            }
        }
    }
}

// FUNCTION: 0x000a93b0 ?PollMailSentPrompt@CB3OnlineOpenLobbyPage@@
void CB3OnlineOpenLobbyPage::PollMailSentPrompt()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == 0) {
        g_widgetMgr.m_messageBox.DoRelease();
        ShowPlayerMenu();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000a9420 ?OnlinePromptCallbackA@@YAXDPAX@Z
void OnlinePromptCallbackA(char flag, void *user)
{
    if (flag) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[0x52], 0, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[0x53], 0, false);
    }
    g_widgetMgr.m_prompts.Prepare(4, 3);
}

// FUNCTION: 0x000a94c0 ?OnlinePromptCallbackB@@YAXDPAX@Z
void OnlinePromptCallbackB(char flag, void *user)
{
    if (flag) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[0x49], 0, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[0x4a], 0, false);
    }
    g_widgetMgr.m_prompts.Prepare(4, 3);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
// ==== end of data ====

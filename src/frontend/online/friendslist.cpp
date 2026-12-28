// The online friends list (CB3OnlineBuddiesMenuPage): the list itself, the menu of what can be done with one friend, the keyboard for
// messages and for adding a friend by name, and the prompts of each request. The states are listed at m_state in the header.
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
#include "net/netsession_min.h"
#include "core/conv.h"
#include "frontend/screenmgr.h"
#include "frontend/online/boardinput.h"                // g_feFade.m_strings.m_next
#include "cg1/lobbyclient.h"
#include "cg1/buddyclient.h"
#include "gamemodes/modetext.h"         // FormatWithText, CUtf8Text (0x932B0)

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const CVec2 kScrollBarAnchor(600.0f, 112.0f);                           // 0x00404DF0
const CVec2 kScrollBarPivot(0.5f, 0.0f);                                // 0x00404DF8
const float krBrowseScrollSpanY = krTilePixels * 17.0f;                 // 0x0056E4C0 272

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants249(float r) { return r * krPopupWidth; }
// The roster view of g_buddyClient (cg1/peerjoin.h's CBuddyList, which cannot be included next to buddyclient.h).
class CBuddyList
{
public:
    int GetPresence(const char *name, const char **presence);   // 0x1BE940 (this=ECX, name=EAX)
    int IsJoinable(const char *name, bool *joinable);           // 0x1BE970
};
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
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    unsigned short *heap = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x300 / 2;
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = CFeFade::PHASE_FADE_IN;
    m_messageBuffer = heap;
    m_textBase = 0x454;
    void *buf = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x8A8 / 2;
    m_buf158 = buf;
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_FRIENDS]);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(g_buddyClient.m_state == BUDDYSTATE_6 ? 0x600000105ULL : 0x500000105ULL, 3);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_buddyDisplay.Prepare((int)m_buf158);
    CFeListPos *view = &m_view;
    view->pos = 0;
    view->count = 1;
    g_widgetMgr.m_scrollBar.Init(&kScrollBarAnchor, &kScrollBarPivot, view, krBrowseScrollSpanY);
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    m_state = 2;
    g_widgetMgr.m_buddyDisplay.m_inputEnabled = true;
    if (g_widgetMgr.m_buddyDisplay.m_cursorBar == 0)
        g_widgetMgr.m_buddyDisplay.m_cursorBar = g_feFade.m_texDict.Alloc((int)g_widgetMgr.m_buddyDisplay.m_root, g_widgetMgr.m_buddyDisplay.m_layer + 1);
    g_widgetMgr.m_buddyDisplay.PlaceCursorBar();
    m_nameFound = false;
    m_answer = false;
    m_answered = false;
    m_nameAnswered = false;
    if (!g_buddyClient.m_connected) {
        m_state = 0;
        const unsigned short *text = g_textBank->strings[TEXT_SIGNING_IN];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[3].first <= 9)
            button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[3].first]];
        if (g_promptButtons[3].second <= 9)
            button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[3].second]];
        g_widgetMgr.m_messageBox.SetPromptTexts(3, text, button1, button2, 1, false);
        char host[0x100];
        int port;
        g_netSession.m_lobby.GetBuddyServer(host, sizeof(host), &port);
        g_buddyClient.Connect(g_netSession.m_lobby.m_sessionKey, "", (int)host, port);
        g_widgetMgr.m_buddyDisplay.m_inputEnabled = false;
        if (g_widgetMgr.m_buddyDisplay.m_cursorBar) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_buddyDisplay.m_layer + 1, g_widgetMgr.m_buddyDisplay.m_cursorBar);
            g_widgetMgr.m_buddyDisplay.m_cursorBar = 0;
        }
    }
    return true;
}

int LobbyErrorTextId(int code);                 // 0x000FECE0 (code=EAX; sessionslots.cpp)

// Leaves the screen with the back sound (phase 4).
static __forceinline void LeaveWithBackCue()
{
    g_feFade.m_result = 3;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = CFeFade::PHASE_BACK;
    PlayFeBackSound();
}

// State 0x13. The original had this second function equal to PollJoinMessage: the linker folded both into 0x93890.
void CB3OnlineBuddiesMenuPage::PollFriendRequestMessage()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == 0) {
        g_widgetMgr.m_messageBox.DoRelease();
        EnterBrowse();
    }
}

// FUNCTION: 0x000923f0 ?Update@CB3OnlineBuddiesMenuPage@@
// The screen's per-frame update: leaves when the lobby's game starts, reconnects to the buddy server, takes the size of
// the list, then polls the input of the current state.
// Cases 0 and 1 must end with `break`, not `return`.
void CB3OnlineBuddiesMenuPage::Update()
{
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;
    if (g_inLobbyGame && (g_netSession.m_lobby.m_game->m_sysFlags & 0x80000)) {
        LeaveWithBackCue();
        return;
    }
    int state = m_state;
    if (state != 0 && state != 1 && !g_buddyClient.m_connected) {
        m_state = 0;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        const unsigned short *text = g_textBank->strings[TEXT_SIGNING_IN];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[3].first <= 9)
            button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[3].first]];
        if (g_promptButtons[3].second <= 9)
            button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[3].second]];
        g_widgetMgr.m_messageBox.SetPromptTexts(3, text, button1, button2, 1, false);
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
    case 0:     // "SIGNING IN" with a CANCEL, until the friends server answers
        if (g_buddyClient.m_connected) {
            g_widgetMgr.m_messageBox.DoRelease();
            EnterBrowse();
            return;
        }
        if (!g_buddyClient.m_busy) {
            m_state = 1;
            g_widgetMgr.m_messageBox.DoRelease();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[LobbyErrorTextId(g_buddyClient.m_error)];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[2].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
            if (g_promptButtons[2].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(2, text, button1, button2, 0, false);
            return;
        }
        if (g_widgetMgr.m_messageBox.Poll(0, true) != 1)
            return;
        LeaveWithBackCue();
        break;
    case 1:     // the error message of a failed sign-in
        if (g_widgetMgr.m_messageBox.Poll(0, true) != 0)
            return;
        LeaveWithBackCue();
        break;
    case 5:     // JOIN: leave as soon as the lobby has nothing else to do
        {
            CLobbyClient *lobby = &g_netSession.m_lobby;    // must be called through a pointer (a virtual call)
            int status = lobby->GetLobbyStatus();
            if (status <= 0 || status > 2)
                return;
            g_feFade.m_result = 0x20;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
            PlayFeStartSound();
        }
        return;
    case 6:     // the keyboard for the password of the friend's game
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
            g_widgetMgr.m_onScreenKeyboard.PressKey(g_widgetMgr.m_onScreenKeyboard.m_page);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedLeftTrigger(0)) {
            g_widgetMgr.m_onScreenKeyboard.SelectShift();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedRightTrigger(0)) {
            g_widgetMgr.m_onScreenKeyboard.SelectCapsLock();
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
                    pressed = p->menu.rep[14].pressed != 0;
                if (pressed) {
                    g_widgetMgr.m_onScreenKeyboard.SelectSymbols();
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
                    pressed = p->menu.rep[15].pressed != 0;
                if (pressed) {
                    g_sfx.PlayKbSelect();
                    g_widgetMgr.m_onScreenKeyboard.SelectAccents();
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
    case 2:
        PollRosterList();
        return;
    case 3:
        PollBrowseInput();
        return;
    case 4:
        PollJoinMessage();
        return;
    case 7:
        PollMessageKeyboard();
        return;
    case 8:
        PollMailSent();
        return;
    case 9:
    case 10:
        PollFriendSearch();
        return;
    case 11:
        PollRemovePrompt();
        return;
    case 19:
        PollFriendRequestMessage();
        return;
    case 12:
        PollMutePrompt();
        return;
    case 13:
        PollUnmutePrompt();
        return;
    case 14:
        PollRevokePrompt();
        return;
    case 15:
        PollAcceptPrompt();
        return;
    case 16:
        PollRejectPrompt();
        return;
    case 17:
        PollBlockPrompt();
        return;
    case 18:    // "You have invited your Friend to join you", or that it failed
        if (g_widgetMgr.m_messageBox.Poll(0, true))
            return;
        g_widgetMgr.m_messageBox.DoRelease();
        g_sfx.PlaySelect();
        EnterBrowse();
        return;
    case 20:
        PollInsertDisc();
        return;
    }
}

// FUNCTION: 0x00092b30 ?OnKeyboardDone@CB3OnlineBuddiesMenuPage@@
// The keyboard was confirmed. State 9: looks the typed name up, to add it as a friend; 7: sends the text as a message;
// 6: takes it as the password of the game to join.
// The `return` of state 9 and the `break` of state 7 must stay, and so must the equal stores of both arms of the name test.
void CB3OnlineBuddiesMenuPage::OnKeyboardDone()
{
    switch (m_state) {
    case 9: {
        const UTF16 *name = g_widgetMgr.m_onScreenKeyboard.m_text;
        if (WStrLen(name) > 0) {
            char *buddy = m_friendName;
            UnicodeToUtf8(name, buddy, 0x10);
            if (_stricmp(buddy, g_netSession.m_lobby.m_loginName) == 0) {
                m_state = 10;
                g_widgetMgr.m_buddyDisplay.m_inputEnabled = false;
                if (g_widgetMgr.m_buddyDisplay.m_cursorBar) {
                    g_feFade.m_texDict.Free(g_widgetMgr.m_buddyDisplay.m_layer + 1, g_widgetMgr.m_buddyDisplay.m_cursorBar);
                    g_widgetMgr.m_buddyDisplay.m_cursorBar = 0;
                }
                g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(2, g_textBank->strings[TEXT_LOOKING_FOR_YOURSELF], 0, false);
            } else {
                m_state = 10;
                g_widgetMgr.m_buddyDisplay.m_inputEnabled = false;
                if (g_widgetMgr.m_buddyDisplay.m_cursorBar) {
                    g_feFade.m_texDict.Free(g_widgetMgr.m_buddyDisplay.m_layer + 1, g_widgetMgr.m_buddyDisplay.m_cursorBar);
                    g_widgetMgr.m_buddyDisplay.m_cursorBar = 0;
                }
                g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
                m_nameFound = false;
                m_nameAnswered = false;
                if (g_buddyClient.FindUser(buddy, (BuddyDoneT)LobbyAddDone, this) == 0) {
                    if (g_widgetMgr.m_messageBox.m_active)
                        g_widgetMgr.m_messageBox.DoRelease();
                    FeSetPrompt(0, g_textBank->strings[TEXT_SEARCHING_FOR_FRIEND], 0xF, false);
                } else
                    EnterBrowse();
            }
        } else
            OnKeyboardCancel();
        return;
    }
    case 7: {
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        if (WStrLen(g_widgetMgr.m_onScreenKeyboard.m_text) > 0) {
            char text[200];
            m_state = 8;
            UnicodeToUtf8(g_widgetMgr.m_onScreenKeyboard.m_text, text, 200);
            g_buddyClient.m_sendDone = SentMailCallback;
            g_buddyClient.m_sendUser = this;
            int error = BuddyTranslateError(
                BuddyApiSendText(g_buddyClient.m_ref, m_name, text, BuddySendCallback, &g_buddyClient));
            if (error == 0) {
                g_widgetMgr.m_buddyDisplay.GetSelectedName(text);
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(0, g_textBank->strings[TEXT_SENDING_MAIL], 0xF, false);
            } else {
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(2, g_textBank->strings[TEXT_MAIL_NOT_DELIVERED], 0, false);
            }
        } else
            OnKeyboardCancel();
        break;
    }
    case 6:
        UnicodeToUtf8(g_widgetMgr.m_onScreenKeyboard.m_text, m_joinPassword, 0xC8);
        m_state = 5;
        break;
    }
}

// FUNCTION: 0x00092e70 ?OnKeyboardCancel@CB3OnlineBuddiesMenuPage@@
// Closes the keyboard without using the text. Each case must have its own copy. State 6 (the password of a friend's game) also
// calls it for back, but has no case here: that keyboard cannot be left without a password.
void CB3OnlineBuddiesMenuPage::OnKeyboardCancel()
{
    switch (m_state) {
    case 7:
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        EnterBrowse();
        break;
    case 9:
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        EnterBrowse();
        break;
    }
}

// FUNCTION: 0x00092ea0 ?PollRosterList@CB3OnlineBuddiesMenuPage@@
// The friends list: moving in it refreshes the button help, accept opens the menu for the selected friend, back leaves,
// one more button switches between online and appearing offline, another opens the keyboard to add a friend.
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
        flags |= 4;
        if (g_widgetMgr.m_prompts.m_active) {
            CFeWidget *widget = &g_widgetMgr.m_prompts;
            widget->Release();
        }
        g_widgetMgr.m_prompts.Prepare(flags, 3);
        return;
    }
    if (g_game.input.MenuAccept(0) && BuddyApiRosterCount(g_buddyClient.m_ref) > 0) {
        g_sfx.PlaySelect();
        g_widgetMgr.m_buddyDisplay.GetSelectedName(m_name);
        m_state = 3;
        BuildFriendMenu(0);
        g_widgetMgr.m_buddyDisplay.Release();
        g_widgetMgr.m_scrollBar.Release();
        return;
    }
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = CFeFade::PHASE_BACK;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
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
                pressed = p->menu.rep[21].pressed != 0;
            if (pressed) {
                unsigned __int64 flags = g_widgetMgr.m_prompts.m_prompts;
                flags &= ~0x300000000ULL;       // bits 32/33: online / appear-offline hints
                g_sfx.PlaySelect();
                if (g_buddyClient.m_state == BUDDYSTATE_6) {
                    g_buddyClient.m_state = BUDDYSTATE_ONLINE;
                    BuddyApiPresenceDiff(g_buddyClient.m_ref, g_buddyClient.m_statusOtherGame, g_buddyClient.m_statusLanguage);
                    BuddyApiPresence(g_buddyClient.m_ref, 1, g_buddyClient.m_presence, &g_buddyClient, 0);
                    flags |= 0x100000000ULL;
                } else {
                    g_buddyClient.m_state = BUDDYSTATE_6;
                    BuddyApiPresenceDiff(g_buddyClient.m_ref, g_buddyClient.m_statusOtherGame, g_buddyClient.m_statusLanguage);
                    BuddyApiPresence(g_buddyClient.m_ref, 0, g_buddyClient.m_presence, &g_buddyClient, 0);
                    flags |= 0x200000000ULL;
                }
                if (g_widgetMgr.m_prompts.m_active) {
                    CFeWidget *widget = &g_widgetMgr.m_prompts;
                    widget->Release();
                }
                g_widgetMgr.m_prompts.Prepare(flags, 3);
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
                pressed = p->menu.rep[22].pressed != 0;
            if (pressed) {
                m_state = 9;
                g_widgetMgr.m_onScreenKeyboard.Show(true, 0);
                g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(TEXT_LETTERS_PASSWORD);
                g_widgetMgr.m_onScreenKeyboard.m_maxLength = 0x10;
                return;
            }
        }
    }
}

// FUNCTION: 0x000931b0 ?PollBrowseInput@CB3OnlineBuddiesMenuPage@@
// The menu for the selected friend: accept runs the entry, back returns to the list, up / down move.
void CB3OnlineBuddiesMenuPage::PollBrowseInput()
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
            if (g_sfx.m_enabled)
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
bool LobbyGameInfoCb(bool ok, const char *name, int unused, int sessionId, int userId, bool flagB, unsigned flags, CB3OnlineBuddiesMenuPage *screen);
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
    bool joinable;
    switch (m_values[m_pos]) {
    case 0:     // JOIN: ask the lobby where the friend is; LobbyGameInfoCb goes on
        m_state = 4;
        g_netSession.m_lobby.GetRoomUserIn(m_name, (int)LobbyGameInfoCb, (int)this);
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(0, g_textBank->strings[TEXT_JOINING_FRIEND], 0xF, false);
        return;
    case 7:     // INVITE FRIEND
        m_state = 0x12;
        if (g_buddyClient.InviteToGame(m_name, LobbyInviteDone, this) == 0) {
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(0, g_textBank->strings[TEXT_FRIEND_INVITED], 0xF, false);
            return;
        }
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_INVITE_FAILED], 0xF, false);
        return;
    case 8:     // ACCEPT GAME INVITE: join as with JOIN, or, if the friend plays another game, ask for its disc
        ((CBuddyList *)&g_buddyClient)->IsJoinable(m_name, &joinable);
        if (joinable) {
            g_buddyClient.Decline(m_name, 0, 0);
            m_state = 4;
            g_netSession.m_lobby.GetRoomUserIn(m_name, (int)LobbyGameInfoCb, (int)this);
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(0, g_textBank->strings[TEXT_JOINING_FRIEND], 0xF, false);
            return;
        } else {
            int r = g_buddyClient.Accept(m_name, 0, 0);
            if (r == 0 || r == 0x12) {
                CUtf8Text presence;
                ((CBuddyList *)&g_buddyClient)->GetPresence(m_name, &presence.text);
                FormatPresence(presence, m_messageBuffer, g_textBank->strings[TEXT_INSERT_DISC]);
                if (g_widgetMgr.m_messageBox.m_active)
                    g_widgetMgr.m_messageBox.DoRelease();
                g_widgetMgr.m_messageBox.SetPrompt(3, m_messageBuffer, 0xF, false);
                m_state = 0x14;
            }
        }
        return;
    case 9:     // DECLINE GAME INVITE
        g_buddyClient.Decline(m_name, 0, 0);
        EnterBrowse();
        return;
    case 10:    // CANCEL GAME INVITE
        g_buddyClient.CancelInvite(m_name, 0, 0);
        EnterBrowse();
        return;
    case 1:     // SEND MAIL
        m_state = 7;
        g_widgetMgr.m_onScreenKeyboard.Show(true, 0);
        g_widgetMgr.m_onScreenKeyboard.SetAllowableCharacters(TEXT_LETTERS_CHAT);
        return;
    case 2:     // READ MAIL: a screen of its own
        g_feFade.m_result = 0x25;
        goto startSound;
    case 3:     // VIEW PROFILE: the friend's statistics, also a screen of their own
        strncpy(m_friendName, m_name, 0x10);
        g_feFade.m_result = 0x2C;
    startSound:
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = CFeFade::PHASE_FORWARD;
        if (g_sfx.m_started)
            return;
        g_sfx.m_started = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        return;
    case 4:     // BLOCK MAIL. This and the next ones only ask "Are you sure ...?"; the states send the request.
        m_state = 0xC;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(7, g_textBank->strings[TEXT_ASK_BLOCK_MESSAGES], 5, false);
        return;
    case 5:     // UNBLOCK
        m_state = 0xD;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(7, g_textBank->strings[TEXT_ASK_UNBLOCK_MESSAGES], 5, false);
        return;
    case 12:    // ACCEPT FRIEND REQUEST
        m_state = 0xF;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(7, g_textBank->strings[TEXT_ASK_ACCEPT_FRIEND], 5, false);
        return;
    case 13:    // REJECT FRIEND REQUEST
        m_state = 0x10;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(7, g_textBank->strings[TEXT_ASK_REJECT_FRIEND], 5, false);
        return;
    case 14:    // BLOCK FRIEND REQUEST
        m_state = 0x11;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(7, g_textBank->strings[TEXT_ASK_BLOCK_REQUESTS], 5, false);
        return;
    case 15:    // ADD AS FRIEND
        m_removeStep = 0;
        m_state = 0x13;
        if (g_buddyClient.AskFriend(m_name, (BuddyDoneT)LobbyAskDone, this)) {
            LobbyAskDone(false, this);
            return;
        }
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(0, g_textBank->strings[TEXT_ADDING_FRIEND], 0xF, false);
        return;
    case 6:     // REMOVE a friend
    case 16:    // REMOVE any other entry of the list
        m_removeStep = 0;
        m_answer = false;
        m_state = 0xB;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(7, g_textBank->strings[TEXT_ASK_REMOVE_FRIEND], 5, false);
        return;
    case 11:    // REVOKE FRIEND REQUEST
        m_state = 0xE;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        {   // FeSetPrompt written out; button2 must be declared first
            const unsigned short *text = g_textBank->strings[TEXT_ASK_REVOKE_REQUEST];
            const unsigned short *button2 = 0;
            const unsigned short *button1 = 0;
            if (g_promptButtons[7].first <= 9)
                button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[7].first]];
            if (g_promptButtons[7].second <= 9)
                button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[7].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(7, text, button1, button2, 5, false);
        }
        return;
    }
}

// FUNCTION: 0x00093890 ?PollJoinMessage@CB3OnlineBuddiesMenuPage@@
// State 4: OK on a message about joining goes back to the list. While the friend is looked up the box has no OK.
void CB3OnlineBuddiesMenuPage::PollJoinMessage()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == 0) {
        g_widgetMgr.m_messageBox.DoRelease();
        EnterBrowse();
    }
}

// FUNCTION: 0x000938c0 ?PollMessageKeyboard@CB3OnlineBuddiesMenuPage@@
// State 7: the keyboard for a message; back closes it. Must be one if / else if chain without `return` in the arms.
void CB3OnlineBuddiesMenuPage::PollMessageKeyboard()
{
    CONV_STACK_THIS();
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_onScreenKeyboard;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    bool hit = false;
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[0].pressed) {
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
        w.PressKey(w.m_page);
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressedLeftTrigger(0)) {
        w.SelectShift();
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressedRightTrigger(0)) {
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
        if (g_game.input.MenuBack(0)) {
            OnKeyboardCancel();
            g_sfx.PlayKbDelete();
        }
    }
}

// FUNCTION: 0x00093af0 ?PollMailSent@CB3OnlineBuddiesMenuPage@@
// State 8: OK on "The mail has been sent to your friend", or on the message that it was not.
void CB3OnlineBuddiesMenuPage::PollMailSent()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == 0) {
        g_widgetMgr.m_messageBox.DoRelease();
        EnterBrowse();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x00093b60 ?PollFriendSearch@CB3OnlineBuddiesMenuPage@@
// State 0xA: once the server has looked the typed name up, it is matched (ignoring case) against the friends list and
// a prompt says whether it was found; then the menu for that player opens, or the list is shown again. State 9: the
// keyboard for the name.
void CB3OnlineBuddiesMenuPage::PollFriendSearch()
{
    CONV_STACK_THIS();
    char rosterName[0x10];
    CPad *pads[kNumPads];
    if (m_state == 0xA) {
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
                        strncpy(rosterName, name, 0x10);
                        index++;
                        if (_stricmp(rosterName, m_friendName) == 0) {
                            m_nameFound = true;
                            strcpy(m_friendName, rosterName);
                        }
                    }
                }
            }
            if (m_nameFound) {
                g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_FOUND], 0, false);
            } else {
                g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_NOT_FOUND], 0, false);
            }
        }
        if (g_widgetMgr.m_messageBox.Poll(0, true) != 0)
            return;
        if (m_nameFound) {
            m_nameFound = false;
            strcpy(m_name, &m_friendName[0]);
            m_state = 3;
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
        keyboard.PressKey(keyboard.m_page);
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressedLeftTrigger(0)) {
        keyboard.SelectShift();
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressedRightTrigger(0)) {
        keyboard.SelectCapsLock();
        g_sfx.PlayKbSelect();
    } else {
        g_game.input.GetPads(pads, 0);
        for (char padIndex = 0; padIndex < kNumPads; padIndex++) {
            CPad *pad = pads[padIndex];
            bool pressed = false;
            if (pad)
                pressed = pad->menu.rep[14].pressed != 0;
            if (pressed) {
                keyboard.SelectSymbols();
                g_sfx.PlayKbSelect();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char padIndex = 0; padIndex < kNumPads; padIndex++) {
            CPad *pad = pads[padIndex];
            bool pressed = false;
            if (pad)
                pressed = pad->menu.rep[15].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                keyboard.SelectAccents();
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
// answer starts the next one that applies, 4 shows the result.
// Original bug kept: when no request is started, case 0 tests r uninitialised.
void CB3OnlineBuddiesMenuPage::PollRemovePrompt()
{
    CONV_STACK_THIS();
    int result = g_widgetMgr.m_messageBox.Poll(0, true);
    int r;
    bool temporary;
    bool isFriend;
    switch (SubState()) {
    case 0:
        if (result == 4) {
            bool flag;
            g_sfx.PlaySelect();
            m_answer = false;
            m_answered = false;
            g_buddyClient.IsMuted(m_name, &flag);
            g_buddyClient.IsTemp(m_name, &temporary);
            g_buddyClient.IsFriend(m_name, &isFriend);
            if (flag) {
                SubState() = 1;
                r = g_buddyClient.Unmute(m_name, (BuddyDoneT)LobbyRemoveDone, this);
            } else if (temporary) {
                SubState() = 2;
                r = g_buddyClient.RemoveBuddy(m_name, (BuddyDoneT)LobbyRemoveDone, this);
            } else if (isFriend) {
                SubState() = 3;
                r = g_buddyClient.RemoveFriend(m_name, (BuddyDoneT)LobbyRemoveDone, this);
            }
            if (r == 0) {
                g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(0, g_textBank->strings[TEXT_REMOVING_FRIEND], 0xF, false);
                return;
            }
            SubState() = 4;
            g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_NOT_REMOVED], 0, false);
        } else if (result == 5) {
            g_sfx.PlayBack();
            g_widgetMgr.m_messageBox.DoRelease();
            EnterBrowse();
        }
        break;
    case 1:
        if (!m_answered)
            return;
        if (m_answer) {
            m_answered = false;
            g_buddyClient.IsTemp(m_name, &temporary);
            g_buddyClient.IsFriend(m_name, &isFriend);
            if (temporary) {
                SubState() = 2;
                r = g_buddyClient.RemoveBuddy(m_name, (BuddyDoneT)LobbyRemoveDone, this);
            } else if (isFriend) {
                SubState() = 3;
                r = g_buddyClient.RemoveFriend(m_name, (BuddyDoneT)LobbyRemoveDone, this);
            } else {
                SubState() = 4;
                g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_REMOVED], 0, false);
                return;
            }
            if (r == 0)
                return;
        }
        SubState() = 4;
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_NOT_REMOVED], 0, false);
        break;
    case 2:
        if (!m_answered)
            return;
        if (m_answer) {
            m_answered = false;
            g_buddyClient.IsFriend(m_name, &isFriend);
            if (isFriend) {
                SubState() = 3;
                r = g_buddyClient.RemoveFriend(m_name, (BuddyDoneT)LobbyRemoveDone, this);
            } else {
                SubState() = 4;
                g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_REMOVED], 0, false);
                return;
            }
            if (r == 0)
                return;
        }
        SubState() = 4;
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_NOT_REMOVED], 0, false);
        break;
    case 3:
        if (!m_answered)
            return;
        SubState() = 4;
        if (m_answer) {
            g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_REMOVED], 0, false);
        } else {
            g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_NOT_REMOVED], 0, false);
        }
        break;
    case 4:
        if (result == 0) {
            g_widgetMgr.m_messageBox.DoRelease();
            EnterBrowse();
            g_sfx.PlaySelect();
        }
        break;
    }
}

// FUNCTION: 0x000942b0 ?PollMutePrompt@CB3OnlineBuddiesMenuPage@@
// State 12, "mute this player?": yes sends the request.
void CB3OnlineBuddiesMenuPage::PollMutePrompt()
{
    int result = g_widgetMgr.m_messageBox.Poll(0, true);
    if (result == 4) {
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        bool ready;
        if (!entry)
            ready = false;
        else
            ready = BuddyRosterIsMuted(entry) == 1;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        if (!ready) {
            g_buddyClient.m_muteDone = (BuddyDoneT)LobbyMuteDone;
            g_buddyClient.m_muteUser = this;
            if (BuddyTranslateError(BuddyApiMute(g_buddyClient.m_ref, m_name, BuddyMuteCallback, &g_buddyClient)) == 0) {
                entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
                if (entry)
                    BuddyRosterFreeMsgs(entry, 0);
                g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(0, g_textBank->strings[TEXT_BLOCKING_MESSAGES], 0xF, false);
                return;
            }
            g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(2, g_textBank->strings[TEXT_MESSAGES_NOT_BLOCKED], 0, false);
            return;
        }
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_MESSAGES_NOT_BLOCKED], 0, false);
    } else {
        if (result == 5) {
            g_sfx.PlayBack();
            m_state = 3;
            g_widgetMgr.m_messageBox.DoRelease();
        } else if (result == 0) {
            g_widgetMgr.m_messageBox.DoRelease();
            EnterBrowse();
            g_sfx.PlaySelect();
        }
    }
}

// FUNCTION: 0x000944b0 ?PollUnmutePrompt@CB3OnlineBuddiesMenuPage@@
// State 13, "unmute this player?": yes sends the request.
void CB3OnlineBuddiesMenuPage::PollUnmutePrompt()
{
    int result = g_widgetMgr.m_messageBox.Poll(0, true);
    if (result == 4) {
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        bool ready;
        if (!entry)
            ready = false;
        else
            ready = BuddyRosterIsMuted(entry) == 1;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        if (ready) {
            g_buddyClient.m_unmuteDone = (BuddyDoneT)LobbyUnmuteDone;
            g_buddyClient.m_unmuteUser = (int)this;
            if (BuddyTranslateError(BuddyApiUnmute(g_buddyClient.m_ref, m_name, BuddyUnmuteCallback, &g_buddyClient)) == 0) {
                g_widgetMgr.m_messageBox.DoRelease();
                FeSetPrompt(0, g_textBank->strings[TEXT_UNBLOCKING_MESSAGES], 0xF, false);
                return;
            }
            g_widgetMgr.m_messageBox.DoRelease();   // must have its own copy
            FeSetPrompt(2, g_textBank->strings[TEXT_MESSAGES_NOT_UNBLOCKED], 0, false);
            return;
        }
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_MESSAGES_NOT_UNBLOCKED], 0, false);
    } else {
        if (result == 5) {
            g_sfx.PlayBack();
            m_state = 3;
            g_widgetMgr.m_messageBox.DoRelease();
        } else if (result == 0) {
            g_widgetMgr.m_messageBox.DoRelease();
            EnterBrowse();
            g_sfx.PlaySelect();
        }
    }
}

// FUNCTION: 0x00094690 ?PollRevokePrompt@CB3OnlineBuddiesMenuPage@@
// State 14, "revoke the friend request?": yes sends answer 2, which takes our request back.
void CB3OnlineBuddiesMenuPage::PollRevokePrompt()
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
        bool ready = false;
        if (entry) {
            ready = BuddyRosterIsAsked(entry) == 1;
            if (ready) {
                g_buddyClient.m_askDone = (BuddyDoneT)FriendRevokedCallback;
                g_buddyClient.m_askUser = this;
                error = BuddyTranslateError(
                    BuddyApiAnswerFriend(g_buddyClient.m_ref, m_name, 2, BuddyAskFriendCallback, &g_buddyClient));
                if (error == 0 && ready) {
                    g_widgetMgr.m_messageBox.DoRelease();
                    FeSetPrompt(0, g_textBank->strings[TEXT_REVOKING_REQUEST], 0xF, false);
                    return;
                }
                g_widgetMgr.m_messageBox.DoRelease();   // must have its own copy
                FeSetPrompt(2, g_textBank->strings[TEXT_REQUEST_NOT_REVOKED], 0, false);
                return;
            }
        }
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_REQUEST_NOT_REVOKED], 0, false);
    } else {
        if (result == 5) {
            g_sfx.PlayBack();
            m_state = 3;
        } else if (result == 0) {
            g_sfx.PlaySelect();
            EnterBrowse();
        } else
            return;
        g_widgetMgr.m_messageBox.DoRelease();
    }
}

// FUNCTION: 0x00094860 ?PollAcceptPrompt@CB3OnlineBuddiesMenuPage@@
// States 15-17 answer a player who asked us to be a friend: this one accepts (answer 0), the next two reject (1) and block (3).
void CB3OnlineBuddiesMenuPage::PollAcceptPrompt()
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
        bool ready = false;
        if (entry) {
            ready = BuddyRosterAskedUs(entry) == 1;
            if (ready) {
                g_buddyClient.m_askDone = (BuddyDoneT)LobbyAcceptDone;
                g_buddyClient.m_askUser = this;
                error = BuddyTranslateError(
                    BuddyApiAnswerFriend(g_buddyClient.m_ref, m_name, 0, BuddyAskFriendCallback, &g_buddyClient));
                if (error == 0 && ready) {
                    g_widgetMgr.m_messageBox.DoRelease();
                    FeSetPrompt(0, g_textBank->strings[TEXT_ACCEPTING_FRIEND], 0xF, false);
                    return;
                }
                g_widgetMgr.m_messageBox.DoRelease();   // must have its own copy
                FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_NOT_ACCEPTED], 0, false);
                return;
            }
        }
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_NOT_ACCEPTED], 0, false);
    } else {
        if (result == 5) {
            g_sfx.PlayBack();
            m_state = 3;
            g_widgetMgr.m_messageBox.DoRelease();
        } else if (result == 0) {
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
        bool ready = false;
        if (entry) {
            ready = BuddyRosterAskedUs(entry) == 1;
            if (ready) {
                g_buddyClient.m_askDone = (BuddyDoneT)LobbyRejectDone;
                g_buddyClient.m_askUser = this;
                error = BuddyTranslateError(
                    BuddyApiAnswerFriend(g_buddyClient.m_ref, m_name, 1, BuddyAskFriendCallback, &g_buddyClient));
                if (error == 0 && ready) {
                    g_widgetMgr.m_messageBox.DoRelease();
                    FeSetPrompt(0, g_textBank->strings[TEXT_REJECTING_FRIEND], 0xF, false);
                    return;
                }
                g_widgetMgr.m_messageBox.DoRelease();   // must have its own copy
                FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_NOT_REJECTED], 0, false);
                return;
            }
        }
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_NOT_REJECTED], 0, false);
    } else {
        if (result == 5) {
            g_sfx.PlayBack();
            m_state = 3;
            g_widgetMgr.m_messageBox.DoRelease();
        } else if (result == 0) {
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
        bool ready = false;
        if (entry) {
            ready = BuddyRosterAskedUs(entry) == 1;
            if (ready) {
                g_buddyClient.m_askDone = (BuddyDoneT)LobbyBlockDone;
                g_buddyClient.m_askUser = this;
                error = BuddyTranslateError(
                    BuddyApiAnswerFriend(g_buddyClient.m_ref, m_name, 3, BuddyAskFriendCallback, &g_buddyClient));
                if (error == 0 && ready) {
                    g_widgetMgr.m_messageBox.DoRelease();
                    FeSetPrompt(0, g_textBank->strings[TEXT_BLOCKING_REQUESTS], 0xF, false);
                    return;
                }
                g_widgetMgr.m_messageBox.DoRelease();   // must have its own copy
                FeSetPrompt(2, g_textBank->strings[TEXT_REQUESTS_NOT_BLOCKED], 0, false);
                return;
            }
        }
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_REQUESTS_NOT_BLOCKED], 0, false);
    } else {
        if (result == 5) {
            g_sfx.PlayBack();
            m_state = 3;
            g_widgetMgr.m_messageBox.DoRelease();
        } else if (result == 0) {
            g_widgetMgr.m_messageBox.DoRelease();
            g_sfx.PlaySelect();
            EnterBrowse();
        }
    }
}

// FUNCTION: 0x00094dd0 ?LobbyAddDone@@YAX_NPAVCB3OnlineBuddiesMenuPage@@@Z
// FindUser's done callback (state 10, OnKeyboardDone): keeps the answer for the next poll.
void LobbyAddDone(bool ok, CB3OnlineBuddiesMenuPage *screen)
{
    screen->m_nameFound = ok;
    screen->m_nameAnswered = true;
}

// FUNCTION: 0x00094df0 ?LobbyRemoveDone@@YAX_NPAVCB3OnlineBuddiesMenuPage@@@Z
void LobbyRemoveDone(bool ok, CB3OnlineBuddiesMenuPage *screen)
{
    screen->m_answer = ok;
    screen->m_answered = true;
    if (screen->m_state == 10) {
        if (ok) {
            g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_FOUND], 0, false);
        } else {
            g_widgetMgr.m_messageBox.DoRelease();
            FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_NOT_FOUND], 0, false);
        }
    }
}

// The callbacks of the requests: close the "please wait" prompt and say whether it worked.
// Each branch must make its own FeSetPrompt call.
// FUNCTION: 0x00094e90 ?LobbyMuteDone@@YAX_NPAX@Z
void LobbyMuteDone(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_MESSAGES_BLOCKED], 0, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_MESSAGES_NOT_BLOCKED], 0, false);
    }
}

// FUNCTION: 0x00094f10 ?LobbyUnmuteDone@@YAX_NPAX@Z
void LobbyUnmuteDone(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_MESSAGES_UNBLOCKED], 0, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_MESSAGES_NOT_UNBLOCKED], 0, false);
    }
}

// FUNCTION: 0x00094f90 ?LobbyAskDone@@YAX_NPAVCB3OnlineBuddiesMenuPage@@@Z
void LobbyAskDone(bool ok, CB3OnlineBuddiesMenuPage *screen)
{
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    if (ok) {
        screen->EnterBrowse();
        return;
    }
    FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_NOT_ADDED], 0, false);
}

// FUNCTION: 0x00095010 ?LobbyAcceptDone@@YAX_NPAX@Z
void LobbyAcceptDone(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_ACCEPTED], 0, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_NOT_ACCEPTED], 0, false);
    }
}

// FUNCTION: 0x00095090 ?LobbyRejectDone@@YAX_NPAX@Z
void LobbyRejectDone(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_REJECTED], 0, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_NOT_REJECTED], 0, false);
    }
}

// FUNCTION: 0x00095110 ?LobbyBlockDone@@YAX_NPAX@Z
void LobbyBlockDone(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_REQUESTS_BLOCKED], 0, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_REQUESTS_NOT_BLOCKED], 0, false);
    }
}

// FUNCTION: 0x00095190 ?LobbyGameInfoCb@@YA_N_NPBDHHH0IPAVCB3OnlineBuddiesMenuPage@@@Z
// The lobby's answer to "where is this friend playing": shows an error prompt, or keeps the host and session ids and
// joins the game, after asking for its password when it has one. ONLY-MATCHING: the gotos and the second test of `ok`.
bool LobbyGameInfoCb(bool ok, const char *name, int unused, int sessionId, int userId, bool flagB,
                     unsigned flags, CB3OnlineBuddiesMenuPage *screen)
{
    bool alt = (flags >> 4) & 1;                // the friend's game runs at 50 Hz; the two rates cannot play together
    if (!ok) {
        g_netSession.m_lobby.m_failed = false;
        g_netSession.m_lobby.m_busy = false;
        g_netSession.m_lobby.m_requestDone = true;
    }
    if (ok) {                                   // must not be an `else`
        if (userId == 0)
            goto session;
        if (alt) {
            if (g_graphicsManager.m_pal50)
                goto regionOk;
        } else if (!g_graphicsManager.m_pal50) {
            goto regionOk;
        }
        g_widgetMgr.m_messageBox.DoRelease();
        const unsigned short **strings = g_textBank->strings;
        if (alt)
            FeSetPrompt(2, strings[TEXT_HOST_RUNS_50HZ], 0, false);
        else
            FeSetPrompt(2, strings[TEXT_HOST_RUNS_60HZ], 0, false);
        return true;
    regionOk:
        if (userId > 0) {
            strncpy(screen->m_hostName, name, 0x20);
            screen->m_gameId = userId;
            screen->m_sessionId = sessionId;
            if (g_inLobbyGame) {
                if (g_netSession.m_lobby.m_gameId == userId) {
                    g_widgetMgr.m_messageBox.DoRelease();
                    screen->EnterBrowse();
                    return true;
                }
                g_netSession.ClearAllPlayers();
                g_netSession.m_lobby.LeaveCurrentGame();
            }
            if (!flagB) {
                screen->m_joinPassword[0] = 0;
                screen->m_state = 5;
                return true;
            }
            screen->m_state = 6;
            g_widgetMgr.m_messageBox.DoRelease();
            CB3OnScreenKeyboardComponent &panel = g_widgetMgr.m_onScreenKeyboard;
            panel.Show(true, 0);
            panel.m_allowedTextId = TEXT_LETTERS_MAIL;
            panel.SetupKeys(panel.m_shift ^ panel.m_capsLock, panel.m_symbols, panel.m_accents);
            panel.m_maxLength = 0x11;
            panel.SetText(g_textBank->strings[TEXT_ENTER_GAME_PASSWORD], true);
            return true;
        }
    session:
        if (sessionId > 0) {
            strncpy(screen->m_hostName, "", 0x20);
            float timer = g_feFadeDuration;
            screen->m_sessionId = sessionId;
            screen->m_joinPassword[0] = 0;
            g_feFade.m_result = 0x1F;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = timer;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
            if (!g_sfx.m_started) {
                g_sfx.m_started = true;
                if (g_sfx.m_enabled) {
                    g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, true, 0.0f);
                    return true;
                }
                g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, false, 0.0f);
            }
            return true;
        }
    }
    g_widgetMgr.m_messageBox.DoRelease();
    FeSetPrompt(2, g_textBank->strings[TEXT_JOINING_FRIEND_FAILED], 0, false);
    return true;
}

// FUNCTION: 0x00095430 ?EnterBrowse@CB3OnlineBuddiesMenuPage@@
void CB3OnlineBuddiesMenuPage::EnterBrowse()
{
    m_state = 2;
    if (!g_widgetMgr.m_buddyDisplay.m_active)
        g_widgetMgr.m_buddyDisplay.Prepare((int)m_buf158);
    g_widgetMgr.m_buddyDisplay.m_inputEnabled = true;
    if (g_widgetMgr.m_buddyDisplay.m_cursorBar == 0)
        g_widgetMgr.m_buddyDisplay.m_cursorBar = g_feFade.m_texDict.Alloc((int)g_widgetMgr.m_buddyDisplay.m_root, g_widgetMgr.m_buddyDisplay.m_layer + 1);
    g_widgetMgr.m_buddyDisplay.PlaceCursorBar();
    if (g_widgetMgr.m_scrollVSelect.m_active)
        g_widgetMgr.m_scrollVSelect.DoRelease();
    if (!g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Init(&kScrollBarAnchor, &kScrollBarPivot, &m_view, krBrowseScrollSpanY);
    unsigned __int64 flags = PromptMask(0x105, 6);
    if (g_buddyClient.m_state != BUDDYSTATE_6)
        flags = PromptMask(0x105, 5);
    CFeWidget *prompt = &g_widgetMgr.m_prompts;  // must be released through a pointer (a virtual call)
    if (g_widgetMgr.m_prompts.m_active)
        prompt->Release();
    g_widgetMgr.m_prompts.Prepare(flags, 3);
}

extern "C" int BuddyRosterIsSameProduct(BuddyRosterT *entry);   // 0x002113D0 (peerjoin.h declares it over BuddyT)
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
    bar->SetupBar(&anchor, &pivot, diff + 640.0f, a, t, &g_feFade.m_white);
}

// FUNCTION: 0x00095510 ?BuildFriendMenu@CB3OnlineBuddiesMenuPage@@QAEX_N@Z
// Builds the menu for the friend named m_name: which actions apply (messages, invite, join, mute, remove, answer a
// request, ...) become entries, then the list widget (g_widgetMgr+0xC8C) is set up over them. `arg`: the player was just
// found by name. The mix of AddEntry, AddEntryHere and StoreEntryHere and the order in the set-up must stay.
// muted = the player's mail is blocked, askedUs = the player asked us to be a friend, asked = we asked and have no answer yet,
// temporary = only in the list for now.
void CB3OnlineBuddiesMenuPage::BuildFriendMenu(bool arg)
{
    if (g_widgetMgr.m_prompts.m_active) {
        CFeWidget *prompt = &g_widgetMgr.m_prompts;
        prompt->Release();
    }
    g_widgetMgr.m_prompts.Prepare(0x105, 3);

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

    bool canA = false;      // the player has invited us to a game
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry) {
        unsigned flags = BuddyRosterGetFlags(entry);
        if ((flags & 0x400000) && !(flags & 8))
            canA = true;
    }
    bool canB = false;      // we have invited the player
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry) {
        unsigned flags = BuddyRosterGetFlags(entry);
        if ((flags & 0x20000) && !(flags & 8))
            canB = true;
    }
    bool joinable;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry)
        joinable = BuddyRosterIsSameProduct(entry) != 0;
    bool kindIs1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry == 0)
        kindIs1 = false;
    else
        kindIs1 = BuddyRosterIsNoReply(entry) == 1;

    m_numEntries = 0;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry) {
        if (BuddyRosterMsgCount(entry) > 0)
            AddEntryHere(this, 0x1D, 2);
    }
    if (kindIs1) {
        StoreEntryHere(this, TEXT_REMOVE, 0x10);
    } else {
        if (askedUs) {
            AddEntryHere(this, 0x22, 0xC);
            AddEntryHere(this, 0x23, 0xD);
            AddEntryHere(this, 0x24, 0xE);
        } else if (asked) {
            AddEntryHere(this, 0x25, 0xB);
        } else if (temporary) {
            AddEntry(0x4E, 0xF, false);
            AddEntry(0x1E, 0x10, false);
        } else if (!isFriend && arg) {
            AddEntry(0x4E, 0xF, false);
        } else {
            AddEntry(0x1E, 6, false);
            if (canA) {
                AddEntry(0x9C, 8, false);
                AddEntry(0x9D, 9, false);
            }
            if (canB) {
                AddEntry(0xA1, 10, false);
            } else if (state == 1 && g_netSession.m_lobby.GetFreeSlots() > 0) {
                AddEntry(0x91, 7, false);
            }
            AddEntry(0x1C, 1, false);
        }
        if (state == 1 && joinable)
            AddEntryHere(this, 0x1B, 0);
        AddEntryHere(this, 0x4F, 3);
        if (!muted)
            StoreEntryHere(this, TEXT_BLOCK_MAIL, 4);
        else
            StoreEntryHere(this, TEXT_UNBLOCK, 5);
    }
    int total = m_numEntries + 1;
    m_numEntries = total;
    CFeListPos *list = (CFeListPos *)&m_pos;
    list->pos = 0;
    list->count = (unsigned short)total;

    CB3ScrollVSelectComponent *w = &g_widgetMgr.m_scrollVSelect;
    if (w->m_active)
        w->DoRelease();
    int tex = g_feFade.m_texDict.m_textureId;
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
        rowSprites[i] = g_feFade.m_texDict.Alloc(tex, rowLayer);
        w->LayoutLabel(i);
    }
    w->m_upArrow = g_feFade.m_texDict.Alloc(tex, layer);
    w->m_downArrow = g_feFade.m_texDict.Alloc(tex, layer);
    CVec4 colour;
    float y = (float)(w->m_rows - 1) * krRowPitch * 0.0f + w->m_top - krVSelectScrollArrowOffset;
    colour = g_feFade.colour;
    if (w->m_list->pos == 0)
        colour = g_feFade.m_highlight;
    SetImageHere((CFeSprite *)w->m_upArrow, CVec2(w->m_arrowX, y), CVec2(0.5f, 0.5f),
                 CVec2(17.0f, 9.0f), &colour, g_feSharedIconTextures[0], &g_iconRects[13].uv0, &g_iconRects[13].uv1, 0);
    CVec4 colour2;
    colour2 = g_feFade.colour;
    // The down arrow sits below the last row: no `* 0.0f` as for the up arrow.
    float y2 = (float)(w->m_rows - 1) * krRowPitch + w->m_top;
    y2 += krVSelectScrollArrowOffset;
    if (w->m_list->pos == w->m_list->count - 1)
        colour2 = g_feFade.m_highlight;
    SetImageHere((CFeSprite *)w->m_downArrow, CVec2(w->m_arrowX, y2), CVec2(0.5f, 0.5f),
                 CVec2(17.0f, 9.0f), &colour2, g_feSharedIconTextures[0], &g_iconRects[14].uv0, &g_iconRects[14].uv1, 0);
    w->m_bar = g_feFade.m_texDict.Alloc(tex, layer);
    SlideBarHere(w, 0.0f);
}

// FUNCTION: 0x00095e60 ?LobbyInviteDone@@YAX_NPAX@Z
void LobbyInviteDone(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_FRIEND_INVITED], 0, false);
    } else {
        g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[TEXT_INVITE_FAILED], 0, false);
    }
}

// FUNCTION: 0x00095ee0 ?PollInsertDisc@CB3OnlineBuddiesMenuPage@@
// State 20: CANCEL on "Insert %1 disc".
void CB3OnlineBuddiesMenuPage::PollInsertDisc()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == 1) {
        g_widgetMgr.m_messageBox.DoRelease();
        EnterBrowse();
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====

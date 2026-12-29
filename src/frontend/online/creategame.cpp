// The online screen that makes a game (CB3OnlineGameCreateOptionsPage): its name and password, typed on the on-screen keyboard, how far
// the rank of other players may differ and the number of players (2 to 8), with a help text below.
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
#include "frontend/online/creategame.h"
#include "frontend/widgetmgr.h"
#include "frontend/textpanel.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/screenmgr.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/terms.h"
#include "frontend/online/boardinput.h"
#include "frontend/barsprites.h"
#include "core/conv.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
extern const int kRankLimitTextIds[4] = { TEXT_RANK_NO_RESTRICTION, TEXT_RANK_WITHIN_1000, TEXT_RANK_WITHIN_2000, TEXT_RANK_WITHIN_5000 };   // 0x00393524
const float krHelpTextHeight = 26.0f;

const CVec2 kHelpPosition(320.0f, 352.0f);                              // 0x00405170
const CVec2 kHelpPivot(0.5f, 0.5f);                                     // 0x00405178
const CVec2 kHelpPanelAnchor(64.0f, 304.0f);                            // 0x00405180
const CVec2 kHelpPanelSize(512.0f, 96.0f);                              // 0x00405188

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants254(float r) { return r * krPopupWidth; }

extern const float krValueColumnX[9];  // 0x00572104 where the value's text is centred, per kind of row

// One menu entry's fields; the order of the stores must stay.
static inline void SetMenuBody(COption *body, const unsigned short *label, const void *choices, unsigned char count,
                               unsigned char kind)
{
    body->label = label;
    body->choices = choices;
    body->count = count;
    body->kind = kind;
    body->disabled = false;
    body->choiceDisabled = 0;
    body->shortened = 0;
}

// An entry over a [min, max] pair of shorts: its count is the span, which must be read through the stored pointer.
static inline void SetMenuRange(COption *body, const unsigned short *label, unsigned short *range, unsigned char kind)
{
    body->label = label;
    body->choices = range;
    unsigned short *r = (unsigned short *)body->choices;
    body->count = (unsigned char)(r[1] - r[0]);
    body->kind = kind;
    body->disabled = false;
    body->choiceDisabled = 0;
    body->shortened = 0;
}

// FUNCTION: 0x00098050 ?Activate@CB3OnlineGameCreateOptionsPage@@
// Makes this the current screen: text buffers, title widgets, then the four menu entries (name,
// password, two lists) filled from the values the caller left in m_game.
bool CB3OnlineGameCreateOptionsPage::Activate()
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    // Room for the texts. The password's is taken twice, in the original too; the first one stays unused.
    {
        unsigned short *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x20;
        m_nameText = text;
    }
    {
        unsigned short *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x11;
        m_passwordText = text;
    }
    {
        unsigned short *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x20;
        m_nameItemText = text;
    }
    {
        unsigned short *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x11;
        m_passwordItemText = text;
    }
    {
        unsigned short *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x11;
        m_passwordText = text;
    }
    {
        unsigned short *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x80;
        m_helpText = text;
    }
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_CREATE_GAME]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONTINUE | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    // The present values, from the game that is being made.
    m_rankLimit = m_game.m_word1c & 0xFF;
    m_minPlayers = 2;
    m_maxPlayers = 8;
    m_state = STATE_MENU;
    m_numPlayers = m_game.m_maxPlayers;
    if (m_game.m_name == 0) {
        strncpy(m_nameUtf8, g_netSession.m_lobby.m_loginName, 0x20);
    } else {
        strncpy(m_nameUtf8, m_game.m_name, 0x20);
    }
    if (m_game.m_password) {
        strncpy(m_passwordUtf8, m_game.m_password, 0x11);
    } else {
        m_passwordUtf8[0] = 0;
    }
    Utf8ToUnicode(m_nameUtf8, m_nameText, 0x20);
    Utf8ToUnicode(m_passwordUtf8, m_passwordText, 0x11);
    CFeListPos *header = (CFeListPos *) & m_row;
    header->pos = 0;
    header->count = 4;
    SetMenuBody(&m_bodies[0], g_textBank->strings[TEXT_GAME_NAME], m_nameText, 1, OPTION_FIELD);
    m_bodies[0].shortened = m_nameItemText;
    SetMenuBody(&m_bodies[1], g_textBank->strings[TEXT_GAME_PASSWORD], m_passwordText, 1, OPTION_FIELD);
    m_bodies[1].shortened = m_passwordItemText;
    SetMenuBody(&m_bodies[2], g_textBank->strings[TEXT_RANK_LIMIT], kRankLimitTextIds, 4, OPTION_CHOICE);   // 0x393524
    SetMenuRange(&m_bodies[3], g_textBank->strings[TEXT_PLAYER_LIMIT], &m_minPlayers, OPTION_RANGE);
    g_widgetMgr.m_vOptionsSelect.OpenList(header, 240.0f, &m_bodies[0]);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[2].kind;
    if (type != OPTION_ACTION) {
        if (type != OPTION_YES_NO) {
            g_widgetMgr.m_vOptionsSelect.SetItem(2, m_rankLimit, krValueColumnX[type]);
        }
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[3].kind;
    if (type != OPTION_ACTION) {
        if (type != OPTION_YES_NO) {
            g_widgetMgr.m_vOptionsSelect.SetItem(3, m_numPlayers, krValueColumnX[type]);
        }
    }
    RefreshHelpText();
    return true;
}

// FUNCTION: 0x00098370 ?Update@CB3OnlineGameCreateOptionsPage@@
// Each state must have its own call, also where two are the same.
void CB3OnlineGameCreateOptionsPage::Update()
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        switch (m_state) {
        case STATE_MENU:
            UpdateMenu();
            break;
        case STATE_NAME_KEYBOARD:
            UpdateKeyboard();
            break;
        case STATE_PASSWORD_KEYBOARD:
            UpdateKeyboard();
            break;
        case STATE_SCROLL_RANK:
            UpdateScroll();
            break;
        case STATE_SCROLL_PLAYERS:
            UpdateScroll();
            break;
        case STATE_MESSAGE:
            PollMessage();
            break;
        }
    }
}

// Must be a helper: `bits` is read before the byte store.
static __forceinline void ClearLowByteThenOr(int *dst, int bits)
{
    *(char *)dst = 0;
    *dst |= bits;
}

// FUNCTION: 0x000983e0 ?UpdateMenu@CB3OnlineGameCreateOptionsPage@@
// State 0 of Update: accept hands the values back and leaves, back leaves, up/down move between the entries,
// left/right open the keyboard for the name or the password, or change the list entries.
// The down arm must not have a local for m_row as the up arm has.
void CB3OnlineGameCreateOptionsPage::UpdateMenu()
{
    CB3OnScreenKeyboardComponent &keyboard = g_widgetMgr.m_onScreenKeyboard;
    if (g_game.input.MenuAccept(0)) {
        m_game.m_name = m_nameUtf8;
        m_game.m_password = m_passwordUtf8;
        m_game.m_maxPlayers = m_numPlayers;
        ClearLowByteThenOr(&m_game.m_word1c, m_rankLimit);
        g_frontEndShared.m_pad = g_game.input.acceptPad;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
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
    if (g_game.input.MenuUp(0)) {
        unsigned short row = m_row;
        if (row != 0) {
            m_row = row - 1;
            return;
        }
    }
    if (g_game.input.MenuDown(0)) {
        if (m_row + 1 < m_numRows) {
            m_row++;
            return;
        }
    }
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0)) {
        switch (m_row) {
        case ROW_NAME:
            m_state = STATE_NAME_KEYBOARD;
            keyboard.Show(true, 0);
            keyboard.SetAllowableCharacters(TEXT_LETTERS_GAME_NAME);
            keyboard.m_maxLength = 0x20;
            keyboard.SetTextUtf8(m_nameUtf8, true);
            break;
        case ROW_PASSWORD:
            m_state = STATE_PASSWORD_KEYBOARD;
            keyboard.Show(true, 0);
            keyboard.SetAllowableCharacters(TEXT_LETTERS_PASSWORD);
            keyboard.m_maxLength = 0x11;
            keyboard.SetTextUtf8(m_passwordUtf8, false);
            break;
        default:
            UpdateScroll();
            break;
        }
    }
}

// FUNCTION: 0x00098680 ?UpdateKeyboard@CB3OnlineGameCreateOptionsPage@@
// The keyboard widget's navigation by the pads and the menu buttons (states 1 and 2 of Update).
// Must stay one if / else-if chain with the sound's call written in each arm.
void CB3OnlineGameCreateOptionsPage::UpdateKeyboard()
{
    CONV_STACK_THIS();
    CB3OnScreenKeyboardComponent &keyboard = g_widgetMgr.m_onScreenKeyboard;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *pad = pads[i];
        if (pad && pad->menu.rep[kMenuBack].pressed) {
            keyboard.Show(false, 0);
            m_state = STATE_MENU;
            return;
        }
    }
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
    } else if (g_game.input.MenuPressedLeftTrigger(0)) {
        keyboard.PressShift();
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressedRightTrigger(0)) {
        keyboard.PressCapsLock();
        g_sfx.PlayKbSelect();
    } else {
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *pad = pads[i];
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
        for (char i = 0; i < kNumPads; i++) {
            CPad *pad = pads[i];
            bool pressed = false;
            if (pad)
                pressed = pad->menu.rep[kMenuWhite].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                keyboard.PressAccents();
                return;
            }
        }
        if (g_game.input.MenuAccept(0)) {
            keyboard.PressKey(keyboard.m_selectedKey);
            g_sfx.PlayKbSelect();
        }
    }
}

// FUNCTION: 0x000988d0 ?UpdateScroll@CB3OnlineGameCreateOptionsPage@@
// Left/right on the two list entries (the rank limit and the number of players): moves the cursor
// with wrap-around, plays the vertical-move cue and refreshes the item and the help text.
void CB3OnlineGameCreateOptionsPage::UpdateScroll()
{
    int *cursor;
    int lo, hi;
    switch (m_row) {
    case ROW_RANK_LIMIT:
        cursor = &m_rankLimit;
        lo = 0;
        hi = 4;
        break;
    case ROW_PLAYERS:
        cursor = &m_numPlayers;
        lo = m_minPlayers;
        hi = m_maxPlayers + 1;
        break;
    default:
        return;
    }
    int old = *cursor;
    if (g_game.input.MenuLeft(0)) {
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_VERTICAL, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_VERTICAL, 0.6f, 1.0f, false, 0.0f);
        }
        if (--*cursor < lo)
            *cursor = hi - 1;
    } else if (g_game.input.MenuRight(0)) {
        g_sfx.PlayVertical();
        if (++*cursor >= hi)
            *cursor = lo;
    }
    if (*cursor != old) {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[m_row].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(m_row, *cursor, krValueColumnX[type]);
        RefreshHelpText();
    }
}

// The keyboard widget's typed text. It must be read again at every use.
#define KBD_TEXT (g_widgetMgr.m_onScreenKeyboard.m_text)

// FUNCTION: 0x000989f0 ?OnKeyboardDone@CB3OnlineGameCreateOptionsPage@@QAEXXZ
// Takes what was typed in the keyboard widget: on row 0 the name (copied as UTF-16 and UTF-8; an empty one is ignored), on row 1
// the password (empty = none; one of less than 4 or more than 17 characters brings a message, which says 4 to 16). Then
// refreshes the row.
// Each path must have its own `m_state = 0`.
void CB3OnlineGameCreateOptionsPage::OnKeyboardDone()
{
    char utf8[0x20];
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
    int length = 0;
    while (KBD_TEXT[length] != 0)
        length++;
    if (m_row == ROW_NAME) {
        UnicodeToUtf8(KBD_TEXT, utf8, 0x20);
        if (length != 0) {
            WStrNCpy(m_nameText, KBD_TEXT, 0x20);
            strncpy(m_nameUtf8, utf8, 0x20);
        }
        m_state = STATE_MENU;
    } else if (m_row == ROW_PASSWORD) {
        UnicodeToUtf8(KBD_TEXT, utf8, 0x11);
        if ((length < 4 || length > 0x11) && length != 0) {
            FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_GAME_PASSWORD_LENGTH], ANSWER_OK, false);
            m_state = STATE_MESSAGE;
        } else {
            if (length != 0) {
                WStrNCpy(m_passwordText, KBD_TEXT, 0x11);
                strncpy(m_passwordUtf8, utf8, 0x11);
                m_state = STATE_MENU;
            } else {
                m_passwordUtf8[0] = 0;
                *m_passwordText = 0;
                m_state = STATE_MENU;
            }
        }
    }
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[m_row].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(m_row, 0, krValueColumnX[type]);
}

// FUNCTION: 0x00098b70 ?CloseKeyboard@CB3OnlineGameCreateOptionsPage@@
// Closes the keyboard and goes back to the menu; what was typed is lost.
void CB3OnlineGameCreateOptionsPage::CloseKeyboard()
{
    m_state = STATE_MENU;
    g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
}

// FUNCTION: 0x00098b90 ?PollMessage@CB3OnlineGameCreateOptionsPage@@
// The message about the password's length: OK goes back to the menu.
void CB3OnlineGameCreateOptionsPage::PollMessage()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_OK) {
        g_widgetMgr.m_messageBox.DoRelease();
        m_state = STATE_MENU;
    }
}

extern CVec2 g_createGameHelpPanelPivot;               // 0x004A2F50 (0, 0)

// FUNCTION: 0x00098bc0 ?RefreshHelpText@CB3OnlineGameCreateOptionsPage@@
// Rebuilds the help text and replaces the text box and its panel.
void CB3OnlineGameCreateOptionsPage::RefreshHelpText()
{
    BuildHelpText();
    if (g_widgetMgr.m_text.m_active)
        g_widgetMgr.m_text.ReleaseInline();
    g_widgetMgr.m_text.ShowTextPanel(3, &kHelpPosition, &kHelpPivot, &kHelpPanelAnchor, &g_createGameHelpPanelPivot, &kHelpPanelSize,
                                      (int)m_helpText, krHelpTextHeight, true, kHelpPanelSize.x - 16.0f, 3, 0);
}

// FUNCTION: 0x00098d20 ?BuildHelpText@CB3OnlineGameCreateOptionsPage@@
// Writes the game modes that the number of players allows into the help text, with ", " between them: the races for up to 6,
// the crash events for 2 as well, a party crash always.
__declspec(noinline) void CB3OnlineGameCreateOptionsPage::BuildHelpText()
{
    *m_helpText = 0;
    unsigned short sep[3];
    sep[0] = ',';
    sep[1] = ' ';
    sep[2] = 0;
    WStrNCat(m_helpText, 0x80, g_textBank->strings[TEXT_AVAILABLE_GAME_MODES]);
    if (m_numPlayers <= 6) {
        WStrNCat(m_helpText, 0x80, g_textBank->strings[TEXT_MODE_SINGLE_RACE]);
        WStrNCat(m_helpText, 0x80, sep);
        WStrNCat(m_helpText, 0x80, g_textBank->strings[TEXT_MODE_ROAD_RAGE]);
        WStrNCat(m_helpText, 0x80, sep);
        if (m_numPlayers == 2) {
            WStrNCat(m_helpText, 0x80, g_textBank->strings[TEXT_MODE_TEAM_CRUSH]);
            WStrNCat(m_helpText, 0x80, sep);
            WStrNCat(m_helpText, 0x80, g_textBank->strings[TEXT_MODE_DOUBLE_IMPACT]);
            WStrNCat(m_helpText, 0x80, sep);
        }
    }
    WStrNCat(m_helpText, 0x80, g_textBank->strings[TEXT_MODE_PARTY_CRASH]);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CVec2 g_createGameHelpPanelPivot(0.0f, 0.0f);                           // 0x004A2F50
// ==== end of data ====

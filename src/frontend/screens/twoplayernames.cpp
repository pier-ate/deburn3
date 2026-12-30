// The screen for the names of two players at one console (CB3MultiplayerNamesPage, g_screenMgr+0x3194). The text typed on the
// on-screen keyboard (widget g_widgetMgr+0xF40) lives in the buffer at 0x553F44.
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

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants209(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "game/savegame.h"


#include "audio/sfxplayer.h"
#include "frontend/felist.h"
#include "game/gameobj.h"
#include "game/input.h"
#include "game/b3game.h"
#include "frontend/menuoption.h"
#include "frontend/screenmgr.h"
#include "frontend/menudesc.h"
#include "frontend/online/boardinput.h"                // g_frontEndShared.m_strings.m_next

#define g_playerNames IN_OBJECT(g_game, 0x28934, UTF16 (*)[][18])  // 0x004CFAD4 (g_game+0x28934), 0x24 bytes per player

// The copy WStrNCpy (0x1B2E20) does. Must stay this helper.
static __forceinline void CopyName(UTF16 *dst, const UTF16 *src, int size)
{
    UTF16 *last = dst + size - 1;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return;
        *++dst = *++src;
    }
    *last = 0;
}

// FUNCTION: 0x0007a4b0
void COption::InitAction(int textId, bool disabled, const bool *choiceDisabled)
{
    label = g_textBank->strings[textId];
    choices = 0;
    count = 0;
    kind = OPTION_ACTION;
    this->disabled = disabled;
    this->choiceDisabled = choiceDisabled;
    shortened = 0;
}

// Fills a row of the menu. Must stay in this order.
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

// FUNCTION: 0x0007a4f0 ?NameEntryActivate@@YG_NPAX@Z
// Makes the name entry screen (g_screenMgr+0x3194) the current one: allocates the two name
// buffers, fills them with the first two player names and sets up the menu: the two names and CONTINUE.
bool __stdcall NameEntryActivate(void *screen)
{
    CB3MultiplayerNamesPage *view = (CB3MultiplayerNamesPage *)screen;
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = screen;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    UTF16 *text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 9;
    view->m_names[0] = text;
    *text = 0;
    text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 9;
    view->m_names[1] = text;
    *text = 0;
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_ENTER_NAMES]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    CopyName(view->m_names[0], g_playerNames[0], 9);
    CopyName(view->m_names[1], g_playerNames[1], 9);
    CFeListPos *header = (CFeListPos *)&((CB3MultiplayerNamesPage *)screen)->m_list;  // ONLY-MATCHING: through `screen`, not `view`
    header->pos = 0;
    header->count = CB3MultiplayerNamesPage::NUM_ROWS;
    SetMenuBody(&view->m_rows[CB3MultiplayerNamesPage::ROW_NAME_1], g_textBank->strings[TEXT_P1], view->m_names[0], 1, OPTION_TEXT);
    SetMenuBody(&view->m_rows[CB3MultiplayerNamesPage::ROW_NAME_2], g_textBank->strings[TEXT_P2], view->m_names[1], 1, OPTION_TEXT);
    SetMenuBody(&view->m_rows[CB3MultiplayerNamesPage::ROW_CONTINUE], g_textBank->strings[TEXT_CONTINUE], 0, 0, OPTION_ACTION);
    g_widgetMgr.m_vOptionsSelect.OpenList((CFeListPos *)&view->m_list, 240.0f, &view->m_rows[0]);
    view->m_keyboard = CB3MultiplayerNamesPage::KEYBOARD_HIDDEN;
    g_widgetMgr.m_onScreenKeyboard.Prepare();
    return true;
}

enum { NAME_CAPACITY = 9 };

#define g_viewSlots IN_OBJECT(g_game, 0x28930, CViewSlot (*)[2])  // 0x004CFAD0 (stride 0x24)

// FUNCTION: 0x0007a6c0
// Per-frame update while the screen is shown: the pad works the on-screen keyboard while it is up,
// else the list of the two names: up/down choose the row, accept starts to edit the name (or, on the last
// row, stores the names for the two players and in the profile and leaves), back leaves.
// `fieldMoved` must stay.
void CB3MultiplayerNamesPage::Update()
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    CB3OnScreenKeyboardComponent &keyboard = g_widgetMgr.m_onScreenKeyboard;
    switch ((unsigned char)m_keyboard) {
    case KEYBOARD_SHOWN: {
        // The keyboard: the direction pad moves over the keys, A presses one.
        if (g_game.input.MenuLeft(0)) {
            keyboard.SelectNextLeft();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            keyboard.SelectNextRight();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            keyboard.SelectNextUp();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            keyboard.SelectNextDown();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            keyboard.PressKey(keyboard.m_selectedKey);
            g_sfx.PlayKbSelect();
            return;
        }
        // The triggers: shift and caps lock. Black: symbols, White: accents.
        if (g_game.input.MenuPressedLeftTrigger(0)) {
            keyboard.PressShift();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressedRightTrigger(0)) {
            g_sfx.PlayKbSelect();
            keyboard.PressCapsLock();
            return;
        }
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *pad = pads[i];
            bool pressed = false;
            if (pad)
                pressed = pad->menu.rep[kMenuBlack].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                keyboard.PressSymbols();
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
        // Back closes the keyboard; the old name stays.
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            HideKeyboard();
        }
        return;
    }
    case KEYBOARD_HIDDEN: {
        // The list: another row.
        bool fieldMoved = false;
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            fieldMoved = true;
        } else if (g_game.input.MenuDown(0) && m_list.Next()) {
            fieldMoved = true;
        }
        if (fieldMoved) {
            g_sfx.PlayVertical();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            g_sfx.PlaySelect();
            switch (m_list.pos) {
            case ROW_CONTINUE: {
                g_viewSlots[0].SetName(m_names[0]);
                g_viewSlots[1].SetName(m_names[1]);
                SProfileRecord *profile = g_profile;
                if (profile) {
                    if (m_names[0])
                        WStrNCpy(profile->playerNames[0], m_names[0], NAME_CAPACITY);
                    if (m_names[1])
                        WStrNCpy(profile->playerNames[1], m_names[1], NAME_CAPACITY);
                }
                g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
                g_frontEndShared.m_startFlag = false;
                g_frontEndShared.m_timer = g_feFadeDuration;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
                g_frontEndShared.m_pad = g_game.input.acceptPad;
                PlayFeStartSound();
                break;
            }
            case ROW_NAME_2:
                m_keyboard = KEYBOARD_SHOWN;
                if (g_widgetMgr.m_vSelect.m_active)
                    g_widgetMgr.m_vSelect.Release();
                keyboard.Show(true, 0);
                keyboard.SetAllowableCharacters(TEXT_LETTERS_NAME);
                keyboard.SetText(m_names[1], true);
                keyboard.m_maxLength = 9;
                break;
            case ROW_NAME_1:
                m_keyboard = KEYBOARD_SHOWN;
                if (g_widgetMgr.m_vSelect.m_active)
                    g_widgetMgr.m_vSelect.Release();
                keyboard.Show(true, 0);
                keyboard.SetAllowableCharacters(TEXT_LETTERS_NAME);
                keyboard.SetText(m_names[0], true);
                keyboard.m_maxLength = 9;
                break;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            PlayFeBackSound();
        }
        return;
    }
    }
}

// FUNCTION: 0x0007ab90
// Copies the typed text (when there is any) into the field being edited and hides the keyboard.
void CB3MultiplayerNamesPage::StoreName()
{
    if (m_keyboard != KEYBOARD_SHOWN)
        return;

    switch (m_list.pos) {
    case ROW_NAME_1: {
        int length = 0;
        while (g_widgetMgr.m_onScreenKeyboard.m_text[length] != 0)
            length++;
        if (length <= 0)
            return;
        WStrNCpy(m_names[0], g_widgetMgr.m_onScreenKeyboard.m_text, NAME_CAPACITY);
        g_widgetMgr.m_vOptionsSelect.SetItemValue(0, false);
        m_keyboard = KEYBOARD_HIDDEN;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        return;
    }
    case ROW_NAME_2: {
        int length = 0;
        while (g_widgetMgr.m_onScreenKeyboard.m_text[length] != 0)
            length++;
        if (length <= 0)
            return;
        WStrNCpy(m_names[1], g_widgetMgr.m_onScreenKeyboard.m_text, NAME_CAPACITY);
        g_widgetMgr.m_vOptionsSelect.SetItemValue(1, false);
        m_keyboard = KEYBOARD_HIDDEN;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
        return;
    }
    default:
        return;
    }
}

// FUNCTION: 0x0007ac20
void CB3MultiplayerNamesPage::HideKeyboard()
{
    if (m_keyboard == KEYBOARD_SHOWN) {
        m_keyboard = KEYBOARD_HIDDEN;
        g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
    }
}

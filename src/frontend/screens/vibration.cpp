// The controller vibration screen (CB3MyBurnoutSettingsControllerPage, g_screenMgr+0x22C0): on / off for each of the four controllers, or
// in the pause menu only for that of the player who paused.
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
inline float UnplacedConstants228(float r) { return r * krPopupWidth; }
#include "frontend/fescreen.h"
#include "frontend/flow.h"
#include "frontend/femode.h"
#include "frontend/widgetmgr.h"
#include "core/inobject.h"
#include "core/conv.h"
#include "frontend/screenmgr.h"
#include "frontend/carpictures.h"
#include "frontend/voptionsselect.h"
#include "frontend/menudesc.h"
#include "frontend/feheap.h"
#include "game/b3game.h"
#include "core/textbank.h"

extern char g_vibrationTextIds[];              // 0x003EAFD8 two text numbers (as ints): vibration on, vibration off
#define g_padOfPlayer1 IN_OBJECT(g_game, 0x7ba5, signed char *)  // 0x004AED45 (the first of a per-player array)
extern const float krValueColumnX[9];  // 0x00572104 where the value's text is centred, per kind of row

// The three fields every controller's entry sets first. The loop below must use this helper.
static inline void SetPadMenuBody(COption *option, int count)
{
    option->choices = g_vibrationTextIds;
    option->count = count;
    option->kind = OPTION_CHOICE;
}

// FUNCTION: 0x00082FC0 ?Prepare@CB3MyBurnoutSettingsControllerPage@@QAE_N_N@Z
// Shows the vibration settings. In the pause menu there is one menu entry, for the pad of the player who paused;
// otherwise four entries, one per controller, whether it is connected or not. Both callers ignore the result.
bool CB3MyBurnoutSettingsControllerPage::Prepare(bool inGame)
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    m_accepted = false;
    CFeListPos *header;
    int player;                         // the rows must be used directly, not through a pointer local
    // The rows.
    if (inGame) {
        signed char pausedBy = (signed char)g_game.pausedBy;
        if (pausedBy == -1)
            pausedBy = 0;
        signed char pad;
        if (g_game.input.padAssigned[pausedBy] == 0)
            pad = -1;
        else
            pad = (&g_padOfPlayer1)[pausedBy];
        player = pad;
        m_options[0].label = g_textBank->strings[player + TEXT_CONTROLLER_1];
        m_options[0].choices = g_vibrationTextIds;
        m_options[0].count = 2;
        m_options[0].kind = OPTION_CHOICE;
        m_options[0].disabled = false;
        m_options[0].choiceDisabled = 0;
        m_options[0].shortened = 0;
        header = (CFeListPos *)&m_cursor;
        header->count = 1;
    } else {
        for (player = 0; player < 4; player++) {
            m_options[player].label = g_textBank->strings[player + TEXT_CONTROLLER_1];
            SetPadMenuBody(&m_options[player], 2);
            m_options[player].disabled = false;
            m_options[player].choiceDisabled = 0;
            m_options[player].shortened = 0;
        }
        header = (CFeListPos *)&m_cursor;
        header->count = 4;
    }
    header->pos = 0;
    g_widgetMgr.m_vOptionsSelect.OpenList(header, 240.0f, m_options);
    // Their values, the title, the background and the prompts.
    if (inGame) {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(0, (int)(g_game.padRumble[player] == 0), krValueColumnX[type]);
        g_widgetMgr.m_heading.SetText(HEADING_PLAIN, g_textBank->strings[TEXT_CONTROLLERS]);
        // Open (0xB9620), written out. The two layers must be read from the widget itself, not through `fader`.
        CONV_ALIGN16_OBJ();
        CB3BackgroundComponent &fader = g_widgetMgr.m_background;
        int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
        int upperLayer = g_widgetMgr.m_background.m_layer + 2;
        fader.m_loadingShown = g_frontEndShared.m_loading;
        fader.m_active = true;
        fader.m_0B = false;
        fader.m_style = CB3BackgroundComponent::STYLE_NOTHING;
        fader.m_fade = -1.0f;
        fader.m_fadeTime = -1.0f;
        fader.m_68 = false;
        g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 0x10;
        g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
        g_widgetMgr.m_prompts.Prepare(HINT_CANCEL | HINT_CONFIRM | HINT_RESUME | HINT_CHANGE, PADARROW_ALL);
        m_mode = MODE_IN_GAME;
    } else {
        for (int i = 0; i < 4; i++) {
            unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[i].kind;
            if (type != OPTION_ACTION && type != OPTION_YES_NO)
                g_widgetMgr.m_vOptionsSelect.SetItem(i, (int)(g_game.padRumble[i] == 0), krValueColumnX[type]);
        }
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_CONTROLLERS]);
        g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
        g_widgetMgr.m_prompts.Prepare(HINT_CANCEL | HINT_CONFIRM | HINT_CHANGE, PADARROW_ALL);
        m_mode = MODE_MENUS;
    }
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
char g_vibrationTextIds[8] = { -84, 0, 0, 0, -83, 0, 0, 0 };    // 0x003EAFD8
// ==== end of data ====

enum { MENU_LEFT = 0, MENU_RIGHT = 1, MENU_UP = 2, MENU_DOWN = 3, MENU_SELECT = 5, MENU_BACK = 6 };

// FUNCTION: 0x00083270
// Per-frame input: up / down move, left / right switch the vibration (and let the flow state know); A, B
// and, in the pause menu, START leave. The order of the stores in each arm and the casts to char must stay.
void CB3MyBurnoutSettingsControllerPage::Update()
{
    char player = 0;
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;

    // In the pause menu the player who paused chooses.
    if (m_mode == MODE_IN_GAME && !g_onlineStage)
        player = (char)g_game.pausedBy;
    char padIndex = g_game.input.padOfPlayer[player];
    CPad *pad = &g_game.input.pads[padIndex];

    if (pad->menu.rep[MENU_UP].pressed && m_cursor != 0) {
        m_cursor--;
        return;
    }
    if (pad->menu.rep[MENU_DOWN].pressed && m_cursor + 1 < m_count) {
        m_cursor++;
        return;
    }
    // Left or right: the vibration on or off.
    if (pad->menu.rep[MENU_LEFT].pressed || pad->menu.rep[MENU_RIGHT].pressed) {
        int slot;
        if (m_mode == MODE_IN_GAME)
            slot = !g_game.input.padAssigned[player] ? (char)-1 : padIndex;
        else
            slot = m_cursor;
        g_game.padRumble[slot] = !g_game.padRumble[slot];
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[m_cursor].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(m_cursor, (int)!g_game.padRumble[slot], krValueColumnX[type]);
        g_sfx.PlayVertical();
        if (g_menuFlow.m_current)
            g_menuFlow.m_current->OnMessage(STATEMSG_NOTIFY, g_menuFlow.m_context, CFrontEndShared::RESULT_OPTIONS_CHANGED, 0);
        return;
    }
    // A keeps the changes, B takes them back; START does in the menus what A does, and goes on with the game in the
    // pause menu.
    if (pad->menu.rep[MENU_SELECT].pressed) {
        m_accepted = true;
        g_frontEndShared.m_pad = g_game.input.acceptPad;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
        g_frontEndShared.m_startFlag = false;
        PlayFeBackSound();
    } else if ((char)pad->StartButton(true)) {
        // each arm must play the sound itself
        if (m_mode == MODE_MENUS) {
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
            g_frontEndShared.m_startFlag = false;
            PlayFeBackSound();
        } else {
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_RESUME;
            g_frontEndShared.m_startFlag = true;
            PlayFeBackSound();
        }
    } else if (pad->menu.rep[MENU_BACK].pressed) {
        m_accepted = true;
        g_menuFlow.Notify(CFrontEndShared::RESULT_OPTIONS_UNDONE, 0);
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        g_frontEndShared.m_startFlag = false;
        PlayFeBackSound();
    }
}

// FUNCTION: 0x000834f0
// When the screen was left with START, the menus over the game (m_inGameMenu) are over too.
void CB3MyBurnoutSettingsControllerPage::Release()
{
    if (!m_accepted)
        g_frontEndShared.m_inGameMenu = false;
}

// The settings screen of a PARTY CRASH, a game for several players on one console (CB3PartyCrashSetupPage, g_screenMgr+0xB40): five
// rows with a value each, party type, players, rounds, lock car type and random junctions.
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

// The file's own constants, in the game's order: the tables further down.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants233(float r) { return r * krPopupWidth; }
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/felist.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/menudesc.h"
#include "frontend/voptionsselect.h"
#include "core/conv.h"


// The page's choice tables.
static const int kModeValues[2] = { 0, 1 };             // 0x391C8C m_coop by m_typeChoice
static const int kModeTextIds[2] = { TEXT_PARTY_SOLO, TEXT_PARTY_CO_OP };    // 0x391C94 SOLO, CO-OP
static const int kSecondValues[2] = { 0, 1 };           // 0x391C9C m_changeCars by m_lockChoice
static const int kThirdTextIds[2] = { TEXT_YES, TEXT_NO };   // 0x391CA4 YES, NO (LOCK CAR TYPE)
static const int kFourthTextIds[2] = { TEXT_YES, TEXT_NO };  // 0x391CAC YES, NO (RANDOM JUNCTIONS)
static const int kValues[3] = { 4, 6, 8 };       // 0x391CB4 the numbers of players of the co-op game

// FUNCTION: 0x00085700 ?Activate@CB3PartyCrashSetupPage@@
// Activation (called from the flow state at 0x6B590): writes the three numbers of players of the co-op game as texts,
// counts the connected pads and opens the title and widgets.
bool CB3PartyCrashSetupPage::Activate()
{
    SetCurrentScreen(this);

    for (int i = 0; i < 3; i++) {
        int value = kValues[i];
        UTF16 *text = m_coopPlayersText[i];
        UTF16 *dst = text;
        if (value < 0) {
            UTF16 sign = g_minusSign;
            value = -value;
            *dst++ = sign;
        }
        IntToWStr(dst, value, 0, 0);
        m_coopPlayersTexts[i] = text;
    }

    char active = 0;
    CPad *pad = g_game.input.pads;
    for (int n = 4; n != 0; n--, pad++)
        if (pad->device->port != -1)
            active++;
    m_severalPads = active > 1;

    m_minPlayers = 2;
    m_maxPlayers = 8;
    m_minRounds = 1;
    m_maxRounds = 5;

    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_PARTY_CRASH]);
    LayoutRows(ROW_PARTY_TYPE);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONTINUE | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    m_state = STATE_MENU;
    return true;
}

// FUNCTION: 0x00085840 ?Update@CB3PartyCrashSetupPage@@
// The per-frame update once the screen is up. Nothing sets STATE_SCROLL.
void CB3PartyCrashSetupPage::Update()
{
    CONV_ALIGN_NEED();
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;

    switch (m_state) {
    case STATE_MENU:
        UpdateMenu();
        break;
    case STATE_SCROLL:
        UpdateScroll();
        break;
    }
}

extern const float krValueColumnX[9];  // 0x00572104 where the value's text is centred, per kind of row

static __forceinline void SetRowItem(int row, int value)
{
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[row].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(row, value, krValueColumnX[type]);
}

// FUNCTION: 0x00085880 ?LayoutRows@CB3PartyCrashSetupPage@@QAEXH@Z
// Lays out the five rows of the screen, hands them to the options widget and sets each row's value. `selected`: the row
// the cursor is on.
void CB3PartyCrashSetupPage::LayoutRows(int selected)
{
    m_list.pos = selected;
    CFeListPos *list = &m_list;
    list->count = NUM_ROWS;
    COption *row = &m_options[ROW_PARTY_TYPE];
    row->label = g_textBank->strings[TEXT_OPTION_PARTY_TYPE];
    row->choices = kModeTextIds;
    row->count = 2;
    row->kind = OPTION_CHOICE;
    row->disabled = false;
    row->choiceDisabled = 0;
    row->shortened = 0;

    row = &m_options[ROW_ROUNDS];
    row->label = g_textBank->strings[TEXT_OPTION_ROUNDS];
    COptionRange *range = (COptionRange *)&m_minRounds;
    row->choices = range;
    row->count = (char)(range->max - range->min);
    row->kind = OPTION_RANGE;
    row->disabled = false;
    row->choiceDisabled = 0;
    row->shortened = 0;

    row = &m_options[ROW_LOCK_CAR_TYPE];
    row->label = g_textBank->strings[TEXT_OPTION_LOCK_CAR_TYPE];
    row->choices = kThirdTextIds;
    row->count = 2;
    row->kind = OPTION_CHOICE;
    row->disabled = false;
    row->choiceDisabled = 0;
    row->shortened = 0;

    row = &m_options[ROW_RANDOM_JUNCTIONS];
    row->label = g_textBank->strings[TEXT_OPTION_RANDOM_JUNCTIONS];
    row->choices = kFourthTextIds;
    row->count = 2;
    row->kind = OPTION_CHOICE;
    row->disabled = false;
    row->choiceDisabled = 0;
    row->shortened = 0;

    // The players: 4, 6 or 8 in pairs, else 2 to 8.
    row = &m_options[ROW_PLAYERS];
    if (kModeValues[m_typeChoice] == 1) {
        row->label = g_textBank->strings[TEXT_OPTION_PLAYERS];
        row->choices = m_coopPlayersTexts;
        row->count = 3;
        row->kind = OPTION_TEXTS;
    } else {
        row->label = g_textBank->strings[TEXT_OPTION_PLAYERS];
        range = (COptionRange *)&m_minPlayers;
        row->choices = range;
        row->count = (char)(range->max - range->min);
        row->kind = OPTION_RANGE;
    }
    row->disabled = false;
    // ONLY-MATCHING: this one store must go through a pointer of its own.
    COption *playersRow = &m_options[ROW_PLAYERS];
    playersRow->choiceDisabled = 0;
    row->shortened = 0;

    g_widgetMgr.m_vOptionsSelect.OpenList((const CFeListPos *)list, 240.0f, &m_options[0]);
    SetRowItem(ROW_PARTY_TYPE, m_typeChoice);
    SetRowItem(ROW_PLAYERS, m_playersChoice);
    SetRowItem(ROW_ROUNDS, m_roundsChoice);
    SetRowItem(ROW_LOCK_CAR_TYPE, m_lockChoice);
    SetRowItem(ROW_RANDOM_JUNCTIONS, m_randomChoice);
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_PARTY_TYPE, m_severalPads);
}

// FUNCTION: 0x00085AC0 ?UpdateMenu@CB3PartyCrashSetupPage@@QAEXXZ
// The input of the row list: accept takes the settings over and leaves, back leaves, up/down move the highlighted row,
// left/right change its value. With one controller the party type is SOLO and can't be changed.
void CB3PartyCrashSetupPage::UpdateMenu()
{
    CONV_ALIGN_NEED();

    // A controller was plugged in or pulled out: the menu again.
    char active = 0;
    CPad *pad = g_game.input.pads;
    for (int n = 4; n != 0; n--, pad++)
        if (pad->device->port != -1)
            active++;
    bool multi = active > 1;
    if (multi != m_severalPads) {
        m_severalPads = multi;
        if (!multi) {
            m_typeChoice = 0;
            m_playersChoice = m_minPlayers;
        }
        if (g_widgetMgr.m_vOptionsSelect.m_active)
            g_widgetMgr.m_vOptionsSelect.Release();
        LayoutRows(m_list.pos);
        return;
    }

    if (g_game.input.MenuAccept(0)) {
        m_coop = kModeValues[m_typeChoice];
        m_changeCars = kSecondValues[m_lockChoice];
        m_rounds = (char)m_roundsChoice;
        m_random = !m_randomChoice;
        if (kModeValues[m_typeChoice] == 1)
            m_numPlayers = (char)kValues[m_playersChoice];    // 0x391CB4
        else
            m_numPlayers = (char)m_playersChoice;
        g_frontEndShared.m_pad = g_game.input.acceptPad;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
        return;
    }
    if (g_game.input.MenuBack(0)) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        PlayFeBackSound();
        return;
    }
    // Another row; on a row that can't be changed "select" would not be shown.
    CFeListPos *list;
    if (g_game.input.MenuUp(0)) {
        list = &m_list;
        unsigned short pos = list->pos;
        if (pos) {
            list->pos = pos - 1;
            goto moved;
        }
    }
    if (g_game.input.MenuDown(0)) {
        list = &m_list;
        if (!list->Next())
            goto lr;
moved:
        if (m_options[list->pos].disabled) {
            g_widgetMgr.m_prompts.SetPrompts(g_widgetMgr.m_prompts.m_prompts & ~4ULL, PADARROW_UP_DOWN);     // HINT_SELECT
            g_sfx.PlayVertical();
        } else {
            g_widgetMgr.m_prompts.SetPrompts(g_widgetMgr.m_prompts.m_prompts | HINT_SELECT, PADARROW_UP_DOWN);
            g_sfx.PlayVertical();
        }
        return;
    }
lr:
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        UpdateScroll();
}

// FUNCTION: 0x00085db0 ?UpdateScroll@CB3PartyCrashSetupPage@@QAEXXZ
// Left/right on the selected row changes its value (wrapping); on the first row it rebuilds the layout.
void CB3PartyCrashSetupPage::UpdateScroll()
{
    CONV_ALIGN_NEED();
    // What the selected row changes, and the range of its values.
    int *value;
    int first;
    int end;

    int row = m_list.pos;
    switch (row) {
    case ROW_PARTY_TYPE:
        if (!m_severalPads)
            return;
        value = &m_typeChoice;
        first = 0;
        end = 2;
        break;
    case ROW_PLAYERS:
        value = &m_playersChoice;
        if (kModeValues[m_typeChoice] == 1) {
            first = 0;
            end = 3;
        } else {
            first = m_minPlayers;
            end = m_maxPlayers + 1;
        }
        break;
    case ROW_ROUNDS:
        value = &m_roundsChoice;
        first = m_minRounds;
        end = m_maxRounds + 1;
        break;
    case ROW_LOCK_CAR_TYPE:
        value = &m_lockChoice;
        first = 0;
        end = 2;
        break;
    case ROW_RANDOM_JUNCTIONS:
        value = &m_randomChoice;
        first = 0;
        end = 2;
        break;
    }

    // Left on any pad, or right.
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    bool left = false;
    for (char i = 0; i < kNumPads; i++) {
        if (pads[i] && pads[i]->menu.rep[kMenuLeft].pressed) {
            left = true;
            break;
        }
    }
    if (left) {
        if (--*value < first)
            *value = end - 1;
    } else if (g_game.input.MenuRight(0)) {
        if (++*value >= end)
            *value = first;
    }

    SetRowItem(m_list.pos, *value);
    if (row == ROW_PARTY_TYPE) {
        if (kModeValues[m_typeChoice] == 1)
            m_playersChoice = 0;
        else
            m_playersChoice = m_minPlayers;
        if (g_widgetMgr.m_vOptionsSelect.m_active)
            g_widgetMgr.m_vOptionsSelect.Release();
        LayoutRows(m_list.pos);
    }
}

// The OPTIMATCH screen: what kind of online game to look for (CB3OnlineOptimatchOptionsPage, g_screenMgr+0xAEA0), by game
// mode, rank limit and language.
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

// The file's own constants, in the game's order: the tables further down.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants265(float r) { return r * krPopupWidth; }
#include "core/rdataconst.h"
#include "frontend/screenviews.h"
#include "frontend/voptionsselect.h"
#include "frontend/menudesc.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/online/lobbypage.h"               // g_pads

extern const float krItemTextCentreX[9];  // 0x00572104 where the value's text is centred, per kind of row

// The text ids of the three rows' choices and the language numbers of the third row's (0 = any).
// kRowChoices0 the game modes, kRowChoices1 the rank limits, kRowChoices2 and kRowValues2 the languages.
static const int kRowChoices0[6] = { TEXT_MODE_SINGLE_RACE, TEXT_MODE_ROAD_RAGE, TEXT_MODE_TEAM_CRUSH, TEXT_MODE_DOUBLE_IMPACT, TEXT_MODE_PARTY_CRASH, TEXT_FILTER_ANY };                                        // 0x003942A4
static const int kRowChoices1[4] = { TEXT_FILTER_ANY, TEXT_RANK_WITHIN_1000, TEXT_RANK_WITHIN_2000, TEXT_RANK_WITHIN_5000 };                                                      // 0x003942BC
static const int kRowChoices2[11] = { TEXT_FILTER_ANY, TEXT_LANGUAGE_ENGLISH, TEXT_LANGUAGE_JAPANESE, TEXT_LANGUAGE_GERMAN, TEXT_LANGUAGE_FRENCH, TEXT_LANGUAGE_SPANISH, TEXT_LANGUAGE_ITALIAN, TEXT_LANGUAGE_KOREAN, TEXT_LANGUAGE_PORTUGUESE, TEXT_LANGUAGE_DUTCH, TEXT_LANGUAGE_SWEDISH };    // 0x003942CC
static const int kRowValues2[11] = { 0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11 };                                               // 0x003942F8

// FUNCTION: 0x000ab320 ?Prepare@CB3OnlineOptimatchOptionsPage@@QAE_NPBUSLobbyFilter@@@Z
// Opens the screen with the three rows set to the values of `filter`.
bool CB3OnlineOptimatchOptionsPage::Prepare(const SLobbyFilter *filter)
{
    CONV_STACK_THIS();      // ONLY-MATCHING, both
    CONV_STACK(filter);
    CB3OnlineOptimatchOptionsPage *view = this;
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    view->m_filter = filter;
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_OPTIMATCH]);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x10000000041ULL, 0);     // "OptiMatch" (0x10000000000, for "accept"), back and friends
    g_widgetMgr.m_promptBar.Refresh();
    view->m_list.pos = 0;
    view->m_list.count = 3;
    COption *body = &view->m_rows[0];
    body->label = g_textBank->strings[TEXT_OPTION_GAME_MODE];
    body->choices = kRowChoices0;
    body->count = 6;
    body->kind = OPTION_CHOICE;
    body->disabled = false;
    body->choiceDisabled = 0;
    body->shortened = 0;
    view->m_rows[1].label = g_textBank->strings[TEXT_RANK_LIMIT];
    view->m_rows[1].choices = kRowChoices1;
    view->m_rows[1].count = 4;
    view->m_rows[1].kind = OPTION_CHOICE;
    view->m_rows[1].disabled = false;
    view->m_rows[1].choiceDisabled = 0;
    view->m_rows[1].shortened = 0;
    view->m_rows[2].label = g_textBank->strings[TEXT_LANGUAGE];
    view->m_rows[2].choices = kRowChoices2;
    view->m_rows[2].count = 11;
    view->m_rows[2].kind = OPTION_CHOICE;
    view->m_rows[2].disabled = false;
    view->m_rows[2].choiceDisabled = 0;
    view->m_rows[2].shortened = 0;
    g_widgetMgr.m_vOptionsSelect.OpenList((SMenuHeader *)&view->m_list, k240, body);
    view->m_rankLimit = view->m_filter->rankLimit;
    view->m_languageRow = 0;
    view->m_gameMode = view->m_filter->gameMode;
    for (unsigned i = 0; i < 11; i++) {
        if (kRowValues2[i] == view->m_filter->language) {
            view->m_languageRow = i;
            break;
        }
    }
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(0, view->m_gameMode, krItemTextCentreX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[1].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(1, view->m_rankLimit, krItemTextCentreX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[2].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(2, view->m_languageRow, krItemTextCentreX[type]);
    return true;
}

// FUNCTION: 0x000ab520 ?Update@CB3OnlineOptimatchOptionsPage@@UAEXXZ
// Per-frame input of the screen once it is fully shown: back leaves, Y opens the friends list, accept
// writes the three rows back into the filter, up / down move the selected row, left / right change it.
void CB3OnlineOptimatchOptionsPage::Update()
{
    CB3OnlineOptimatchOptionsPage *view = this;
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    if (g_game.input.MenuBack(0)) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (!g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
            else
                g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuPressedY(0)) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_LIST;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        PlayFeBackSound();
        return;
    }
    if (g_game.input.MenuAccept(0)) {
        SLobbyFilter *filter = (SLobbyFilter *)view->m_filter;
        filter->language = kRowValues2[view->m_languageRow];
        ((SLobbyFilter *)view->m_filter)->rankLimit = (short)view->m_rankLimit;
        ((SLobbyFilter *)view->m_filter)->gameMode = (short)view->m_gameMode;
        g_frontEndShared.m_pad = g_game.input.acceptPad;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
        return;
    }
    if (g_game.input.MenuUp(0) && view->m_list.Prev())
        return;
    if (g_game.input.MenuDown(0) && view->m_list.Next())
        return;
    UpdateScroll();
}

// FUNCTION: 0x000ab750 ?UpdateScroll@CB3OnlineOptimatchOptionsPage@@QAEXXZ
// Left / right changes the value of the selected row (wrapping) and refreshes that item.
void CB3OnlineOptimatchOptionsPage::UpdateScroll()
{
    CB3OnlineOptimatchOptionsPage *view = this;
    int *value;
    int count;
    switch (view->m_list.pos) {
    case ROW_MODE:
        value = &view->m_gameMode;
        count = 6;
        break;
    case ROW_RANK_LIMIT:
        value = &view->m_rankLimit;
        count = 4;
        break;
    case ROW_LANGUAGE:
        value = &view->m_languageRow;
        count = 0xB;
        break;
    default:
        return;
    }
    int old;
    old = *value;
    if (g_game.input.MenuLeft(0)) {
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_VERTICAL, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_VERTICAL, 0.6f, 1.0f, false, 0.0f);
        }
        if (--*value < 0)
            *value = count - 1;
    } else if (g_game.input.MenuRight(0)) {
        g_sfx.PlayVertical();
        if (++*value >= count)
            *value = 0;
    }
    int now = *value;
    if (now != old) {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[view->m_list.pos].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(view->m_list.pos, now, krItemTextCentreX[type]);
    }
}

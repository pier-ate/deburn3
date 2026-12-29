// The screen after an event that counts up what it brought: Burnout Points, takedowns or crash cash (CB3EventPointsPage,
// g_screenMgr+0x37E0; the table is the widget CB3PostEventComponent). The awards (flow/takedowns.cpp) open it.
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
#include "frontend/screenviews.h"
#include "core/textbank.h"
#include "core/conv.h"

// FUNCTION: 0x00076430
// Opens the screen: `mode` (CB3PostEventComponent::SUMMARY_) picks the title, its picture and the rows of the table.
bool __stdcall PrepareEventPointsPage(CB3EventPointsPage *screen, int mode)
{
    CONV_STACK(screen);     // ONLY-MATCHING, both
    CONV_STACK(mode);
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = screen;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    int style, text;
    switch (mode) {
    case CB3PostEventComponent::SUMMARY_POINTS:
        text = TEXT_ROW_BURNOUT_POINTS;
        style = HEADING_ICON_3;
        break;
    case CB3PostEventComponent::SUMMARY_TAKEDOWNS:
        text = TEXT_TAKEDOWN_BREAKDOWN;
        style = HEADING_ICON_4;
        break;
    case CB3PostEventComponent::SUMMARY_CRASH:
        text = TEXT_CRASH_CASH_BREAKDOWN;
        style = HEADING_ICON_2;
        break;
    default:
        text = TEXT_ROW_BURNOUT_POINTS;
        style = HEADING_ICON_3;
        break;
    }
    g_widgetMgr.m_postEvent.PrepareSummary(mode);
    g_widgetMgr.m_heading.SetText(style, g_textBank->strings[text]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// FUNCTION: 0x00076500
// Accept first hurries the widget to its end, and leaves the screen once it is there.
void CB3EventPointsPage::Update()
{
    bool counting = g_widgetMgr.m_postEvent.m_active && !g_widgetMgr.m_postEvent.m_finished;
    g_widgetMgr.m_prompts.m_hidden = counting;
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        if (counting) {
            if (g_game.input.MenuAccept(0))
                g_widgetMgr.m_postEvent.m_clock = krPopupWidth;     // 600 seconds: later than anything on it ends
        } else if (g_game.input.MenuAccept(0)) {
            BeginScreenExit(false);
        }
    }
}

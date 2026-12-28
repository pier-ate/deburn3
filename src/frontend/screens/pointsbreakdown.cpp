// A screen after an event in one of three modes (CB3EventPointsPage, g_screenMgr+0x37E0; widget CB3PostEventComponent).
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
// Opens the screen: the mode (0 BURNOUT POINTS, 1 TAKEDOWN BREAKDOWN, 2 CRASH $) picks the title style and text and the
// row layout of the widget at g_widgetMgr+0x6620.
bool __stdcall PrepareEventPointsPage(CB3EventPointsPage *screen, int mode)
{
    CONV_STACK(screen);     // ONLY-MATCHING, both
    CONV_STACK(mode);
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = CFeFade::PHASE_FADE_IN;
    int style, text;
    switch (mode) {
    case 0:
        text = 0x35E;
        style = 8;
        break;
    case 1:
        text = 0x9E1;
        style = 9;
        break;
    case 2:
        text = 0x9D7;
        style = 7;
        break;
    default:
        text = 0x35E;
        style = 8;
        break;
    }
    g_widgetMgr.m_postEvent.PrepareSummary(mode);
    g_widgetMgr.m_heading.SetText(style, g_textBank->strings[text]);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x10, 3);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// FUNCTION: 0x00076500
// Accept first hurries the widget to its end, and leaves the screen once it is there.
void CB3EventPointsPage::Update()
{
    bool b = g_widgetMgr.m_postEvent.m_active && !g_widgetMgr.m_postEvent.m_finished;
    g_widgetMgr.m_prompts.m_hidden = b;
    if (g_feFade.m_phase == CFeFade::PHASE_SHOWN) {
        if (b) {
            if (g_game.input.MenuAccept(0))
                g_widgetMgr.m_postEvent.m_clock = krPopupWidth;
        } else if (g_game.input.MenuAccept(0)) {
            BeginScreenExit(false);
        }
    }
}

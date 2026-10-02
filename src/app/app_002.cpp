// App tasks: boot/front-end loader glue (provisional; config/tu_split.csv tu 4,
// 0x13EB0-0x146E0). Only the two small state functions are decompiled.
#include "app/appstate.h"

// FUNCTION: 0x00013eb0
void CAppState::Init()
{
    g_420C60 = 0;
    g_420C5C = 0x40;
    ResetDebugDisplay((CDebugDisplay *)debug);
    m_25f0 = false;
    m_25f1 = false;
    m_25f2 = false;
    m_25f3 = false;
    m_25f4 = true;
    g_appCallback = AppCallback14470;
    m_2608 = true;
    m_25fc = -1;
}

// FUNCTION: 0x00013f10
void ApplyPauseRequests(CAppState *app)
{
    if (g_reqPauseOn) {
        app->pauseLatched = true;
        app->showLatched = true;
        app->paused = false;
        app->showA = false;
    }
    if (g_reqPause) {
        app->pauseLatched = true;
        app->paused = false;
    }
    if (g_reqPauseOff) {
        app->pauseLatched = false;
        app->showLatched = false;
        app->paused = true;
        app->showA = true;
    }
    if (g_reqShow) {
        app->showLatched = false;
        app->showA = true;
    }
    if (app->pauseLatched) {
        if (g_reqPauseHold) {
            app->paused = true;
            g_reqPauseState = true;
        } else {
            app->paused = false;
            g_reqPauseState = false;
        }
    }
    if (app->showLatched)
        app->showA = g_reqPauseState != false;
    g_reqPauseOn = false;
    g_reqPause = false;
    g_reqPauseHold = false;
    g_reqPauseState = false;
    g_reqPauseOff = false;
    g_reqShow = false;
}

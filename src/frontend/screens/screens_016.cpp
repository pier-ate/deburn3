// Front-end screens (config/tu_split.csv tu 213, 0x7CD40-0x7CF30, .CRT$XCU segment 200: headers
// H1 H2 H3 H5 H4 H6). Only a few small members are decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screens_016.h"
#include "frontend/widgetmgr.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "game/savegame.h"
#include "game/raceobj.h"
#include "core/textbank.h"

// FUNCTION: 0x0007cd40
bool FeProfileScreenStart(C_vt_003ABEF4 *screen)
{
    SProfileScreenView *view = (SProfileScreenView *)screen;
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x197]);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0F40.Func_CD7F0();
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x100;
    view->text = text;
    unsigned short **row = view->rows;
    char n = 3;
    do {
        unsigned short *r = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x12;
        *row++ = r;
    } while (--n);
    view->m_08 = -1;
    view->m_20 = 0.0f;
    if (!*(bool *)((char *)&g_game + 0x2D09C)) {
        view->state = 1;
        if (g_widgetMgr.m_w68F0.m_active)
            g_widgetMgr.m_w68F0.Release();
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8C4], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
        return true;
    }
    ResetProfile(g_profile);
    view->state = 0x11;
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w0F40.Func_CDDD0(true, 0);
    g_widgetMgr.m_w0F40.m_3208 = 0x27E;
    g_widgetMgr.m_w0F40.Func_CED80B(g_widgetMgr.m_w0F40.m_19 ^ g_widgetMgr.m_w0F40.m_18,    // b3x: m_19 first (0x7CEAE)
                                    g_widgetMgr.m_w0F40.m_1A, g_widgetMgr.m_w0F40.m_1B);
    g_widgetMgr.m_w0F40.SetText(g_profile->name, true);
    g_widgetMgr.m_w0F40.Raw<int>(0x320C) = 9;
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x104, 0xF);
    return true;
}

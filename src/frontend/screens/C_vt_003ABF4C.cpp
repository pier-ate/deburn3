// Front-end screen C_vt_003ABF4C (g_screenMgr+0x37E0) (config/tu_split.csv tu 194,
// 0x76430-0x765E0: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/p23_fe.h"
#include "core/textbank.h"
#include "core/conv.h"

// FUNCTION: 0x00076430
// Opens the screen: the mode (0..2) picks the title style and text and the row layout of the
// widget at g_widgetMgr+0x6620.
bool __stdcall Func_76430(C_vt_003ABF4C *screen, int mode)
{
    CONV_STACK(screen);
    CONV_STACK(mode);
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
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
    g_widgetMgr.m_w6620.Func_E78B0(mode);
    g_widgetMgr.m_w0A98.SetText(style, g_textBank->strings[text]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

// FUNCTION: 0x00076500
void C_vt_003ABF4C::Slot0()
{
    bool b = g_widgetMgr.m_w6620.m_active && !g_widgetMgr.m_w6620.m_1c8[0x3C];
    g_widgetMgr.m_w0D80.Raw<bool>(0xAC) = b;
    if (g_feFade.m_phase == 5) {
        if (b) {
            if (g_game.input.MenuAccept(0))
                *(float *)&g_widgetMgr.m_w6620.m_13c = 600.0f;
        } else if (g_game.input.MenuAccept(0)) {
            BeginScreenExit(false);
        }
    }
}

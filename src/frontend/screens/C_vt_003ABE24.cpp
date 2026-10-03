// Front-end screen C_vt_003ABE24 (config/tu_split.csv tu 209, 0x7B730-0x7B970, .CRT$XCU segment 199:
// headers H1 H2 H3 H5 H4 H6). A message screen: title text, a button prompt bar and the shared widget.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "core/conv.h"

// FUNCTION: 0x0007b8d0
// Rebuilds the prompt bar (prompt 7, style 5) with the two button names and shows the panel.
static void ShowPromptBar()
{
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *text = strings[0x8C4];                // +0x2310
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[7].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[7].first]];
    if (g_promptButtons[7].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[7].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(7, text, button1, button2, 5, true);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x109, 0, 3);
}

// FUNCTION: 0x0007b730
bool C_vt_003ABE24::Activate()
{
    CONV_STACK_THIS();
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0xBE3]);   // +0x2F8C
    ShowPromptBar();
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

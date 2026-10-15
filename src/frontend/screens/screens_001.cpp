// Front-end screen C_vt_003AC064 (g_screenMgr+0xD88): its activation (config/tu_split.csv tu 175,
// 0x70B40-0x70BEF, .CRT$XCU segment 155..182: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"

// FUNCTION: 0x00070b40  (NONMATCHING: the game pushes the Setup call's this 0x555A88 after the four SetCurrentScreen stores, we push it before them; the game also stores g_feCurrentScreen first, which only the SetCurrentScreen order gives but then the push moves further: score 8; tried: SetCurrentScreen inline/manual, store order x6, widget pointer local, m_flag position x4, text local, Setup with an __int64 id param; suspect: scheduling from aliasing of g_fe_559F8C/g_screenMgr or the Setup stand-in; best score 6)
bool C_vt_003AC064::Show(int index)
{
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    g_feCurrentScreen = this;
    m_flag = false;
    g_widgetMgr.m_w5B58.Setup(4, 0, 0, index, 1, 1);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
    g_widgetMgr.m_w0A98.SetText(9, g_textBank->strings[g_feStepTextIds[index]]);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

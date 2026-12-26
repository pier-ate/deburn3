// Front-end screen C_vt_003AC064 (g_screenMgr+0xD88): its activation (config/tu_split.csv tu 175,
// 0x70B40-0x70BEF, .CRT$XCU segment 155..182: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"

// FUNCTION: 0x00070b40
// Matches with the SetCurrentScreen globals escaped in the driver (the game takes their addresses).
bool C_vt_003AC064::Show(int index)
{
    SetCurrentScreen(this);
    ((C_vt_003AC064 *)g_feFade.m_screen)->m_flag = false;
    g_widgetMgr.m_w5B58.Setup(4, 0, 0, index, 1, 1);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
    g_widgetMgr.m_w0A98.SetText(9, g_textBank->strings[g_feStepTextIds[index]]);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const int g_feStepTextIds[4] = { 3250, 3251, 3252, 3253 }; // 0x0038E9BC
// ==== end of data ====

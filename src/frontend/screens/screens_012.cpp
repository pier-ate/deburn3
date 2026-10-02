// Front-end screen C_vt_003ABE2C (g_screenMgr+0x30D0): its activation (config/tu_split.csv tu 204,
// 0x7A030-0x7A1BF, .CRT$XCU segment 195: headers H1 H2 H3 H5 H4 H6). The same body as
// C_vt_003ABE1C::Activate (screens_009) plus the sprite set-up at the end.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"

extern float  g_fe_56B1D4;              // 0x0056B1D4 the menu width (0 here)
extern CVec2f g_fe_407888;              // 0x00407888 (0, 32)
extern CVec2f g_fe_570D40;              // 0x00570D40 (0, 0)
extern int    g_fe_4D4960[2];           // 0x004D4960

// FUNCTION: 0x0007a030  (NONMATCHING: register allocation; the game has an extra 4-byte stack local, no zero register (immediate stores, test dl,dl on loaded bytes) and walks the item array via +0x59; same failure as C_vt_003ABE1C::Activate; tried: bool/char members, short fields vs CFeListPos, enabled temp shapes)
bool C_vt_003ABE2C::Activate()
{
    SetCurrentScreen(this);

    char active = 0;
    CPad *pad = g_race.input.pads;
    for (int n = 4; n != 0; n--, pad++)
        if (pad->device->port != -1)
            active++;
    m_singlePad = active <= 1;

    for (int i = 0; i < m_count; i++) {
        bool enabled;
        if ((m_singlePad && m_multiOnly[i]) || m_alwaysEnabled[i])
            enabled = true;
        else
            enabled = false;
        m_items[i].text = g_textBank->strings[m_textIds[i]];
        m_items[i].enabled = enabled;
        m_items[i].highlight = false;
    }

    m_countShort = (short)m_count;
    m_cursorShort = (short)m_cursor;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, m_items, false, g_fe_56B1D4, false);
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[m_titleId]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x80000105, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    for (int i = 0; i < 2; i++) {
        if (g_fe_4D4960[i] > 0) {
            g_widgetMgr.m_w6828.Setup(&g_fe_407888, &g_fe_570D40);
            return true;
        }
    }
    return true;
}

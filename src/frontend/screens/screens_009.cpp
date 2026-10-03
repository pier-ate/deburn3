// Menu screen C_vt_003ABE1C activation (config/tu_split.csv tu 195, 0x765E0-0x76740,
// .CRT$XCU segment 188: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"

// FUNCTION: 0x000765e0 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// NONMATCHING: register allocation; this lands in ESI not EDI and the compiler keeps a zero in EBX, likely because the widget stand-ins (0xF0EA0, 0xC9240, 0xB9620, 0xD4700, 0xD3AF0) do not get the game's conventions
// Called (this in EAX) by the flow states after they set m_cursor (e.g. 0x6A0A0).
bool C_vt_003ABE1C::Activate()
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
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_cursorShort, m_items, false, kScreenWidth);
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[m_titleId]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

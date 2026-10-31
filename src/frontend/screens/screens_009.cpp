// Menu screen C_vt_003ABE1C activation (config/tu_split.csv tu 195, 0x765E0-0x76740,
// .CRT$XCU segment 188: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"

// FUNCTION: 0x000765e0
// Activates this menu screen: counts connected pads, builds the item list (enabled flags and texts), then sets up the list widget, title and refreshes the screen widgets.
// Called (this in EAX) by the flow states after they set m_cursor (e.g. 0x6A0A0).
bool C_vt_003ABE1C::Activate()
{
    SetCurrentScreen(this);
    char connectedPads = 0;
    CPad *pad = g_game.input.pads;
    for (int padsLeft = 4; padsLeft != 0; padsLeft--, pad++)
        if (pad->device->port != -1)
            connectedPads++;
    m_singlePad = connectedPads <= 1;
    for (int i = 0; i < m_count; i++) {
        bool enabled = ((m_singlePad && m_multiOnly[i]) || m_alwaysEnabled[i]) ? true : false;
        CMenuItem *item = &m_items[i];
        item->text = g_textBank->strings[m_textIds[i]];
        item->enabled = enabled;
        item->highlight = false;
    }
    int itemCount = m_count;
    unsigned short cursor = (unsigned short)m_cursor;
    CFeListPos *list = &m_list;
    list->pos = cursor;
    list->count = itemCount;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, m_items, false, kScreenWidth, false);
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[m_titleId]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

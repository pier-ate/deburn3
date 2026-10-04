// Open of the online screen COnlineScreen6E20 (g_screenMgr+0x6E20; config/tu_split.csv tu 276,
// 0xB4650-0xB476F, .CRT$XCU segment 261: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/flow_p15.h"
#include "frontend/widgetmgr.h"
#include "assets/events.h"

// FUNCTION: 0x000b4650 ?Open@COnlineScreen6E20@@
// Sibling of COnlineScreen3AC084::Activate (this in EAX, the vehicle id pushed): titles the menu
// with the name of the track variant the vehicle id names.
bool COnlineScreen6E20::Open(CgsID vehicle)
{
    SetCurrentScreen(this);

    int index = FindTrackIndex(vehicle);
    int text = GetTrackVariantNameId(index);
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[text]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    COnlineScreen3AC084 *s = (COnlineScreen3AC084 *)this;
    s->m_list.pos = 0;
    s->m_list.count = 2;
    CMenuItem *item = s->m_items;
    item->text = g_textBank->strings[0x292];
    item->enabled = false;
    item->highlight = false;
    s->m_items[1].text = g_textBank->strings[0x293];
    s->m_items[1].enabled = false;
    s->m_items[1].highlight = false;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &s->m_list, s->m_items, false, kScreenWidth, false);
    return true;
}

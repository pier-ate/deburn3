// Activation of the online menu screen C_vt_003AC084 (config/tu_split.csv tu 249,
// 0x967D0-0x968ED, .CRT$XCU segment 238: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/onlinescreens.h"
#include "frontend/widgetmgr.h"
#include "assets/vehicledb.h"

// FUNCTION: 0x000967d0 ?Activate@COnlineScreen3AC084@@
// Called (this in EAX, the vehicle id pushed) by the online flow states 0x6F4B9, 0x6F6EE and
// 0x6F9BA, on g_screenMgr+0x9500: titles the menu with the vehicle's name.
bool COnlineScreen3AC084::Activate(CgsID vehicle)
{
    SetCurrentScreen(this);

    int index = FindVehicleIndex(vehicle);
    int text;
    if (index >= 0)
        text = index + 0x549;
    else
        text = 0x47B;
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[text]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    m_list.pos = 0;
    m_list.count = 2;
    // The first entry is written through a pointer (lea eax,[esi+8] in the game).
    CMenuItem *item = m_items;
    item->text = g_textBank->strings[0x29C];
    item->enabled = false;
    item->highlight = false;
    m_items[1].text = g_textBank->strings[0x29D];
    m_items[1].enabled = false;
    m_items[1].highlight = false;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, m_items, false, kScreenWidth, false);
    return true;
}

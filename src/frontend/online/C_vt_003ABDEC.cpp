// Online menu screen C_vt_003ABDEC (g_screenMgr+0x6DBC) (config/tu_split.csv tu 270,
// 0xAF4D0-0xAF7A1, .CRT$XCU segment 255: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/onlinescreens.h"
#include "frontend/widgetmgr.h"

// FUNCTION: 0x000af4d0 ?Activate@COnlineScreen3ABDEC@@  (NONMATCHING: scheduling only; the game computes `lea ecx,[ebp+4]` (&m_list for 0xE2D80) after the third entry's text load, the build after the second)
// Called (this on the stack) by the online flow states 0x6F4E8, 0x6F751 and 0x6FB37.
bool COnlineScreen3ABDEC::Activate()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[0x283]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w5D60.Show();

    m_list.pos = 0;
    m_list.count = 6;
    m_items[0].text = g_textBank->strings[0x287];
    m_items[0].enabled = false;
    m_items[1].text = g_textBank->strings[0x288];
    m_items[1].enabled = false;
    m_items[2].text = g_textBank->strings[0x28A];
    m_items[2].enabled = false;
    m_items[3].text = g_textBank->strings[0x28D];
    m_items[3].enabled = false;
    m_items[4].text = g_textBank->strings[0x28E];
    m_items[4].enabled = false;
    m_items[5].text = g_textBank->strings[0x28F];
    m_items[5].enabled = false;
    g_widgetMgr.m_w0C8C.Setup(&m_list, m_items);
    return true;
}

// FUNCTION: 0x000af610 ?Slot0@COnlineScreen3ABDEC@@
void COnlineScreen3ABDEC::Slot0()
{
    if (g_feScreenPhase == 5) {
        if (g_race.input.MenuAccept(0)) {
            OnlineScreenAccept();
            return;
        }
        if (g_race.input.MenuBack(0)) {
            OnlineScreenBack(3);
            return;
        }
        if (g_race.input.MenuPressed10(0)) {
            OnlineScreenBack(0x24);
            return;
        }
        if (g_race.input.MenuUp(0) && m_list.Prev())
            return;
        if (g_race.input.MenuDown(0))
            m_list.Next();
    }
}

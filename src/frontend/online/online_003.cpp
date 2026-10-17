// Activation of the online menu screen C_vt_003ABDFC (config/tu_split.csv tu 261,
// 0xA6140-0xA63CB, .CRT$XCU segment 248: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/onlinescreens.h"
#include "cg1/unicode.h"

// FUNCTION: 0x000a6140 ?Activate@COnlineScreen3ABDFC@@ (NONMATCHING only scheduling in the item block: the game computes `lea ecx,&m_items` after the item-1 text load (ours after item 0) and stores item 4's two flag bytes before the g_fe_57C390 compare (ours after); esc160: the late pushes were the alignment mode (ONL_SETUP_F0EA0_NEED: Setup is W; the driver calls Activate from a provider, as the game's aligned flow states do): 85 -> 29; count-1 read through this, stored through list: 29 -> 15; best score 15)
// Called (this on the stack) by the online flow states 0x6E90A, 0x6EA8D and 0x6EAE1. Logs the
// buddy client in with the default persona and leaves any lobby game still open.
bool COnlineScreen3ABDFC::Activate()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[0x8F]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x1000144, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w5D60.Show();

    CFeListPos *list = &m_list;
    list->pos = 0;
    list->count = 6;
    m_items[0].text = g_textBank->strings[0xC46];
    m_items[0].enabled = false;
    m_items[0].highlight = false;
    m_items[1].text = g_textBank->strings[0xC45];
    m_items[1].enabled = false;
    m_items[1].highlight = false;
    m_items[2].text = g_textBank->strings[0x6C];
    m_items[2].enabled = false;
    m_items[2].highlight = false;
    m_items[3].text = g_textBank->strings[0x6E];
    m_items[3].enabled = false;
    m_items[3].highlight = false;
    m_items[4].text = g_textBank->strings[0x6D];
    m_items[4].enabled = false;
    m_items[4].highlight = false;
    if (g_fe_57C390 > 0) {
        m_items[5].text = g_textBank->strings[0x2AF];
        m_items[5].enabled = false;
        m_items[5].highlight = false;
    } else {
        int count = m_list.count - 1;
        list->pos = 0;
        list->count = count;
    }
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, m_items, false, kScreenWidth, false);

    char user[104];
    char password[104];
    UnicodeToUtf8(g_textBank->strings[0x16], user, 100);
    UnicodeToUtf8(g_textBank->strings[0xBF3], password, 100);
    FeBuddySetLogin(&g_buddyClient, user, password, g_onlineLocales[g_language]);
    FeBuddyLogin(&g_buddyClient);

    if (g_fe_57BD1C) {
        m_state = 0;
        g_netSession.Func_1B7CC0();
        g_netSession.m_lobby.LeaveGame();
    } else {
        m_state = 1;
    }
    return true;
}

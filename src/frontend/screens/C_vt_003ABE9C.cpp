// Front-end screen C_vt_003ABE9C (g_screenMgr+0x1030, the extras list) (config/tu_split.csv tu 222,
// 0x813B0-0x817D0: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/p23_fe.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "core/textbank.h"
#include "core/conv.h"

extern CFeHelpText g_fe_46889C;         // 0x0046889C

// FUNCTION: 0x000813b0 ?ExtrasListOpen@@YG_NPAUCExtrasList@@@Z (NONMATCHING same instructions; the list/items Setup LEAs: game list=ECX early and items=EAX late, ours both early with EAX/ECX swapped, and the last item's two flag stores land after the pushes; tried: list/items locals at the top or mid-way, list stores moved late, forceinline Setup wrapper, help store order, no cursor cast; suspect: scheduling/regalloc tie also seen in look-alike 0x85170; best score 28 with the driver's own SetHelp stand-in this=EAX help=EBX; the help block matches since esc142's help-text local)
// Opens the list on the entry in m_cursor: five text rows, the title, the fader and the help line.
bool __stdcall ExtrasListOpen(CExtrasList *list)
{
    CONV_STACK(list);
    CExtrasListView *view = (CExtrasListView *)list;
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = list;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    view->m_list.pos = view->m_cursor;
    view->m_list.count = 5;
    view->m_items[0].text = g_textBank->strings[434];
    view->m_items[0].enabled = false;
    view->m_items[0].highlight = false;
    view->m_items[1].text = g_textBank->strings[2538];
    view->m_items[1].enabled = false;
    view->m_items[1].highlight = false;
    view->m_items[2].text = g_textBank->strings[1753];
    view->m_items[2].enabled = false;
    view->m_items[2].highlight = false;
    view->m_items[3].text = g_textBank->strings[3032];
    view->m_items[3].enabled = false;
    view->m_items[3].highlight = false;
    view->m_items[4].text = g_textBank->strings[3033];
    view->m_items[4].enabled = false;
    view->m_items[4].highlight = false;
    view->m_08 = -1;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &view->m_list, view->m_items, false, kScreenWidth, false);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[878]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    const unsigned short *help = g_textBank->strings[1776];   // esc142: read first, stored between pos and count
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.text = help;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
    Func_816D0(view->m_cursor);
    return true;
}

// FUNCTION: 0x00081550
// While idle: back leaves (phase 4), up/down move the selection (and rebuild the icon row), accept
// leaves through the fade-out (phase 3).
void C_vt_003ABE9C::Slot0()
{
    CExtrasListView *view = (CExtrasListView *)this;
    if (g_feScreenPhase != 5)
        return;
    COnlinePlayerInput *player = &g_onlinePlayers[g_onlineActivePlayer];
    if (P23Raw<short>(player, 0x58)) {
        g_fe_557A68 = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
        PlayFeBackSound();
    } else {
        if (P23Raw<short>(player, 0x28) && view->m_list.pos != 0) {
            view->m_list.pos--;
        } else if (P23Raw<short>(player, 0x34) && view->m_list.pos + 1 < view->m_list.count) {
            view->m_list.pos++;
        } else {
            if (P23Raw<short>(player, 0x40)) {
                g_fe_557A68 = 0;
                g_feFlag_55927F = false;
                g_fe_557A6C = g_race.input.m_b38;
                g_feScreenTimer = g_fe_557838;
                g_feScreenPhase = 3;
                PlayFeStartSound();
            }
            return;
        }
        view->m_cursor = view->m_list.pos;
        Func_816D0(view->m_cursor);
    }
}

// FUNCTION: 0x000816d0
// Rebuilds the icon row of the extras screen for a list entry (0..4): one icon, whose id is 0x89..0x8D.
void Func_816D0(int page)
{
    if (g_widgetMgr.m_w6ED0.m_active)
        g_widgetMgr.m_w6ED0.Release();
    switch (page) {
    case 0: {
        int id = 0x89;
        g_widgetMgr.m_w6ED0.Setup(g_fe_403D90, 1, &id, g_fe_403D70, g_fe_403D78, g_fe_403D80, g_fe_4A2D20, g_fe_403DA0);
        break;
    }
    case 1: {
        int id = 0x8A;
        g_widgetMgr.m_w6ED0.Setup(g_fe_403D90, 1, &id, g_fe_403D70, g_fe_403D78, g_fe_403D80, g_fe_4A2D20, g_fe_403DA0);
        break;
    }
    case 2: {
        int id = 0x8B;
        g_widgetMgr.m_w6ED0.Setup(g_fe_403D90, 1, &id, g_fe_403D70, g_fe_403D78, g_fe_403D80, g_fe_4A2D20, g_fe_403DA0);
        break;
    }
    case 3: {
        int id = 0x8C;
        g_widgetMgr.m_w6ED0.Setup(g_fe_403D90, 1, &id, g_fe_403D70, g_fe_403D78, g_fe_403D80, g_fe_4A2D20, g_fe_403DA0);
        break;
    }
    case 4: {
        int id = 0x8D;
        g_widgetMgr.m_w6ED0.Setup(g_fe_403D90, 1, &id, g_fe_403D70, g_fe_403D78, g_fe_403D80, g_fe_4A2D20, g_fe_403DA0);
        break;
    }
    }
}

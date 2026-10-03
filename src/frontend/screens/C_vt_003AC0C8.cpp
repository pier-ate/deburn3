// Front-end screen C_vt_003AC0C8 (a four-row list menu; config/tu_split.csv tu 229, 0x85170-0x85440:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "core/conv.h"

// The screen's layout: the list position (+0x04, m_cursor/m_count) and four rows (+0x08, stride 8).
struct CListScreenView
{
    void       *vptr;                   // +0x00
    CFeListPos  m_list;                 // +0x04
    CMenuItem   m_items[4];             // +0x08
};

// FUNCTION: 0x00085170 C_vt_003AC0C8::Activate (NONMATCHING the game returns bool (mov al,1; header declares void: merge item) and computes both Setup pointer LEAs late (list=ECX, items=EAX) where ours computes the list pointer early and swaps the registers; tried: list/items locals, direct this->m_cursor stores, view->m_list stores)
// Becomes the current screen, fills in the four rows, lays the list out and opens the fader.
void C_vt_003AC0C8::Activate()
{
    CONV_ALIGN_NEED();
    CListScreenView *view = (CListScreenView *)this;
    SetCurrentScreen(this);
    CFeListPos *list = &view->m_list;
    list->pos = 0;
    list->count = 4;
    view->m_items[0].text = g_textBank->strings[0x25F4 / 4];
    view->m_items[0].enabled = false;
    view->m_items[0].highlight = false;
    view->m_items[1].text = g_textBank->strings[0x60C / 4];
    view->m_items[1].enabled = false;
    view->m_items[1].highlight = false;
    view->m_items[2].text = g_textBank->strings[0x2B8 / 4];
    view->m_items[2].enabled = false;
    view->m_items[2].highlight = false;
    view->m_items[3].text = g_textBank->strings[0x610 / 4];
    view->m_items[3].enabled = false;
    view->m_items[3].highlight = false;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, view->m_items, false, kScreenWidth, false);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x6C4 / 4]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
}

// FUNCTION: 0x000852b0
// While idle: up/down move the selection, back leaves (phase 4), accept leaves through the
// fade-out (phase 3).
void C_vt_003AC0C8::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    if (g_race.input.MenuUp(0) && m_cursor != 0) {
        m_cursor--;
    } else if (g_race.input.MenuDown(0) && m_cursor + 1 < (unsigned short)m_count) {
        m_cursor++;
    } else if (g_race.input.MenuBack(0)) {
        g_fe_557A68 = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
        PlayFeBackSound();
    } else if (g_race.input.MenuAccept(0)) {
        g_fe_557A6C = g_race.input.m_b38;
        g_fe_557A68 = 0;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
    }
}

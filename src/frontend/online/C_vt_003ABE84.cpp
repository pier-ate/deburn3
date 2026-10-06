// Online screen C_vt_003ABE84 (config/tu_split.csv tu 273, 0xB2520-0xB2FB0, .CRT$XCU segment 258:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_C_vt_003ABE84.h"
#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include "cg1/cgsid.h"

extern const int g_optionTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)
extern float g_fe_572104[];             // 0x00572104 the scale per item type

// FUNCTION: 0x000b2820 ?Slot0@COnlineScreen3ABE84@@ (NONMATCHING the game keeps push ebp/and esp,-8 (alignment mode) in Slot0; our LTCG build gives no frame although callees hold aligned CVec2 locals and the driver calls Slot0 through CScreen*; the switch/branches otherwise match; tried: aligned frames in both callees, CScreen* virtual call, this EDI stand-in)
void COnlineScreen3ABE84::Slot0()
{
    if (g_feScreenPhase == 5) {
        switch (m_650) {
        case 0:
            Func_B2860();
            break;
        case 1:
            Func_B2B90();
            break;
        }
    }
}

// FUNCTION: 0x000b2b90 ?Func_B2B90@COnlineScreen3ABE84@@QAEXXZ
// Column navigation of the options screen: left/right changes the highlighted value of the active column
// (m_cols == 1/2 pick the other two value lists; any other value is the region column, which rebuilds the
// track list for the new region).
void COnlineScreen3ABE84::Func_B2B90()
{
    CONV_STACK_THIS();
    char *p = (char *)this;
    int column = *(unsigned short *)(p + 0x18);
    int limit;
    int *cur;
    switch (column) {
    case 1:
        limit = *(int *)(p + 0x170);
        cur = (int *)(p + 0x648);
        break;
    case 2:
        limit = *(int *)(p + 0x640);
        cur = (int *)(p + 0x64c);
        break;
    default:
        limit = *(int *)(p + 0x78);
        cur = (int *)(p + 0x644);
        break;
    }
    if (!g_sfx.m_verticalStarted) {
        g_sfx.m_verticalStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
    }
    int old = *cur;
    CPad *pads[kNumPads];
    g_race.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *pad = pads[i];
        if (pad && pad->menu.rep[0].pressed) {
            if (--*cur < 0)
                *cur = limit - 1;
            goto moved;
        }
    }
    if (g_race.input.MenuRight(0)) {
        *cur = *cur + 1;
        if (*cur >= limit)
            *cur = 0;
    }
moved:
    if (*cur == old)
        return;
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[*(unsigned short *)(p + 0x18)].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(*(unsigned short *)(p + 0x18), *cur, g_fe_572104[type]);
    if (column > 0 && column <= 2)
        return;
    int region = *(int *)(p + 0x58 + *(int *)(p + 0x644) * 4);
    *(int *)(p + 0x170) = 0;
    for (int i = 0; i < g_trackList.count; i++) {
        CgsID id = g_trackList.ids[i];
        char name[CGSID_MAX_CHARS + 1];
        CgsIDToString(id, name);
        int r;
        switch (name[0]) {
        case 'A':
            r = 2;
            break;
        case 'E':
            r = 1;
            break;
        default:
            r = (name[0] == 'U') ? 0 : 3;
            break;
        }
        if (r == region) {
            ((CgsID *)(p + 0x80))[*(int *)(p + 0x170)] = id;
            int index = FindTrackIndex(id);
            *(int *)(p + 0x120 + *(int *)(p + 0x170) * 4) = index > -1 ? g_optionTextIds[index] : 0x4E9;
            (*(int *)(p + 0x170))++;
        }
    }
    *(int *)(p + 0x648) = 0;
    g_widgetMgr.m_w0B9C.SetItemEnabled(*(int *)(p + 0x170) > 0, 1);
    g_widgetMgr.m_w0B9C.SetItemEnabled(*(int *)(p + 0x640) > 0, 2);
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(1, *(int *)(p + 0x648), g_fe_572104[type]);
    type = g_widgetMgr.m_w0B9C.Items()[2].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(2, *(int *)(p + 0x64c), g_fe_572104[type]);
}

// FUNCTION: 0x000b2e50 ?ShowMenu@COnlineScreen3ABE84@@ (NONMATCHING the game holds the constant 4 in AL, keeps header in ESI, uses EBP as a scratch register (3 pushes + entry pad) and the m_0e diamond as jle with 0/1 stores, ours if-converts to setle and keeps immediates; same family as C_vt_003ABF1C::ShowMenuTwo; tried: store orders, style local hoisted, early style load, ALIGN_PROVIDER caller)
// Sets the three-column options menu up from this screen's item tables and switches the first
// three items to the values the screen holds.
void COnlineScreen3ABE84::ShowMenu(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    SMenuHeader *header = (SMenuHeader *)(p + 0x18);
    header->count = count;
    header->columns = 3;
    unsigned char style = (unsigned char)p[0x78];
    SMenuBody *body = (SMenuBody *)(p + 0x1c);
    body->title = g_textBank->strings[0x2AD];
    body->style = style;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;
    body->items = p + 0x68;
    body->kind = 4;
    SMenuBody *body2 = (SMenuBody *)(p + 0x30);
    body2->title = g_textBank->strings[0x2BA];
    int style2 = *(int *)(p + 0x170);
    body2->m_04 = 0;
    body2->m_10 = 0;
    body2->kind = 4;
    body2->style = (unsigned char)style2;
    body2->items = p + 0x120;
    if (style2 > 0)
        body2->m_0e = 0;
    else
        body2->m_0e = 1;
    SMenuBody *body3 = (SMenuBody *)(p + 0x44);
    body3->title = g_textBank->strings[0x2BB];
    int style3 = *(int *)(p + 0x640);
    body3->m_04 = 0;
    body3->m_10 = 0;
    body3->kind = 4;
    body3->style = (unsigned char)style3;
    body3->items = p + 0x4a8;
    if (style3 > 0)
        body3->m_0e = 0;
    else
        body3->m_0e = 1;
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, body);
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x644);
        g_widgetMgr.m_w0B9C.SetItem(0, on, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x648);
        g_widgetMgr.m_w0B9C.SetItem(1, on, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[2].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x64c);
        g_widgetMgr.m_w0B9C.SetItem(2, on, g_fe_572104[type]);
    }
}

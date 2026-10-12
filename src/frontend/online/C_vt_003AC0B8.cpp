// Front-end screen C_vt_003AC0B8 (g_screenMgr+0xAEA0, the game-filter options) (config/tu_split.csv
// tu 266, 0xAB320-0xAB850: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/rdataconst.h"
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/p23_fe.h"
#include "frontend/C_vt_003AB4C8.h"
#include "frontend/menudesc.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/online/screens_C_vt_003ABF34.h"   // g_onlinePlayers

extern float g_fe_572104[];             // 0x00572104 the scale per item type

// The text ids of the three rows' choices (.rdata 0x3942A4 / 0x3942BC / 0x3942CC) and the values
// the third row stands for (0x3942F8).
static const int kRowChoices0[6] = { 0x2C5, 0x2C8, 0x2CA, 0x2C6, 0x2C9, 0xC4F };
static const int kRowChoices1[4] = { 0xC4F, 0x3C1, 0x3C2, 0x3C3 };
static const int kRowChoices2[11] = { 0xC4F, 0x3EF, 0x3F3, 0x3F1, 0x3F0, 0x3F6, 0x3F2, 0x3F4, 0x3F5, 0x3EE, 0x3F7 };
static const int kRowValues2[11] = { 0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11 };

// FUNCTION: 0x000ab320 ?Func_AB320@C_vt_003AC0B8@@QAE_NPBUSLobbyFilter@@@Z
// Opens the screen with the three rows set to the values of `filter`.
bool C_vt_003AC0B8::Func_AB320(const SLobbyFilter *filter)
{
    CONV_STACK_THIS();
    CONV_STACK(filter);
    CScreenView0B8 *view = (CScreenView0B8 *)this;
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    view->m_filter = filter;
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[3141]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x10000000041ULL, 0);
    g_widgetMgr.m_w0A7C.Refresh();
    view->m_header.count = 0;
    view->m_header.columns = 3;
    SMenuBody *body = &view->m_body[0];
    body->title = g_textBank->strings[697];
    body->items = (void *)kRowChoices0;
    body->style = 6;
    body->kind = 4;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;
    view->m_body[1].title = g_textBank->strings[955];
    view->m_body[1].items = (void *)kRowChoices1;
    view->m_body[1].style = 4;
    view->m_body[1].kind = 4;
    view->m_body[1].m_0e = 0;
    view->m_body[1].m_10 = 0;
    view->m_body[1].m_04 = 0;
    view->m_body[2].title = g_textBank->strings[1005];
    view->m_body[2].items = (void *)kRowChoices2;
    view->m_body[2].style = 0xB;
    view->m_body[2].kind = 4;
    view->m_body[2].m_0e = 0;
    view->m_body[2].m_10 = 0;
    view->m_body[2].m_04 = 0;
    g_widgetMgr.m_w0B9C.Func_EF170(&view->m_header, g_k398CC0, body);
    view->m_08 = view->m_filter->a;
    view->m_04 = 0;
    view->m_0c = view->m_filter->b;
    for (unsigned i = 0; i < 11; i++) {
        if (kRowValues2[i] == view->m_filter->kind) {
            view->m_04 = i;
            break;
        }
    }
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(0, view->m_0c, g_fe_572104[type]);
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(1, view->m_08, g_fe_572104[type]);
    type = g_widgetMgr.m_w0B9C.Items()[2].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(2, view->m_04, g_fe_572104[type]);
    return true;
}

// FUNCTION: 0x000ab520 ?Slot0@C_vt_003AC0B8@@UAEXXZ (NONMATCHING convention (this=ECX) and branch order right; ours tail-merges the Back / Pressed10 / Accept stores and the Play calls into shared blocks (game keeps each block's stores whole, loads the cue flag before them and shares only the Play call), different layout; tried: OnlineScreenBack helper, else-if chain, filter local)
// Per-frame input of the screen once it is fully shown (phase 5): back / the home button leave, accept
// writes the three rows back into the filter, up / down move the selected row, left / right change it.
void C_vt_003AC0B8::Slot0()
{
    CScreenView0B8 *view = (CScreenView0B8 *)this;
    if (g_feScreenPhase != 5)
        return;
    if (g_race.input.MenuBack(0)) {
        g_fe_557A68 = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
        PlayFeBackSound();
        return;
    }
    if (g_race.input.MenuPressed10(0)) {
        g_fe_557A68 = 0x24;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
        PlayFeBackSound();
        return;
    }
    if (g_race.input.MenuAccept(0)) {
        SLobbyFilter *filter = (SLobbyFilter *)view->m_filter;
        filter->kind = kRowValues2[view->m_04];
        ((SLobbyFilter *)view->m_filter)->a = (short)view->m_08;
        ((SLobbyFilter *)view->m_filter)->b = (short)view->m_0c;
        g_fe_557A6C = g_onlinePlayers[4].m_pad00[0];
        g_fe_557A68 = 1;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
        return;
    }
    if (g_race.input.MenuUp(0) && ((CFeListPos *)&view->m_header)->Prev())
        return;
    if (g_race.input.MenuDown(0) && ((CFeListPos *)&view->m_header)->Next())
        return;
    Func_AB750();
}

// FUNCTION: 0x000ab750 ?Func_AB750@C_vt_003AC0B8@@QAEXXZ (NONMATCHING identical body; the game pushes EBP lazily after the switch and pops it right after `cmp esi,ebp` (the default path skips it), ours pushes it with ESI/EDI at entry; tried: if-chain instead of switch, old read in each case, now read inside the branch)
// Left / right changes the value of the selected row (wrapping) and refreshes that item.
void C_vt_003AC0B8::Func_AB750()
{
    CScreenView0B8 *view = (CScreenView0B8 *)this;
    int *value;
    int count;
    switch (view->m_header.count) {
    case 0:
        value = &view->m_0c;
        count = 6;
        break;
    case 1:
        value = &view->m_08;
        count = 4;
        break;
    case 2:
        value = &view->m_04;
        count = 0xB;
        break;
    default:
        return;
    }
    int old = *value;
    if (g_race.input.MenuLeft(0)) {
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
        if (--*value < 0)
            *value = count - 1;
    } else if (g_race.input.MenuRight(0)) {
        g_sfx.Func_141400();
        if (++*value >= count)
            *value = 0;
    }
    int now = *value;
    if (now != old) {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[view->m_header.count].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(view->m_header.count, now, g_fe_572104[type]);
    }
}
